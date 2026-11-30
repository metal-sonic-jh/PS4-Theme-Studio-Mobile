#include "pkg_header_signature.h"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

using Bytes = std::vector<std::uint8_t>;
static Bytes read_file(const char* path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    return Bytes(std::istreambuf_iterator<char>(in), {});
}
static bool check(bool ok, const std::string& label) {
    std::cout << (ok ? "PASS: " : "FAIL: ") << label << '\n';
    return ok;
}
int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "USAGE: pkg_header_signature_finalize_selftest <reference.pkg>\n";
        return 2;
    }
    Bytes original = read_file(argv[1]);
    bool ok = !original.empty();
    ok &= check(!original.empty(), "reference PKG loaded");
    if (original.empty()) return 1;

    Bytes regenerated = original;
    const auto report = ps4theme::pkg::finalize_pkg_header_signature(regenerated);
    ok &= check(report.structure_valid && report.header_digest_matches && report.signature_reproduced,
                "header digest and deterministic fPKG signature finalized and verified");
    ok &= check(regenerated == original,
                "finalizing an already-finalized reference is byte-identical and idempotent");

    Bytes changed = original;
    changed[0x30] ^= 0x5a;
    const auto changed_report = ps4theme::pkg::finalize_pkg_header_signature(changed);
    ok &= check(changed_report.structure_valid && changed_report.header_digest_matches &&
                changed_report.signature_reproduced,
                "modified header receives a matching digest and deterministic signature");
    ok &= check(changed != original, "finalized modified header differs from original reference");

    Bytes short_buffer(0x10ff, 0);
    const auto short_report = ps4theme::pkg::finalize_pkg_header_signature(short_buffer);
    ok &= check(!short_report.structure_valid && !short_report.error.empty(),
                "truncated buffer is rejected without out-of-range writes");
    std::cout << "NOTE: deterministic fPKG signature reproduction is not Sony authenticity verification.\n";
    std::cout << "RESULT=" << (ok ? "PASS" : "FAIL") << '\n';
    return ok ? 0 : 1;
}
