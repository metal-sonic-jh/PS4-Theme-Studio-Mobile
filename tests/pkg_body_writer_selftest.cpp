#include "pkg_body_writer.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using themepkg::pkgformat::PkgBodyPayload;
using themepkg::pkgformat::PkgBodyWriteOptions;
using themepkg::pkgformat::PkgLayoutConfig;
using themepkg::pkgformat::PkgLayoutPlan;
using themepkg::pkgformat::build_theme_pkg_layout;
using themepkg::pkgformat::make_theme_layout_reference_fixture;
using themepkg::pkgformat::write_theme_pkg_body;

namespace {

constexpr uint32_t kMetasId = 0x00000100u;
constexpr uint32_t kDigestsId = 0x00000001u;
constexpr uint32_t kNamesId = 0x00000200u;

uint32_t read_u32_be(const std::vector<uint8_t>& bytes, size_t at) {
    if (at > bytes.size() || bytes.size() - at < 4) throw std::runtime_error("Reference PKG truncated at u32.");
    return (static_cast<uint32_t>(bytes[at]) << 24) |
           (static_cast<uint32_t>(bytes[at + 1]) << 16) |
           (static_cast<uint32_t>(bytes[at + 2]) << 8) |
           static_cast<uint32_t>(bytes[at + 3]);
}

uint64_t read_u64_be(const std::vector<uint8_t>& bytes, size_t at) {
    if (at > bytes.size() || bytes.size() - at < 8) throw std::runtime_error("Reference PKG truncated at u64.");
    uint64_t value = 0;
    for (size_t i = 0; i < 8; ++i) value = (value << 8) | bytes[at + i];
    return value;
}

std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open reference PKG: " + path);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void expect_rejected_without_writing(const std::string& label,
                                     const PkgLayoutPlan& plan,
                                     const std::vector<PkgBodyPayload>& payloads,
                                     const PkgBodyWriteOptions& options = {}) {
    std::stringstream output(std::ios::in | std::ios::out | std::ios::binary);
    output.write("NO-CHANGE", 9);
    const std::string before = output.str();
    bool rejected = false;
    try {
        (void)write_theme_pkg_body(output, plan, payloads, options);
    } catch (const std::exception&) {
        rejected = true;
    }
    expect(rejected, "Invalid body writer input was not rejected: " + label);
    expect(output.str() == before, "Writer modified the output before rejecting: " + label);
}

std::vector<PkgBodyPayload> extract_reference_payloads(const std::vector<uint8_t>& pkg,
                                                       const PkgLayoutPlan& plan) {
    const uint32_t table_offset = read_u32_be(pkg, 0x18);
    const uint32_t count = read_u32_be(pkg, 0x10);
    expect(count == plan.records.size(), "Reference entry count does not match the layout fixture.");
    std::vector<PkgBodyPayload> payloads;
    for (uint32_t i = 0; i < count; ++i) {
        const size_t at = static_cast<size_t>(table_offset) + static_cast<size_t>(i) * 32u;
        const uint32_t id = read_u32_be(pkg, at);
        const uint32_t offset = read_u32_be(pkg, at + 16);
        const uint32_t size = read_u32_be(pkg, at + 20);
        expect(offset <= pkg.size() && size <= pkg.size() - offset,
               "Reference entry points outside the PKG file.");
        if (id == kMetasId || id == kNamesId) continue; // Generated from the plan.
        PkgBodyPayload payload;
        payload.id = id;
        payload.bytes.assign(pkg.begin() + static_cast<std::ptrdiff_t>(offset),
                             pkg.begin() + static_cast<std::ptrdiff_t>(offset + size));
        payloads.push_back(std::move(payload));
    }
    return payloads;
}

void test_reference_body_reproduction(const std::string& path, const PkgLayoutPlan& plan) {
    const std::vector<uint8_t> reference = read_file(path);
    expect(reference.size() == plan.package_size, "Reference PKG file length does not match layout plan.");
    expect(read_u64_be(reference, 0x20) == plan.body_offset, "Reference body offset mismatch.");
    expect(read_u64_be(reference, 0x28) == plan.body_size, "Reference body size mismatch.");
    expect(read_u64_be(reference, 0x410) == plan.pfs_image_offset, "Reference PFS offset mismatch.");

    const auto payloads = extract_reference_payloads(reference, plan);
    std::string initial(reference.size(), static_cast<char>(0xA5));
    std::stringstream output(initial, std::ios::in | std::ios::out | std::ios::binary);
    const auto report = write_theme_pkg_body(output, plan, payloads);
    const std::string written = output.str();

    expect(report.entries_written == 12u, "Unexpected number of written body entries.");
    expect(report.body_offset == plan.body_offset && report.body_size == plan.body_size,
           "Body writer report has incorrect range values.");
    expect(report.payload_bytes_written > 0, "Body writer reported no written payload bytes.");
    expect(written.size() == initial.size(), "Body writer changed the preallocated package length.");
    const size_t begin = static_cast<size_t>(plan.body_offset);
    const size_t end = static_cast<size_t>(plan.pfs_image_offset);
    size_t mismatch_at = end;
    for (size_t at = begin; at < end; ++at) {
        if (reference[at] != static_cast<uint8_t>(written[at])) {
            mismatch_at = at;
            break;
        }
    }
    if (mismatch_at != end) {
        std::cerr << "FIRST_BODY_MISMATCH=0x" << std::hex << mismatch_at
                  << " REF=0x" << static_cast<unsigned>(reference[mismatch_at])
                  << " OUT=0x" << static_cast<unsigned>(static_cast<uint8_t>(written[mismatch_at]))
                  << std::dec << "\n";
    }
    expect(mismatch_at == end,
           "Reconstructed body is not byte-for-byte identical to the PS4 reference PKG.");

    expect(written.substr(0, begin) == initial.substr(0, begin),
           "Body writer modified bytes before body_offset.");
    expect(written.substr(end) == initial.substr(end),
           "Body writer modified bytes at or after the PFS image offset.");
}

