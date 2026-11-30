#include "pkg_system_entry_reference_audit.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

namespace themepkg::pkgformat {
namespace {
namespace fs = std::filesystem;
struct Expected { std::uint32_t id, flags1, flags2, size; };
constexpr std::array<Expected, 5> kExpected{{
    {0x00000010u, 0x60000000u, 0x00000000u, 0x0800u}, // entry keys
    {0x00000020u, 0xE0000000u, 0x00003000u, 0x0100u}, // encrypted image key
    {0x00000400u, 0x80000000u, 0x00003000u, 0x0400u}, // encrypted license.dat
    {0x00000401u, 0x80000000u, 0x00002000u, 0x0200u}, // encrypted license.info
    {0x00000409u, 0x00000000u, 0x00000000u, 0x2000u}, // PS reserved
}};
std::uint32_t be32(const std::vector<std::uint8_t>& b, std::size_t o) {
    if (o > b.size() || b.size() - o < 4) throw std::runtime_error("Truncated PKG header or metadata.");
    return (std::uint32_t(b[o]) << 24) | (std::uint32_t(b[o+1]) << 16) |
           (std::uint32_t(b[o+2]) << 8) | std::uint32_t(b[o+3]);
}
std::vector<std::uint8_t> read_all(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open reference PKG.");
    in.seekg(0, std::ios::end);
    const auto end = in.tellg();
    if (end < 0) throw std::runtime_error("Cannot determine reference PKG size.");
    if (static_cast<std::uint64_t>(end) > std::numeric_limits<std::size_t>::max())
        throw std::runtime_error("Reference PKG is too large for this process.");
    std::vector<std::uint8_t> b(static_cast<std::size_t>(end));
    in.seekg(0, std::ios::beg);
    if (!b.empty()) in.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()));
    if (!in && !b.empty()) throw std::runtime_error("Failed to read complete reference PKG.");
    return b;
}
} // namespace

SystemEntryReferenceAudit audit_theme_system_entries_in_reference_pkg(const std::string& path) {
    SystemEntryReferenceAudit out;
    try {
        const auto b = read_all(path);
        out.package_size = b.size();
        if (b.size() < 0x30u) throw std::runtime_error("PKG is shorter than its fixed header.");
        if (be32(b, 0x00) != 0x7F434E54u) throw std::runtime_error("PKG magic mismatch.");
        const std::uint32_t count = be32(b, 0x10);
        const std::uint32_t meta_off = be32(b, 0x18);
        const std::uint32_t body_off = be32(b, 0x24);
        const std::uint32_t body_size = be32(b, 0x2C);
        out.entry_count = count;
        if (count == 0 || count > 4096u) throw std::runtime_error("Unreasonable PKG metadata entry count.");
        const std::uint64_t meta_end = std::uint64_t(meta_off) + std::uint64_t(count) * 32u;
        const std::uint64_t body_end = std::uint64_t(body_off) + body_size;
        if (meta_end > b.size() || body_end > b.size() || body_end < body_off)
            throw std::runtime_error("PKG metadata or body range is outside the file.");

        for (const auto& expected : kExpected) {
            bool found = false;
            SystemEntryAuditItem item;
            for (std::uint32_t i = 0; i < count; ++i) {
                const std::size_t p = std::size_t(meta_off) + std::size_t(i) * 32u;
                const auto id = be32(b, p);
                if (id != expected.id) continue;
                if (found) throw std::runtime_error("Duplicate special system-entry ID in metadata.");
                found = true;
                item.id = id;
                item.flags1 = be32(b, p + 8u);
                item.flags2 = be32(b, p + 12u);
                item.data_offset = be32(b, p + 16u);
                item.data_size = be32(b, p + 20u);
            }
            if (!found) throw std::runtime_error("Missing special system-entry ID: " + std::to_string(expected.id));
            if (item.flags1 != expected.flags1 || item.flags2 != expected.flags2)
                throw std::runtime_error("Special system-entry flags mismatch for ID: " + std::to_string(expected.id));
            if (item.data_size != expected.size)
                throw std::runtime_error("Special system-entry size mismatch for ID: " + std::to_string(expected.id));
            const std::uint64_t end = std::uint64_t(item.data_offset) + item.data_size;
            if (item.data_offset < body_off || end > body_end || end > b.size())
                throw std::runtime_error("Special system-entry data range is outside the PKG body.");
            item.all_zero = true;
            for (std::uint64_t p = item.data_offset; p < end; ++p) {
                if (b[static_cast<std::size_t>(p)] != 0) { item.all_zero = false; break; }
            }
            if (item.id == 0x00000409u && !item.all_zero)
                throw std::runtime_error("PS_RESERVED_DAT is not zero-filled in this reference profile.");
            if (item.id != 0x00000409u && item.all_zero)
                throw std::runtime_error("Unexpected all-zero special system-entry payload.");
            out.items.push_back(item);
        }
        out.valid = true;
    } catch (const std::exception& e) {
        out.error = e.what();
        out.valid = false;
        out.items.clear();
    } catch (...) {
        out.error = "Unknown native error while auditing reference PKG system entries.";
        out.valid = false;
        out.items.clear();
    }
    return out;
}
} // namespace themepkg::pkgformat
