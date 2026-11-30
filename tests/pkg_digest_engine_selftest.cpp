#include "pkg_digest_engine.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

using ps4theme::pkg::PkgDigestReport;
using ps4theme::pkg::verify_pkg_digests;
using ps4theme::pkg::sha256_hex;

namespace {

bool expect(bool condition, const std::string& label) {
    std::cout << (condition ? "PASS: " : "FAIL: ") << label << '\n';
    return condition;
}

bool has_check(const PkgDigestReport& report, const std::string& name, bool passed) {
    for (const auto& check : report.checks) {
        if (check.name == name) return check.performed && check.passed == passed;
    }
    return false;
}

std::vector<std::uint8_t> read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

void print_report(const PkgDigestReport& report) {
    std::cout << "ENTRY_COUNT=" << report.entry_count << '\n';
    std::cout << "SC_ENTRY_COUNT=" << report.sc_entry_count << '\n';
    std::cout << "BODY_OFFSET=" << report.body_offset << " BODY_SIZE=" << report.body_size << '\n';
    std::cout << "PFS_OFFSET=" << report.pfs_offset << " PFS_SIZE=" << report.pfs_size << '\n';
    for (const auto& check : report.checks) {
        std::cout << (check.performed ? (check.passed ? "[PASS] " : "[FAIL] ") : "[SKIP] ")
                  << check.name << " — " << check.detail << '\n';
    }
    std::cout << "CHECKS_PASSED=" << report.passed_count()
              << " CHECKS_FAILED=" << report.failed_count()
              << " CHECKS_SKIPPED=" << report.skipped_count() << '\n';
}

} // namespace

int main(int argc, char** argv) {
    bool ok = true;
    const std::string empty_hash = sha256_hex(nullptr, 0U);
    const std::string abc = "abc";
    const std::string abc_hash = sha256_hex(reinterpret_cast<const std::uint8_t*>(abc.data()), abc.size());
    ok &= expect(empty_hash == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "SHA-256 empty vector");
    ok &= expect(abc_hash == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "SHA-256 abc vector");

    if (argc < 2) {
        std::cerr << "USAGE: pkg_digest_engine_selftest <reference.pkg>\n";
        return 2;
    }
    const std::vector<std::uint8_t> reference = read_file(argv[1]);
    if (reference.empty()) {
        std::cerr << "ERROR: could not read reference PKG: " << argv[1] << '\n';
        return 2;
    }

    const PkgDigestReport report = verify_pkg_digests(reference.data(), reference.size());
    print_report(report);
    ok &= expect(report.structure_valid, "reference PKG structure");
    ok &= expect(report.all_performed_checks_passed(), "all performed reference digest checks");
    ok &= expect(report.failed_count() == 0U, "reference has zero digest mismatches");
    ok &= expect(has_check(report, "Header digest (0xFE0)", true), "header digest matches");
    ok &= expect(has_check(report, "PFS signed digest", true), "PFS first-block digest matches");
    ok &= expect(has_check(report, "PFS image digest", true), "PFS image digest matches");
    ok &= expect(has_check(report, "Per-entry digests", true), "all entry digests match");
    ok &= expect(has_check(report, "Digest table hash", true), "digest-table hash matches");
    ok &= expect(has_check(report, "Body digest", true), "body digest matches");
    ok &= expect(has_check(report, "SC entries 1 hash", true), "SC entries 1 hash matches");
    ok &= expect(has_check(report, "SC entries 2 hash", true), "SC entries 2 hash matches");
    ok &= expect(has_check(report, "General header digest", true), "GENERAL_DIGESTS header digest matches");
    ok &= expect(has_check(report, "General game digest", true), "GENERAL_DIGESTS game digest matches");

    if (report.pfs_size > 0x20000U && report.pfs_offset + 0x20000U < reference.size()) {
        std::vector<std::uint8_t> damaged_pfs = reference;
        damaged_pfs[static_cast<std::size_t>(report.pfs_offset + 0x20000U)] ^= 0x01U;
        const PkgDigestReport pfs_report = verify_pkg_digests(damaged_pfs.data(), damaged_pfs.size());
        ok &= expect(has_check(pfs_report, "PFS image digest", false), "tampered PFS is detected");
        ok &= expect(has_check(pfs_report, "PFS signed digest", true), "PFS first-block digest is scoped to first 0x10000 bytes");
    } else {
        ok &= expect(false, "reference PFS is large enough for corruption test");
    }

    if (report.body_offset + 0x3000U < reference.size()) {
        std::vector<std::uint8_t> damaged_body = reference;
        damaged_body[static_cast<std::size_t>(report.body_offset + 0x3000U)] ^= 0x01U;
        const PkgDigestReport body_report = verify_pkg_digests(damaged_body.data(), damaged_body.size());
        ok &= expect(has_check(body_report, "Body digest", false), "tampered body is detected");
        ok &= expect(has_check(body_report, "Per-entry digests", false), "tampered body entry digest is detected");
    } else {
        ok &= expect(false, "reference body is large enough for corruption test");
    }

    const PkgDigestReport truncated = verify_pkg_digests(reference.data(), 32U);
    ok &= expect(!truncated.structure_valid, "truncated PKG is rejected safely");

    std::cout << (ok ? "RESULT=PASS" : "RESULT=FAIL") << '\n';
    return ok ? 0 : 1;
}
