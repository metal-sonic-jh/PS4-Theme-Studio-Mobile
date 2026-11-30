#include "../app/src/main/cpp/pkg_engine/pkg_candidate_builder.h"

#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::vector<std::uint8_t> bytes(std::size_t n, std::uint8_t seed) {
    std::vector<std::uint8_t> v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<std::uint8_t>(seed + i * 13u);
    return v;
}
}

int main() {
    try {
        using namespace themepkg::pkgformat;
        PkgCandidateBuildOptions options;
        options.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        options.passcode = std::string(32, '0');
        options.entries = make_theme_layout_reference_fixture();
        options.pfs_image = bytes(4096, 0xA7);

        for (const auto& e : options.entries) {
            if (e.id == kEntryMetas || e.id == kEntryNames || e.id == kEntryDigests) continue;
            options.plaintext_payloads.push_back({e.id, bytes(static_cast<std::size_t>(e.data_size),
                static_cast<std::uint8_t>(e.id & 0xFFu))});
        }

        std::ostringstream out(std::ios::binary);
        const auto report = write_theme_pkg_candidate(out, options);
        const std::string raw = out.str();
        require(raw.size() == report.layout.package_size, "candidate size mismatch");
        require(report.bytes_written == raw.size(), "reported byte count mismatch");
        require(report.body.entries_written == 12u, "body entry count mismatch");
        require(!report.digest_fields_finalized, "candidate must not claim finalized digests");
        require(!report.header_signature_finalized, "candidate must not claim finalized signature");
        require(raw.compare(0, 4, std::string({static_cast<char>(0x7f), 'C', 'N', 'T'})) == 0, "PKG magic mismatch");
        for (std::size_t i = 0x5A0; i < 0x1100; ++i)
            require(static_cast<unsigned char>(raw[i]) == 0u, "reserved digest/signature area is not zero");
        const auto pfs_at = static_cast<std::size_t>(report.layout.pfs_image_offset);
        require(raw.compare(pfs_at, options.pfs_image.size(),
                            reinterpret_cast<const char*>(options.pfs_image.data()),
                            options.pfs_image.size()) == 0, "external PFS bytes mismatch");

        // Mutated PFS input size must be reflected in a distinct plan, not truncated.
        options.pfs_image.push_back(0x55);
        std::ostringstream out2(std::ios::binary);
        const auto report2 = write_theme_pkg_candidate(out2, options);
        require(report2.layout.pfs_image_size == options.pfs_image.size(), "PFS size was not propagated");
        require(report2.layout.package_size == report.layout.package_size + 1u,
                "package size did not track PFS size change");

        std::cout << "PASS: structural PKG candidate assembled\n"
                  << "PASS: header prefix and metadata layout emitted\n"
                  << "PASS: encrypted and plaintext body payload pipeline executed\n"
                  << "PASS: external PFS bytes preserved at planned offset\n"
                  << "PASS: digest/signature area explicitly remains unfinalized\n"
                  << "CANDIDATE_BYTES=" << report.bytes_written << "\n"
                  << "BODY_BYTES=" << report.layout.body_size << "\n"
                  << "PFS_OFFSET=" << report.layout.pfs_image_offset << "\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
