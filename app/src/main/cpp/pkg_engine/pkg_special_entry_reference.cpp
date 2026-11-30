#include "pkg_special_entry_reference.h"
#include "pkg_container_writer.h"
#include "pkg_entry_encryption.h"
#include "pkg_engine_crypto.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace themepkg::pkgformat {
namespace fs = std::filesystem;
namespace {
using Bytes = std::vector<std::uint8_t>;
struct Spec { std::uint32_t id, size, flags1, flags2; const char* name; };
constexpr std::array<Spec, 6> kSpecs{{
    {kEntryKeys, 0x800u, 0x60000000u, 0x00000000u, "KEYS"},
    {kEntryImageKey, 0x100u, 0xE0000000u, 0x00003000u, "IMAGE_KEY"},
    {kEntryGeneralDigests, 0x180u, 0x60000000u, 0x00000000u, "GENERAL_DIGESTS"},
    {kEntryLicenseDat, 0x400u, 0x80000000u, 0x00003000u, "LICENSE_DAT"},
    {kEntryLicenseInfo, 0x200u, 0x80000000u, 0x00002000u, "LICENSE_INFO"},
    {kEntryPsReservedDat, 0x2000u, 0x00000000u, 0x00000000u, "PSRESERVED_DAT"}
}};
std::uint32_t be32(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 4) throw std::runtime_error("Truncated PKG 32-bit field.");
    return (std::uint32_t(b[p]) << 24) | (std::uint32_t(b[p+1]) << 16) |
           (std::uint32_t(b[p+2]) << 8) | std::uint32_t(b[p+3]);
}
std::string hex(const std::uint8_t* p, std::size_t n) {
    std::ostringstream o; o << std::hex << std::setfill('0');
    for (std::size_t i=0;i<n;++i) o << std::setw(2) << unsigned(p[i]);
    return o.str();
}
std::string sha(const Bytes& b) {
    const auto h = crypto::sha256(b.data(), b.size()); return hex(h.data(), h.size());
}
Bytes read_all(const std::string& path) {
    std::ifstream f(path, std::ios::binary); if (!f) throw std::runtime_error("Cannot open reference PKG.");
    f.seekg(0,std::ios::end); const auto n=f.tellg();
    if (n < 0 || static_cast<std::uint64_t>(n) > (8ull<<30)) throw std::runtime_error("Invalid or oversized reference PKG.");
    f.seekg(0,std::ios::beg); Bytes b(static_cast<std::size_t>(n));
    if (!b.empty()) f.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()));
    if (!f && !b.empty()) throw std::runtime_error("Failed reading reference PKG.");
    return b;
}
void write_all(const fs::path& p, const Bytes& b) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc); if (!f) throw std::runtime_error("Cannot create output entry file.");
    if (!b.empty()) f.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
    if (!f) throw std::runtime_error("Failed writing output entry file.");
}
}
SpecialEntryDumpReport dump_theme_special_entries(const std::string& pkg_path,
        const std::string& output_directory, const std::string& passcode) {
    SpecialEntryDumpReport r;
    try {
        if (passcode.size()!=32) throw std::runtime_error("Passcode must contain exactly 32 characters.");
        const Bytes pkg=read_all(pkg_path);
        if (pkg.size()<0x1000 || be32(pkg,0)!=0x7f434e54u) throw std::runtime_error("Not a valid PS4 PKG header.");
        const std::uint32_t count=be32(pkg,0x10), table=be32(pkg,0x18);
        const std::uint64_t body= (std::uint64_t(be32(pkg,0x20))<<32) | be32(pkg,0x24);
        const std::uint64_t body_size=(std::uint64_t(be32(pkg,0x28))<<32) | be32(pkg,0x2c);
        if (count==0 || count>4096 || table>pkg.size() || std::uint64_t(count)*32>pkg.size()-table)
            throw std::runtime_error("PKG metadata table range is invalid.");
        if (body>pkg.size() || body_size>pkg.size()-body) throw std::runtime_error("PKG body range is invalid.");
        r.content_id.assign(reinterpret_cast<const char*>(pkg.data()+0x40),36);
        if (r.content_id.size()!=36) throw std::runtime_error("Invalid Content ID.");
        fs::create_directories(output_directory);
        std::array<bool, kSpecs.size()> found{};
        for (std::uint32_t i=0;i<count;++i) {
            const std::size_t m=static_cast<std::size_t>(table)+std::size_t(i)*32;
            const std::uint32_t id=be32(pkg,m);
            for (std::size_t s=0;s<kSpecs.size();++s) if (id==kSpecs[s].id) {
                if (found[s]) throw std::runtime_error(std::string("Duplicate special entry: ")+kSpecs[s].name);
                found[s]=true; const auto& spec=kSpecs[s];
                const std::uint32_t nameoff=be32(pkg,m+4), f1=be32(pkg,m+8), f2=be32(pkg,m+12), off=be32(pkg,m+16), size=be32(pkg,m+20);
                if (f1!=spec.flags1 || f2!=spec.flags2 || size!=spec.size)
                    throw std::runtime_error(std::string("Reference flags/size mismatch for ")+spec.name);
                if (off<body || off>pkg.size() || size>pkg.size()-off || std::uint64_t(off)+size>body+body_size)
                    throw std::runtime_error(std::string("Entry range outside PKG body: ")+spec.name);
                Bytes disk(pkg.begin()+off,pkg.begin()+off+size), plain=disk;
                const bool encrypted=(f1&0x80000000u)!=0;
                if (encrypted) {
                    ps4theme::pkg::EntryMetaForEncryption meta{id,nameoff,f1,f2,off,size};
                    plain=ps4theme::pkg::decrypt_pkg_entry(disk,meta,r.content_id,passcode);
                }
                const fs::path base=fs::path(output_directory)/spec.name;
                write_all(base.string()+".ondisk.bin",disk);
                write_all(base.string()+".plaintext.bin",plain);
                SpecialEntryDumpRecord rec; rec.id=id; rec.flags1=f1; rec.flags2=f2; rec.data_offset=off;
                rec.data_size=size; rec.decrypted=encrypted; rec.name=spec.name;
                rec.ciphertext_sha256=sha(disk); rec.plaintext_sha256=sha(plain); r.entries.push_back(rec);
            }
        }
        for (std::size_t i=0;i<found.size();++i) if (!found[i])
            throw std::runtime_error(std::string("Missing required reference entry: ")+kSpecs[i].name);
        std::ofstream report(fs::path(output_directory)/"SPECIAL_ENTRIES_REPORT.txt",std::ios::trunc);
        if (!report) throw std::runtime_error("Cannot create extraction report.");
        report << "CONTENT_ID=" << r.content_id << "\n";
        for (const auto& e:r.entries) report << e.name << " ID=0x" << std::hex << e.id << std::dec
            << " OFFSET=" << e.data_offset << " SIZE=" << e.data_size
            << " FLAGS1=0x" << std::hex << e.flags1 << " FLAGS2=0x" << e.flags2 << std::dec
            << " ENCRYPTED=" << (e.decrypted?"YES":"NO") << "\n  ONDISK_SHA256=" << e.ciphertext_sha256
            << "\n  PLAINTEXT_SHA256=" << e.plaintext_sha256 << "\n";
        if (!report) throw std::runtime_error("Failed writing extraction report.");
        r.success=true;
    } catch (const std::exception& e) { r.error=e.what(); }
    return r;
}
}