void test_missing_digest_table_defaults_to_zero(const PkgLayoutPlan& plan,
                                                std::vector<PkgBodyPayload> payloads) {
    payloads.erase(std::remove_if(payloads.begin(), payloads.end(), [](const PkgBodyPayload& payload) {
        return payload.id == kDigestsId;
    }), payloads.end());
    std::string initial(static_cast<size_t>(plan.package_size), static_cast<char>(0xA5));
    std::stringstream output(initial, std::ios::in | std::ios::out | std::ios::binary);
    const auto report = write_theme_pkg_body(output, plan, payloads);
    expect(report.entries_written == 12u, "Missing-digest path did not write all entries.");
    const auto record = std::find_if(plan.records.begin(), plan.records.end(), [](const auto& item) {
        return item.id == kDigestsId;
    });
    expect(record != plan.records.end(), "DIGESTS record missing from plan.");
    const std::string bytes = output.str();
    for (uint32_t i = 0; i < record->data_size; ++i) {
        expect(static_cast<uint8_t>(bytes[record->data_offset + i]) == 0,
               "Uninitialized DIGESTS table is not zero-filled.");
    }
}

void test_input_validation(const PkgLayoutPlan& plan,
                           const std::vector<PkgBodyPayload>& good_payloads) {
    auto missing = good_payloads;
    missing.erase(std::remove_if(missing.begin(), missing.end(), [](const PkgBodyPayload& payload) {
        return payload.id == 0x00001000u;
    }), missing.end());
    expect_rejected_without_writing("missing payload", plan, missing);

    auto duplicate = good_payloads;
    duplicate.push_back(good_payloads.front());
    expect_rejected_without_writing("duplicate payload", plan, duplicate);

    auto wrong_size = good_payloads;
    wrong_size.front().bytes.push_back(0xEE);
    expect_rejected_without_writing("payload size mismatch", plan, wrong_size);

    auto unknown = good_payloads;
    unknown.push_back({0xDEADBEEFu, {0x01}});
    expect_rejected_without_writing("unknown entry ID", plan, unknown);

    auto generated_override = good_payloads;
    generated_override.push_back({kMetasId, {0x01}});
    expect_rejected_without_writing("METAS override", plan, generated_override);

    auto overlap = plan;
    overlap.records[1].data_offset = overlap.records[0].data_offset;
    expect_rejected_without_writing("overlapping entry ranges", overlap, good_payloads);

    auto missing_digests = good_payloads;
    missing_digests.erase(std::remove_if(missing_digests.begin(), missing_digests.end(), [](const PkgBodyPayload& payload) {
        return payload.id == kDigestsId;
    }), missing_digests.end());
    PkgBodyWriteOptions require_digests;
    require_digests.zero_initialize_missing_digest_table = false;
    expect_rejected_without_writing("required DIGESTS payload missing", plan, missing_digests, require_digests);
}

} // namespace

int main(int argc, char** argv) {
    try {
        const PkgLayoutConfig config{
            "UP0001-MSJH00000_00-METALSONICTHEME0",
            0x710000u,
            0x2000u,
            0x10u,
            0x80000u
        };
        const auto fixture = make_theme_layout_reference_fixture();
        const PkgLayoutPlan plan = build_theme_pkg_layout(config, fixture);
        expect(plan.records.size() == 12u, "Expected the 12-entry system-theme layout fixture.");
        expect(plan.body_offset == 0x2000u && plan.body_size == 0x17E000u,
               "Unexpected reference body range in layout fixture.");

        if (argc > 1) {
            const auto reference = read_file(argv[1]);
            const auto payloads = extract_reference_payloads(reference, plan);
            test_reference_body_reproduction(argv[1], plan);
            test_missing_digest_table_defaults_to_zero(plan, payloads);
            test_input_validation(plan, payloads);
            std::cout << "REFERENCE_BODY_BYTE_MATCH=YES\n";
            std::cout << "REFERENCE_PKG_LENGTH=" << reference.size() << "\n";
        } else {
            std::vector<PkgBodyPayload> payloads;
            for (const auto& record : plan.records) {
                if (record.id == kMetasId || record.id == kNamesId || record.id == kDigestsId) continue;
                payloads.push_back({record.id, std::vector<uint8_t>(record.data_size, static_cast<uint8_t>(record.id))});
            }
            test_missing_digest_table_defaults_to_zero(plan, payloads);
        }

        std::cout << "OK: PKG body writer self-test passed\n";
        std::cout << "ENTRIES_WRITTEN=12\n";
        std::cout << "BODY_OFFSET=" << plan.body_offset << " BODY_SIZE=" << plan.body_size << "\n";
        std::cout << "PFS_OFFSET=" << plan.pfs_image_offset << "\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
