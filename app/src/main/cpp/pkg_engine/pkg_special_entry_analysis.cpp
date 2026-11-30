#include "pkg_special_entry_analysis.h"
#include "pkg_engine_crypto.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace themepkg::pkg {
namespace fs = std::filesystem;
namespace {
using Bytes = std::vector<std::uint8_t>;
Bytes read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + p.filename().string());
    Bytes b((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (!in.eof() && in.fail()) throw std::runtime_error("read failed: " + p.filename().string());
    return b;
}
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
bool all_zero(const std::uint8_t* p, std::size_t n) {
    return std::all_of(p, p+n, [](std::uint8_t x){ return x == 0; });
}
std::uint16_t be16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((static_cast<unsigned>(p[0]) << 8) | p[1]);
}
std::uint32_t be32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | p[3];
}
void check_ascii_field(const Bytes& b, std::size_t off, const std::string& s) {
    require(off + s.size() <= b.size(), "ASCII field outside entry");
    require(std::equal(s.begin(), s.end(), b.begin()+static_cast<std::ptrdiff_t>(off)),
            "Content ID mismatch in special entry");
}
Bytes content_id_seed(const std::string& content_id) {
    require(content_id.size() == 36, "Content ID must contain exactly 36 ASCII characters");
    Bytes padded(48, 0);
    std::copy(content_id.begin(), content_id.end(), padded.begin());
    const auto h = themepkg::crypto::sha256(padded.data(), padded.size());
    return Bytes(h.begin(), h.end());
}
}

SpecialEntryAnalysisReport analyze_special_entry_reference(
    const std::string& directory, const std::string& content_id, const std::string& passcode) {
    SpecialEntryAnalysisReport out;
    try {
        require(passcode.size() == 32, "Passcode must contain exactly 32 ASCII characters");
        const fs::path root(directory);
        const Bytes keys = read_file(root/"KEYS.plaintext.bin");
        const Bytes image_key = read_file(root/"IMAGE_KEY.plaintext.bin");
        const Bytes general = read_file(root/"GENERAL_DIGESTS.plaintext.bin");
        const Bytes rif = read_file(root/"LICENSE_DAT.plaintext.bin");
        const Bytes license_info = read_file(root/"LICENSE_INFO.plaintext.bin");
        const Bytes reserved = read_file(root/"PSRESERVED_DAT.plaintext.bin");
        require(keys.size()==0x800, "ENTRY_KEYS must be 0x800 bytes");
        require(image_key.size()==0x100, "IMAGE_KEY must be 0x100 bytes");
        require(general.size()==0x180, "GENERAL_DIGESTS must be 0x180 bytes for type 0x100");
        require(rif.size()==0x400, "LICENSE_DAT must be 0x400 bytes");
        require(license_info.size()==0x200, "LICENSE_INFO must be 0x200 bytes");
        require(reserved.size()==0x2000, "PSRESERVED_DAT must be 0x2000 bytes");
        out.checks.emplace_back("six plaintext special-entry files and reference sizes");

        const Bytes seed = content_id_seed(content_id);
        require(std::equal(seed.begin(), seed.end(), keys.begin()), "ENTRY_KEYS seed digest mismatch");
        for (std::uint32_t i=0; i<7; ++i) {
            const auto derived = themepkg::crypto::derive_content_key(content_id, passcode, i);
            const auto hash = themepkg::crypto::sha256(derived.data(), derived.size());
            for (std::size_t j=0; j<32; ++j)
                require(keys[32+i*32+j] == static_cast<std::uint8_t>(hash[j] ^ derived[j]),
                        "ENTRY_KEYS derived-key digest mismatch");
        }
        out.checks.emplace_back("ENTRY_KEYS seed digest and all seven derived-key digests");

        require(general[0]==0xD2 && general[1]==0x56 && be16(general.data()+2)==0x0100,
                "GENERAL_DIGESTS magic/type mismatch");
        require(all_zero(general.data()+4,24), "GENERAL_DIGESTS reserved header bytes are not zero");
        require(be32(general.data()+0x1c)==0x6e, "GENERAL_DIGESTS enabled-digest mask mismatch");
        require(!all_zero(general.data()+0x20,32) && !all_zero(general.data()+0x40,32) &&
                !all_zero(general.data()+0x60,32), "GENERAL_DIGESTS required reference hashes missing");
        require(all_zero(general.data()+0x80,32), "Unexpected SystemDigest in reference");
        require(all_zero(general.data()+0xe0,0xa0), "GENERAL_DIGESTS reserved tail is not zero");
        out.checks.emplace_back("GENERAL_DIGESTS header, mask 0x6E, digest slots and reserved area");

        require(rif[0]=='R' && rif[1]=='I' && rif[2]=='F' && rif[3]==0, "LICENSE_DAT RIF magic mismatch");
        require(be16(rif.data()+4)==1 && be16(rif.data()+6)==0xffff, "LICENSE_DAT version/unknown fields mismatch");
        check_ascii_field(rif,0x20,content_id);
        require(all_zero(rif.data()+0x44,12), "LICENSE_DAT Content ID padding is not zero");
        require(be16(rif.data()+0x50)==0x0200 && be16(rif.data()+0x52)==0x000f &&
                be16(rif.data()+0x54)==0x001b && be16(rif.data()+0x56)==0,
                "LICENSE_DAT debug license/DRM/content/SKU fields mismatch");
        require(be32(rif.data()+0x64)==1, "LICENSE_DAT Unk_64 field mismatch");
        require(all_zero(rif.data()+0x240,0x20), "LICENSE_DAT reference DiscKey is not zero");
        require(std::equal(seed.begin(),seed.begin()+16,rif.begin()+0x260), "LICENSE_DAT SecretIv mismatch");
        require(!all_zero(rif.data()+0x270,0x90), "LICENSE_DAT encrypted debug Secret is unexpectedly empty");
        out.checks.emplace_back("LICENSE_DAT RIF fields, Content ID, debug profile and encrypted Secret layout");

        check_ascii_field(license_info,0,content_id);
        require(all_zero(license_info.data()+0x24,12), "LICENSE_INFO Content ID padding is not zero");
        require(all_zero(license_info.data()+0x30,16), "LICENSE_INFO entitlement field is not empty in reference");
        require(be32(license_info.data()+0x40)==0 && be32(license_info.data()+0x44)==0x1b &&
                be32(license_info.data()+0x48)==0 && be32(license_info.data()+0x4c)==1,
                "LICENSE_INFO scalar fields mismatch");
        require(all_zero(license_info.data()+0x50,0x1b0), "LICENSE_INFO trailing padding is not zero");
        out.checks.emplace_back("LICENSE_INFO Content ID, entitlement and AC type fields");

        require(all_zero(reserved.data(),reserved.size()), "PSRESERVED_DAT is not all zero in reference");
        out.checks.emplace_back("PSRESERVED_DAT confirmed zero-filled 0x2000-byte entry");
        out.checks.emplace_back("IMAGE_KEY recognized as 256-byte opaque RSA-wrapped EKPFS payload");
        out.valid = true;
    } catch (const std::exception& e) { out.error=e.what(); }
    return out;
}
} // namespace themepkg::pkg
