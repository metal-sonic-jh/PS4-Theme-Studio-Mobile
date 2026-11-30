#include "pkg_body_writer.h"
#include "pkg_container_writer.h"
#include "pkg_digest_engine.h"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;
using themepkg::pkgformat::PkgBodyPayload;
using themepkg::pkgformat::PkgLayoutConfig;
using themepkg::pkgformat::PkgLayoutPlan;

constexpr std::uint32_t kMetasId = 0x00000100u;
constexpr std::uint32_t kNamesId = 0x00000200u;
constexpr std::uint32_t kEncryptedFlag = 0x80000000u;
constexpr std::uint64_t kBodyAlignment = 0x80000u;
constexpr std::uint64_t kDataAlignment = 0x10u;

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

std::uint16_t read_be16(const Bytes& b, std::size_t at) {
    require(at <= b.size() && b.size() - at >= 2u, "Truncated PKG while reading u16.");
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[at]) << 8u) | b[at + 1u]);
}

std::uint32_t read_be32(const Bytes& b, std::size_t at) {
    require(at <= b.size() && b.size() - at >= 4u, "Truncated PKG while reading u32.");
    return (static_cast<std::uint32_t>(b[at]) << 24u) |
           (static_cast<std::uint32_t>(b[at + 1u]) << 16u) |
           (static_cast<std::uint32_t>(b[at + 2u]) << 8u) |
           static_cast<std::uint32_t>(b[at + 3u]);
}

std::uint64_t read_be64(const Bytes& b, std::size_t at) {
    require(at <= b.size() && b.size() - at >= 8u, "Truncated PKG while reading u64.");
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < 8u; ++i) value = (value << 8u) | b[at + i];
    return value;
}

