#include "pkg_container_writer.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using themepkg::pkgformat::PkgEntryInput;
using themepkg::pkgformat::PkgLayoutConfig;
using themepkg::pkgformat::PkgLayoutPlan;
using themepkg::pkgformat::build_theme_pkg_layout;
using themepkg::pkgformat::make_theme_layout_reference_fixture;

namespace {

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

void expect_rejected(const std::string& label, const PkgLayoutConfig& config,
                     const std::vector<PkgEntryInput>& entries) {
    bool rejected = false;
    try {
        (void)build_theme_pkg_layout(config, entries);
    } catch (const std::exception&) {
        rejected = true;
    }
    expect(rejected, "Invalid input was not rejected: " + label);
}

void compare_reference(const std::string& path, const PkgLayoutPlan& plan) {
    const std::vector<uint8_t> pkg = read_file(path);
    expect(pkg.size() == 8978432u, "Reference PKG length is not 8,978,432 bytes.");
    expect(pkg.size() >= 0x5A0u, "Reference PKG is shorter than the header prefix.");
    expect(pkg[0] == 0x7f && pkg[1] == 'C' && pkg[2] == 'N' && pkg[3] == 'T', "Reference PKG magic mismatch.");
    expect(read_u32_be(pkg, 0x10) == 12u, "Reference PKG entry count mismatch.");
    expect(read_u32_be(pkg, 0x18) == plan.meta_table_offset, "Reference metadata-table offset mismatch.");
    expect(read_u64_be(pkg, 0x20) == plan.body_offset, "Reference body offset mismatch.");
    expect(read_u64_be(pkg, 0x28) == plan.body_size, "Reference body size mismatch.");
    expect(read_u32_be(pkg, 0x74) == 0x1Bu, "Reference content type is not AC.");
    expect(read_u32_be(pkg, 0x98) == 2u, "Reference IRO_TAG is not 2.");
    expect(read_u64_be(pkg, 0x410) == plan.pfs_image_offset, "Reference PFS image offset mismatch.");
    expect(read_u64_be(pkg, 0x418) == plan.pfs_image_size, "Reference PFS image size mismatch.");
    expect(read_u64_be(pkg, 0x430) == plan.package_size, "Reference package size mismatch.");

    const size_t table_offset = static_cast<size_t>(read_u32_be(pkg, 0x18));
    expect(table_offset <= pkg.size() && plan.meta_table_bytes.size() <= pkg.size() - table_offset,
           "Reference metadata table is outside the PKG bounds.");
    expect(std::equal(plan.meta_table_bytes.begin(), plan.meta_table_bytes.end(), pkg.begin() + static_cast<std::ptrdiff_t>(table_offset)),
           "Generated metadata table differs from the reference PKG bytes.");

    const auto names_record = std::find_if(plan.records.begin(), plan.records.end(), [](const auto& record) {
        return record.id == 0x200u;
    });
    expect(names_record != plan.records.end(), "ENTRY_NAMES record not found in generated table.");
    const size_t names_offset = names_record->data_offset;
    expect(names_offset <= pkg.size() && plan.name_table_bytes.size() <= pkg.size() - names_offset,
           "Reference filename table is outside the PKG bounds.");
    expect(std::equal(plan.name_table_bytes.begin(), plan.name_table_bytes.end(), pkg.begin() + static_cast<std::ptrdiff_t>(names_offset)),
           "Generated filename table differs from the reference PKG bytes.");

    expect(read_u32_be(plan.header_prefix, 0x10) == 12u, "Generated header entry count mismatch.");
    expect(read_u32_be(plan.header_prefix, 0x18) == plan.meta_table_offset, "Generated header table offset mismatch.");
    expect(read_u32_be(plan.header_prefix, 0x1c) == 0xD80u, "Generated header main entry data size mismatch.");
    expect(read_u32_be(plan.header_prefix, 0x74) == 0x1Bu, "Generated header content type mismatch.");
    expect(read_u32_be(plan.header_prefix, 0x98) == 2u, "Generated header IRO_TAG mismatch.");
    expect(read_u64_be(plan.header_prefix, 0x410) == plan.pfs_image_offset, "Generated header PFS offset mismatch.");
    expect(read_u64_be(plan.header_prefix, 0x430) == plan.package_size, "Generated header package size mismatch.");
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
        const std::vector<PkgEntryInput> fixture = make_theme_layout_reference_fixture();
        const PkgLayoutPlan plan = build_theme_pkg_layout(config, fixture);

        expect(plan.records.size() == 12u, "Expected 12 metadata records.");
        expect(plan.meta_table_bytes.size() == 0x180u, "Expected a 0x180-byte metadata table.");
        expect(plan.name_table_bytes.size() == 0x1Eu, "Expected a 0x1E-byte filename table.");
        expect(plan.meta_table_offset == 0x2A80u, "Expected metadata table at 0x2A80.");
        expect(plan.body_offset == 0x2000u, "Expected body offset 0x2000.");
        expect(plan.body_size == 0x17E000u, "Expected body size 0x17E000.");
        expect(plan.pfs_image_offset == 0x180000u, "Expected PFS image offset 0x180000.");
        expect(plan.pfs_image_size == 0x710000u, "Expected PFS image size 0x710000.");
        expect(plan.package_size == 0x890000u, "Expected package size 0x890000.");
        expect(plan.main_entry_data_size == 0xD80u, "Expected main entry data size 0xD80.");
        expect(plan.header_prefix.size() == 0x5A0u, "Expected a 0x5A0-byte structural header prefix.");

        if (argc > 1) {
            compare_reference(argv[1], plan);
            std::cout << "REFERENCE_TABLE_MATCH=YES\n";
            std::cout << "REFERENCE_NAME_TABLE_MATCH=YES\n";
            std::cout << "REFERENCE_HEADER_LAYOUT_MATCH=YES\n";
        }

        std::vector<PkgEntryInput> duplicate = fixture;
        duplicate.push_back(fixture.front());
        expect_rejected("duplicate entry ID", config, duplicate);

        PkgLayoutConfig bad_content_id = config;
        bad_content_id.content_id = "BAD-CONTENT-ID";
        expect_rejected("invalid Content ID", bad_content_id, fixture);

        PkgLayoutConfig bad_alignment = config;
        bad_alignment.data_alignment = 24u;
        expect_rejected("non-power-of-two alignment", bad_alignment, fixture);

        std::vector<PkgEntryInput> bad_name = fixture;
        bad_name[8].name = "../param.sfo";
        expect_rejected("unsafe path in entry name", config, bad_name);

        std::cout << "OK: system-theme PKG metadata/layout writer self-test passed\n";
        std::cout << "ENTRIES=" << plan.records.size() << "\n";
        std::cout << "META_TABLE_OFFSET=" << plan.meta_table_offset << "\n";
        std::cout << "BODY_OFFSET=" << plan.body_offset << " BODY_SIZE=" << plan.body_size << "\n";
        std::cout << "PFS_OFFSET=" << plan.pfs_image_offset << " PFS_BYTES=" << plan.pfs_image_size << "\n";
        std::cout << "PKG_BYTES=" << plan.package_size << " MAIN_ENTRY_BYTES=" << plan.main_entry_data_size << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
