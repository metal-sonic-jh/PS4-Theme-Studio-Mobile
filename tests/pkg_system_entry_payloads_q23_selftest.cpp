#include "../app/src/main/cpp/pkg_engine/pkg_system_entry_payloads.h"
#include "pkg_container_writer.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
void write_file(const fs::path& p, std::size_t n, std::uint8_t seed) {
    std::ofstream out(p, std::ios::binary);
    if (!out) throw std::runtime_error("cannot create test payload");
    for (std::size_t i = 0; i < n; ++i) out.put(static_cast<char>(seed + i * 7u));
}
}
int main() {
    std::error_code ec;
    const fs::path root = fs::temp_directory_path() / "ps4ts_q23_system_entries_selftest";
    try {
        using namespace themepkg::pkgformat;
        fs::remove_all(root, ec);
        fs::create_directories(root / "GP4/system_entries");
        struct Spec { std::uint32_t id; const char* name; std::size_t size; };
        const std::array<Spec, 5> specs{{
            {kEntryKeys, "entry_keys.bin", 0x800u},
            {kEntryImageKey, "image_key.bin", 0x100u},
            {kEntryLicenseDat, "license.dat", 0x400u},
            {kEntryLicenseInfo, "license.info", 0x200u},
            {kEntryPsReservedDat, "psreserved.dat", 0x2000u},
        }};
        for (std::size_t i = 0; i < specs.size(); ++i)
            write_file(root / "GP4/system_entries" / specs[i].name, specs[i].size,
                       static_cast<std::uint8_t>(0x31u + i));
        auto good = load_theme_system_entry_payloads(root.string());
        require(good.valid && good.payloads.size() == 5u, "valid five-entry source set rejected");
        require(good.total_bytes == 0x800u + 0x100u + 0x400u + 0x200u + 0x2000u,
                "total source byte count is wrong");
        for (std::size_t i = 0; i < specs.size(); ++i) {
            require(good.payloads[i].id == specs[i].id, "entry ID mapping/order mismatch");
            require(good.payloads[i].bytes.size() == specs[i].size, "entry size mismatch");
        }
        std::cout << "PASS Q23 maps all five system-entry source files to exact PKG IDs\n";

        write_file(root / "GP4/system_entries/license.info", 0x1F0u, 0x77u);
        auto bad_size = load_theme_system_entry_payloads(root.string());
        require(!bad_size.valid && bad_size.payloads.empty() && bad_size.total_bytes == 0,
                "incorrect-size payload was not rejected atomically");
        std::cout << "PASS incorrect size is rejected and partial payload output is cleared\n";

        fs::remove(root / "GP4/system_entries/license.info");
        auto missing = load_theme_system_entry_payloads(root.string());
        require(!missing.valid && missing.payloads.empty(), "missing payload was not rejected");
        std::cout << "PASS missing system entry is rejected\n";

        fs::remove_all(root, ec);
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        fs::remove_all(root, ec);
        return 1;
    }
}