Bytes read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open candidate PKG: " + path);
    Bytes data((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (!input.eof() && input.fail()) throw std::runtime_error("Failed while reading reference PKG.");
    return data;
}

struct Meta {
    std::uint32_t id = 0;
    std::uint32_t name_offset = 0;
    std::uint32_t flags1 = 0;
    std::uint32_t flags2 = 0;
    std::uint32_t data_offset = 0;
    std::uint32_t data_size = 0;
};

struct Profile {
    std::uint32_t entry_count = 0;
    std::uint16_t sc_entry_count = 0;
    std::uint32_t meta_table_offset = 0;
    std::uint64_t body_offset = 0;
    std::uint64_t body_size = 0;
    std::uint64_t pfs_offset = 0;
    std::uint64_t pfs_size = 0;
    std::string content_id;
    std::vector<Meta> metas;
};

const Meta& find_meta(const Profile& p, std::uint32_t id) {
    const auto it = std::find_if(p.metas.begin(), p.metas.end(), [id](const Meta& m) { return m.id == id; });
    if (it == p.metas.end()) throw std::runtime_error("Required metadata entry is missing: " + std::to_string(id));
    return *it;
}

Profile validate_structure(const Bytes& pkg) {
    require(pkg.size() >= 0x1100u, "PKG is too short for the PS4 header.");
    require(pkg[0] == 0x7f && pkg[1] == 'C' && pkg[2] == 'N' && pkg[3] == 'T', "Invalid 7fCNT PKG magic.");

    Profile p;
    p.entry_count = read_be32(pkg, 0x10u);
    p.sc_entry_count = read_be16(pkg, 0x14u);
    p.meta_table_offset = read_be32(pkg, 0x18u);
    p.body_offset = read_be64(pkg, 0x20u);
    p.body_size = read_be64(pkg, 0x28u);
    p.content_id.assign(reinterpret_cast<const char*>(pkg.data() + 0x40u), 36u);
    require(read_be32(pkg, 0x70u) == 0x0Fu, "Candidate DRM type is not PS4.");
    require(read_be32(pkg, 0x74u) == 0x1Bu, "Candidate content type is not AC theme.");
    require(read_be32(pkg, 0x78u) == 0x0A000000u, "Candidate content flags differ from the validated theme profile.");
    require(read_be32(pkg, 0x98u) == 2u, "Candidate PKG header IRO_TAG is not system theme (2).");
    require(read_be64(pkg, 0x408u) == 0x80000000000003CCull, "Candidate PFS flags differ from the system-theme profile.");
    p.pfs_offset = read_be64(pkg, 0x410u);
    p.pfs_size = read_be64(pkg, 0x418u);

    require(p.entry_count == 12u, "Q11 system-theme candidate must contain exactly 12 metadata entries.");
    require(p.sc_entry_count == 6u, "Q11 system-theme candidate SC entry count must be 6.");
    require(p.content_id == "UP0001-MSJH00000_00-METALSONICTHEME0", "Candidate Content ID does not match the Metal Sonic project.");
    require(p.body_offset == 0x2000u && p.body_size == 0x17E000u, "Candidate body range differs from the validated system-theme profile.");
    require(p.pfs_offset == 0x180000u && p.pfs_size == 0x710000u, "Candidate PFS range differs from the validated system-theme profile.");
    require(p.body_offset + p.body_size == p.pfs_offset, "Body and PFS ranges are not adjacent.");
    require(p.pfs_offset + p.pfs_size == pkg.size(), "PFS end does not match actual PKG length.");
    require(read_be64(pkg, 0x428u) == pkg.size() && read_be64(pkg, 0x430u) == pkg.size(),
            "Header package-size declarations do not match the file length.");
    require(p.meta_table_offset <= pkg.size() &&
            static_cast<std::uint64_t>(p.entry_count) * 0x20u <= pkg.size() - p.meta_table_offset,
            "Metadata table lies outside the PKG.");

    const std::uint64_t body_end = p.body_offset + p.body_size;
    std::set<std::uint32_t> ids;
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
    p.metas.reserve(p.entry_count);
    for (std::uint32_t i = 0; i < p.entry_count; ++i) {
        const std::size_t at = static_cast<std::size_t>(p.meta_table_offset) + static_cast<std::size_t>(i) * 0x20u;
        Meta m;
        m.id = read_be32(pkg, at);
        m.name_offset = read_be32(pkg, at + 4u);
        m.flags1 = read_be32(pkg, at + 8u);
        m.flags2 = read_be32(pkg, at + 12u);
        m.data_offset = read_be32(pkg, at + 16u);
        m.data_size = read_be32(pkg, at + 20u);
        require(ids.insert(m.id).second, "Duplicate metadata entry ID detected.");
        if (i != 0u) require(p.metas.back().id < m.id, "Metadata records are not sorted by entry ID.");
        for (std::size_t r = 24u; r < 32u; ++r)
            require(pkg[at + r] == 0u, "Metadata reserved bytes must remain zero.");
        require((m.data_offset % kDataAlignment) == 0u, "Entry data offset is not 0x10-aligned.");
        require(m.data_offset >= p.body_offset, "Entry starts before the body.");
        const std::uint64_t end = static_cast<std::uint64_t>(m.data_offset) + m.data_size;
        require(end >= m.data_offset && end <= body_end, "Entry payload lies outside the body.");
        if (m.data_size != 0u) ranges.emplace_back(m.data_offset, end);
        p.metas.push_back(m);
    }

    std::sort(ranges.begin(), ranges.end());
    for (std::size_t i = 1; i < ranges.size(); ++i)
        require(ranges[i].first >= ranges[i - 1u].second, "Metadata entry payload ranges overlap.");

    const Meta& metas_entry = find_meta(p, kMetasId);
    require(metas_entry.data_offset == p.meta_table_offset, "METAS entry offset differs from header metadata pointer.");
    require(metas_entry.data_size == p.entry_count * 0x20u, "METAS entry size differs from metadata table size.");
    require(std::equal(pkg.begin() + static_cast<std::ptrdiff_t>(p.meta_table_offset),
                       pkg.begin() + static_cast<std::ptrdiff_t>(p.meta_table_offset + metas_entry.data_size),
                       pkg.begin() + static_cast<std::ptrdiff_t>(metas_entry.data_offset)),
            "METAS body payload differs from the header metadata table.");

    const Meta& names_entry = find_meta(p, kNamesId);
    require(names_entry.data_size > 1u, "ENTRY_NAMES table is unexpectedly empty.");
    const std::size_t names_start = names_entry.data_offset;
    const std::size_t names_size = names_entry.data_size;
    require(pkg[names_start] == 0u && pkg[names_start + names_size - 1u] == 0u,
            "ENTRY_NAMES must begin and end with NUL.");
    for (std::size_t i = 0; i < names_size; ++i) {
        const std::uint8_t c = pkg[names_start + i];
        require(c == 0u || (c >= 0x20u && c <= 0x7eu), "ENTRY_NAMES contains non-ASCII or control bytes.");
    }
    for (const Meta& m : p.metas) {
        require(m.name_offset < names_size, "Filename table offset points outside ENTRY_NAMES.");
        if (m.name_offset != 0u) {
            const auto begin = pkg.begin() + static_cast<std::ptrdiff_t>(names_start + m.name_offset);
            const auto end = std::find(begin, pkg.begin() + static_cast<std::ptrdiff_t>(names_start + names_size), 0u);
            require(end != pkg.begin() + static_cast<std::ptrdiff_t>(names_start + names_size),
                    "Filename table offset does not point to a NUL-terminated string.");
            require(end != begin, "Filename table entry must not be empty when its offset is non-zero.");
        }
    }

    std::vector<std::uint32_t> encrypted_ids;
    for (const Meta& m : p.metas) if ((m.flags1 & kEncryptedFlag) != 0u) encrypted_ids.push_back(m.id);
    const std::vector<std::uint32_t> expected_encrypted{0x20u, 0x400u, 0x401u};
    require(encrypted_ids == expected_encrypted, "Encrypted entry set differs from the validated reference fixture.");
    return p;
}

std::vector<PkgBodyPayload> extract_payloads(const Bytes& pkg, const Profile& profile) {
    std::vector<PkgBodyPayload> payloads;
    for (const Meta& m : profile.metas) {
        if (m.id == kMetasId || m.id == kNamesId) continue; // These two are regenerated from the layout plan.
        PkgBodyPayload payload;
        payload.id = m.id;
        payload.bytes.assign(pkg.begin() + static_cast<std::ptrdiff_t>(m.data_offset),
                             pkg.begin() + static_cast<std::ptrdiff_t>(m.data_offset + m.data_size));
        payloads.push_back(std::move(payload));
    }
    return payloads;
}

void require_digest_report_passes(const Bytes& pkg) {
    const auto report = ps4theme::pkg::verify_pkg_digests(pkg.data(), pkg.size());
    require(report.structure_valid, "Digest engine rejected PKG structure: " + report.error);
    require(report.all_performed_checks_passed(), "At least one performed PKG digest check failed.");
    require(report.passed_count() == 13u, "Candidate digest pass count differs from the expected Q19 verifier profile.");
    require(report.failed_count() == 0u, "Digest engine reported failures.");
    require(report.skipped_count() == 5u, "Digest engine skipped-check count changed unexpectedly.");
    for (const auto& check : report.checks) {
        if (check.performed) std::cout << "PASS: " << check.name << "\n";
        else std::cout << "SKIP: " << check.name << " (" << check.detail << ")\n";
    }
}

void require_mutation_is_detected(Bytes mutated, const std::string& label) {
    const auto report = ps4theme::pkg::verify_pkg_digests(mutated.data(), mutated.size());
    require(report.structure_valid, label + ": mutation unexpectedly damaged the structural parse.");
    require(report.failed_count() > 0u, label + ": digest verifier did not detect the mutation.");
}

void test_mutation_detection(const Bytes& original, const Profile& profile) {
    Bytes pfs_mutation = original;
    pfs_mutation[static_cast<std::size_t>(profile.pfs_offset + 0x10000u)] ^= 0x01u;
    require_mutation_is_detected(std::move(pfs_mutation), "PFS byte mutation");
    std::cout << "PASS: candidate PFS mutation is detected by digest verification\n";

    Bytes body_mutation = original;
    const Meta& icon = find_meta(profile, 0x1200u); // Unencrypted ICON0_PNG entry.
    body_mutation[icon.data_offset + 7u] ^= 0x01u;
    require_mutation_is_detected(std::move(body_mutation), "Candidate unencrypted entry mutation");
    std::cout << "PASS: unencrypted body-entry mutation is detected by digest verification\n";

    Bytes metadata_mutation = original;
    metadata_mutation[profile.meta_table_offset + 24u] = 0x01u;
    bool rejected = false;
    try {
        (void)validate_structure(metadata_mutation);
    } catch (const std::exception&) {
        rejected = true;
    }
    require(rejected, "Non-zero metadata reserved byte was not rejected.");
    std::cout << "PASS: non-zero metadata reserved byte is rejected\n";
}

void require_source_pfs_matches(const Bytes& pkg, const Profile& profile, const std::string& source_path) {
    if (source_path.empty()) return;
    const Bytes source = read_file(source_path);
    require(source.size() == profile.pfs_size, "Source outer PFS size differs from the candidate PFS range.");
    require(std::equal(source.begin(), source.end(),
                       pkg.begin() + static_cast<std::ptrdiff_t>(profile.pfs_offset)),
            "Candidate PFS bytes differ from the project's external PFS source.");
    std::cout << "PASS: candidate external PFS matches the project source byte-for-byte\n";
}

void test_full_reconstruction(const Bytes& reference, const Profile& profile) {
    PkgLayoutConfig config;
    config.content_id = profile.content_id;
    config.pfs_image_size = profile.pfs_size;
    config.body_offset = profile.body_offset;
    config.data_alignment = kDataAlignment;
    config.body_alignment = kBodyAlignment;

    const auto fixture = themepkg::pkgformat::make_theme_layout_reference_fixture();
    const PkgLayoutPlan plan = themepkg::pkgformat::build_theme_pkg_layout(config, fixture);
    require(plan.records.size() == profile.metas.size(), "Generated plan entry count mismatch.");
    require(plan.body_offset == profile.body_offset && plan.body_size == profile.body_size,
            "Generated body layout differs from the reference PKG.");
    require(plan.pfs_image_offset == profile.pfs_offset && plan.pfs_image_size == profile.pfs_size,
            "Generated PFS location differs from the reference PKG.");
    require(plan.package_size == reference.size(), "Generated package size differs from the reference PKG.");

    for (const auto& record : plan.records) {
        const Meta& actual = find_meta(profile, record.id);
        require(record.name_table_offset == actual.name_offset && record.flags1 == actual.flags1 &&
                record.flags2 == actual.flags2 && record.data_offset == actual.data_offset &&
                record.data_size == actual.data_size,
                "Generated metadata record differs from reference for entry ID " + std::to_string(record.id));
    }

    const Meta& names = find_meta(profile, kNamesId);
    require(plan.name_table_bytes.size() == names.data_size, "Generated ENTRY_NAMES size mismatch.");
    require(std::equal(plan.name_table_bytes.begin(), plan.name_table_bytes.end(),
                       reference.begin() + static_cast<std::ptrdiff_t>(names.data_offset)),
            "Generated ENTRY_NAMES bytes differ from the reference table.");

    const auto payloads = extract_payloads(reference, profile);
    const std::string initial(reinterpret_cast<const char*>(reference.data()), reference.size());
    std::stringstream output(initial, std::ios::in | std::ios::out | std::ios::binary);
    const auto write_report = themepkg::pkgformat::write_theme_pkg_body(output, plan, payloads);
    const std::string rebuilt_string = output.str();
    const Bytes rebuilt(rebuilt_string.begin(), rebuilt_string.end());

    require(write_report.entries_written == profile.entry_count, "Body writer did not report all entries written.");
    require(rebuilt.size() == reference.size(), "Body writer changed the complete PKG file length.");
    require(std::equal(reference.begin() + static_cast<std::ptrdiff_t>(profile.body_offset),
                       reference.begin() + static_cast<std::ptrdiff_t>(profile.pfs_offset),
                       rebuilt.begin() + static_cast<std::ptrdiff_t>(profile.body_offset)),
            "Rebuilt body is not byte-identical to the original body.");
    require(std::equal(reference.begin(), reference.end(), rebuilt.begin()),
            "Full PKG differs after rebuilding its body (header or PFS may have changed).");

    std::cout << "PASS: all 12 generated metadata records match the candidate\n";
    std::cout << "PASS: ENTRY_NAMES table matches byte-for-byte\n";
    std::cout << "PASS: reconstructed body matches byte-for-byte\n";
    std::cout << "PASS: complete PKG remains byte-identical; header and external PFS are untouched\n";
    std::cout << "REBUILT_BODY_BYTES=" << profile.body_size << "\n";
    std::cout << "PFS_BYTES_PRESERVED=" << profile.pfs_size << "\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2 && argc != 3) {
            std::cerr << "Usage: " << argv[0] << " <Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg> [Metal_sonic_theme_outer.pfs]\n";
            return 2;
        }
        const Bytes candidate = read_file(argv[1]);
        require(candidate.size() == 8978432u, "Candidate PKG file length differs from the Q11 profile.");
        const Profile profile = validate_structure(candidate);
        std::cout << "PASS: PKG header, theme flags, IRO_TAG, metadata, reserved bytes, ranges and alignment\n";
        if (argc == 3) require_source_pfs_matches(candidate, profile, argv[2]);
        std::cout << "PKG_SHA256=" << ps4theme::pkg::sha256_hex(candidate.data(), candidate.size()) << "\n";
        std::cout << "PASS: filename table offsets and NUL-terminated ASCII names\n";
        std::cout << "PASS: encrypted entries 0x20, 0x400 and 0x401 identified\n";

        require_digest_report_passes(candidate);
        test_full_reconstruction(candidate, profile);
        test_mutation_detection(candidate, profile);

        std::cout << "ENTRY_COUNT=" << profile.entry_count << "\n";
        std::cout << "ENCRYPTED_ENTRY_COUNT=3\n";
        std::cout << "DIGEST_CHECKS_PASSED=13\n";
        std::cout << "DIGEST_CHECKS_FAILED=0\n";
        std::cout << "DIGEST_CHECKS_SKIPPED=5\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "RESULT=FAIL: " << error.what() << "\n";
        return 1;
    }
}
