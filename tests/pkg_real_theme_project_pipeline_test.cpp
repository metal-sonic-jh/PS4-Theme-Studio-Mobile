#include "pkg_real_theme_project_pipeline.h"
#include "pkg_sfo_digest_input.h"

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <iostream>
#include <string>
#include <vector>

namespace {
std::uint32_t read_be32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24U) |
           (static_cast<std::uint32_t>(p[1]) << 16U) |
           (static_cast<std::uint32_t>(p[2]) << 8U) |
           static_cast<std::uint32_t>(p[3]);
}

void require_entry_size(const std::vector<std::uint8_t>& pkg, std::uint32_t id,
                        std::size_t expected_size, const char* label) {
    if (pkg.size() < 0x20U) throw std::runtime_error("PKG header is truncated during METAS audit");
    const std::uint32_t count = read_be32(pkg.data() + 0x10U);
    const std::uint32_t table = read_be32(pkg.data() + 0x18U);
    if (count > 65535U || table > pkg.size())
        throw std::runtime_error("PKG METAS table header is invalid");
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint64_t at64 = static_cast<std::uint64_t>(table) +
                                   static_cast<std::uint64_t>(i) * 0x20U;
        if (at64 > pkg.size() || pkg.size() - static_cast<std::size_t>(at64) < 0x20U)
            throw std::runtime_error("PKG METAS record is truncated");
        const std::size_t at = static_cast<std::size_t>(at64);
        if (read_be32(pkg.data() + at) == id) {
            if (read_be32(pkg.data() + at + 20U) != expected_size)
                throw std::runtime_error(std::string(label) + " METAS size differs from the real project file size");
            return;
        }
    }
    throw std::runtime_error(std::string(label) + " is missing from PKG METAS");
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        std::cerr << "Usage: pkg_real_theme_project_pipeline_test <theme-root> <outer-pfs> [output-pkg]\n";
        return 2;
    }
    themepkg::special::RealThemeProjectBuildOptions options;
    options.theme_root = argv[1];
    options.outer_pfs_path = argv[2];
    const char* content_id = std::getenv("CONTENT_ID");
    const char* passcode = std::getenv("PASSCODE");
    if (content_id != nullptr && *content_id != '\0') {
        options.content_id = content_id;
    } else {
        const std::string sfo_path = options.theme_root + "/sce_sys/param.sfo";
        std::ifstream sfo_file(sfo_path, std::ios::binary);
        if (!sfo_file) {
            std::cerr << "FAIL: cannot open project sce_sys/param.sfo to determine CONTENT_ID\n";
            return 1;
        }
        const std::vector<std::uint8_t> sfo_bytes(
            (std::istreambuf_iterator<char>(sfo_file)), std::istreambuf_iterator<char>{});
        std::string identity_error;
        if (!ps4theme::pkg::read_param_sfo_string_field(
                sfo_bytes.data(), sfo_bytes.size(), "CONTENT_ID",
                &options.content_id, &identity_error)) {
            std::cerr << "FAIL: cannot read project PARAM.SFO CONTENT_ID: " << identity_error << "\n";
            return 1;
        }
    }
    // This is a test-only debug profile default. Production app JNI supplies
    // its debug profile internally and never reads an environment variable.
    options.passcode = passcode && *passcode ? passcode :
        "00000000000000000000000000000000";
    // Negative regression: a valid-shaped but different Content ID must not
    // be allowed to package this project's PARAM.SFO under another identity.
    auto mismatched_options = options;
    mismatched_options.content_id.back() =
        mismatched_options.content_id.back() == 'A' ? 'B' : 'A';
    std::vector<std::uint8_t> mismatch_pkg;
    const auto mismatch_report = themepkg::special::build_finalize_verify_real_theme_project_pkg(
        mismatched_options, mismatch_pkg);
    if (mismatch_report.success ||
        mismatch_report.error.find("Content ID mismatch") == std::string::npos) {
        std::cerr << "FAIL: a Content ID different from the project's PARAM.SFO was not rejected\n";
        return 1;
    }
    std::cout << "PASS foreign Content ID rejected against project PARAM.SFO\n";

    std::vector<std::uint8_t> pkg;
    const auto report = themepkg::special::build_finalize_verify_real_theme_project_pkg(options, pkg);
    if (!report.success) {
        std::cerr << "FAIL: " << report.error << "\n";
        return 1;
    }
    if (argc == 4) {
        std::ofstream out(argv[3], std::ios::binary | std::ios::trunc);
        if (!out) {
            std::cerr << "FAIL: cannot create output PKG file\n";
            return 1;
        }
        out.write(reinterpret_cast<const char*>(pkg.data()), static_cast<std::streamsize>(pkg.size()));
        out.close();
        if (!out) {
            std::cerr << "FAIL: could not finish writing output PKG file\n";
            return 1;
        }
        std::cout << "OUTPUT_PKG=" << argv[3] << "\n";
    }
    std::cout << "PASS real project preflight\n";
    std::cout << "CONTENT_ID_USED=" << options.content_id << "\n";
    std::cout << "CONTENT_ID_BYTES=" << options.content_id.size() << "\n";
    require_entry_size(pkg, themepkg::pkgformat::kEntryParamSfo,
                       report.payloads.param_sfo_bytes, "PARAM_SFO");
    require_entry_size(pkg, themepkg::pkgformat::kEntryIcon0Png,
                       report.payloads.icon0_bytes, "ICON0_PNG");
    require_entry_size(pkg, themepkg::pkgformat::kEntryPic1Png,
                       report.payloads.pic1_bytes, "PIC1_PNG");
    std::cout << "PASS real PARAM.SFO/ICON0/PIC1 and external PFS loaded\n";
    std::cout << "PASS PARAM.SFO/ICON0/PIC1 METAS sizes equal the actual project byte lengths\n";
    std::cout << "PASS real PARAM.SFO parsed and MajorParam generated: "
              << report.sfo_info.major_param_string << "\n";
    std::cout << "PASS complete special-entry candidate pipeline\n";
    std::cout << "PASS independent digest and header verifiers\n";
    std::cout << "PASS outer PFS preserved byte-for-byte\n";
    std::cout << "PKG_BYTES=" << pkg.size() << "\n";
    std::cout << "PFS_OFFSET=" << report.pfs_offset << " PFS_BYTES=" << report.pfs_bytes << "\n";
    std::cout << "DIGEST_CHECKS_PASSED=" << report.pipeline.digest_checks_passed << "\n";
    std::cout << "DIGEST_CHECKS_FAILED=" << report.pipeline.digest_checks_failed << "\n";
    std::cout << "DIGEST_CHECKS_SKIPPED=" << report.pipeline.digest_checks_skipped << "\n";
    std::cout << "RESULT=PASS\n";
    return 0;
}
