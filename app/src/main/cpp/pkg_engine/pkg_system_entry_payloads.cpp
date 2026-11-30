#include "pkg_system_entry_payloads.h"

#include "pkg_container_writer.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>

namespace themepkg::pkgformat {
namespace fs = std::filesystem;
namespace {
struct Spec { std::uint32_t id; const char* filename; std::size_t size; };
constexpr std::array<Spec, 5> kSpecs{{
    {kEntryKeys, "entry_keys.bin", 0x800u},
    {kEntryImageKey, "image_key.bin", 0x100u},
    {kEntryLicenseDat, "license.dat", 0x400u},
    {kEntryLicenseInfo, "license.info", 0x200u},
    {kEntryPsReservedDat, "psreserved.dat", 0x2000u},
}};

std::vector<std::uint8_t> read_exact_regular_file(const fs::path& path,
                                                   std::size_t expected_size) {
    std::error_code ec;
    const auto status = fs::symlink_status(path, ec);
    if (ec || fs::is_symlink(status) || !fs::is_regular_file(status))
        throw std::runtime_error(path.filename().string() + " must be a regular, non-symlink file.");
    const auto actual = fs::file_size(path, ec);
    if (ec || actual != expected_size)
        throw std::runtime_error(path.filename().string() + " has an incorrect size (expected " +
                                 std::to_string(expected_size) + " bytes).");
    if (actual > static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max()))
        throw std::runtime_error(path.filename().string() + " exceeds addressable memory.");
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open " + path.filename().string() + ".");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(actual));
    in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!in || in.gcount() != static_cast<std::streamsize>(bytes.size()))
        throw std::runtime_error("Short read from " + path.filename().string() + ".");
    return bytes;
}
} // namespace

ThemeSystemEntryPayloadReport load_theme_system_entry_payloads(
        const std::string& theme_root) {
    ThemeSystemEntryPayloadReport report;
    try {
        std::error_code ec;
        const fs::path root = fs::weakly_canonical(fs::path(theme_root), ec);
        if (ec || !fs::is_directory(root, ec) || ec)
            throw std::runtime_error("Theme project root is missing or inaccessible.");
        const fs::path dir = root / "GP4" / "system_entries";
        const auto dir_status = fs::symlink_status(dir, ec);
        if (ec || fs::is_symlink(dir_status) || !fs::is_directory(dir_status))
            throw std::runtime_error("GP4/system_entries is missing or is not a real directory.");

        std::vector<PkgBodyPayload> staged;
        staged.reserve(kSpecs.size());
        for (const auto& spec : kSpecs) {
            auto bytes = read_exact_regular_file(dir / spec.filename, spec.size);
            report.total_bytes += bytes.size();
            staged.push_back({spec.id, std::move(bytes)});
        }
        report.source_directory = dir.string();
        report.payloads = std::move(staged);
        report.valid = true;
    } catch (const std::exception& e) {
        report.error = e.what();
        report.valid = false;
        report.payloads.clear();
        report.total_bytes = 0;
    } catch (...) {
        report.error = "Unknown native error while loading Q23 system-entry payloads.";
        report.valid = false;
        report.payloads.clear();
        report.total_bytes = 0;
    }
    return report;
}

} // namespace themepkg::pkgformat
