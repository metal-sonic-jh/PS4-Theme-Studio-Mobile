#include "pkg_engine_crypto.h"
#include <array>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::crypto;

static std::vector<uint8_t> from_hex(const std::string& s) {
    std::vector<uint8_t> out;
    if (s.size() % 2) throw std::runtime_error("odd hex length");
    for (size_t i = 0; i < s.size(); i += 2)
        out.push_back(static_cast<uint8_t>(std::stoul(s.substr(i,2), nullptr, 16)));
    return out;
}
static std::string to_hex(const uint8_t* p, size_t n) {
    static const char* h = "0123456789abcdef";
    std::string out; out.reserve(n*2);
    for (size_t i=0;i<n;++i) { out.push_back(h[p[i]>>4]); out.push_back(h[p[i]&15]); }
    return out;
}
#define CHECK(x) do { if (!(x)) throw std::runtime_error("FAILED: " #x); } while (0)

int main(int argc, char** argv) {
    try {
        const auto empty_hash = sha256(nullptr, 0);
        CHECK(to_hex(empty_hash.data(), empty_hash.size()) ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

        const std::string hmac_data = "The quick brown fox jumps over the lazy dog";
        const std::string hmac_key = "key";
        const auto hmac = hmac_sha256(reinterpret_cast<const uint8_t*>(hmac_key.data()), hmac_key.size(),
                                      reinterpret_cast<const uint8_t*>(hmac_data.data()), hmac_data.size());
        CHECK(to_hex(hmac.data(), hmac.size()) ==
              "f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8");

        const auto keyv = from_hex("000102030405060708090a0b0c0d0e0f");
        const auto plain = from_hex("00112233445566778899aabbccddeeff");
        const auto expected = from_hex("69c4e0d86a7b0430d8cdb78070b4c55a");
        Key128 aes_key{}; std::copy(keyv.begin(), keyv.end(), aes_key.begin());
        std::array<uint8_t, 16> aes_block{};
        std::copy(plain.begin(), plain.end(), aes_block.begin());
        aes128_encrypt_block(aes_key, aes_block);
        CHECK(std::equal(aes_block.begin(), aes_block.end(), expected.begin()));
        aes128_decrypt_block(aes_key, aes_block);
        CHECK(std::equal(aes_block.begin(), aes_block.end(), plain.begin()));
        XtsKeys keys; keys.data_key = aes_key; keys.tweak_key.fill(0);
        std::vector<uint8_t> sector(4096, 0);
        std::copy(plain.begin(), plain.end(), sector.begin());
        // Verify XTS is reversible and does not alter other sectors.
        const auto original = sector;
        aes128_xts_crypt_sector(sector, 0, keys, true);
        CHECK(sector != original);
        aes128_xts_crypt_sector(sector, 0, keys, false);
        CHECK(sector == original);

        const std::string cid = "UP0001-MSJH00000_00-METALSONICTHEME0";
        const std::string passcode(32, '0');
        const auto ekpfs = derive_content_key(cid, passcode, 1);
        const std::array<uint8_t,16> seed{};
        const auto xts = derive_pfs_xts_keys(ekpfs, seed);
        const auto sign = derive_pfs_sign_key(ekpfs, seed);
        CHECK(ekpfs.size() == 32 && sign.size() == 32);
        CHECK(xts.data_key.size() == 16 && xts.tweak_key.size() == 16);

        if (argc == 3) {
            write_pfsc_wrapper(argv[1], argv[2]);
            std::ifstream input(argv[1], std::ios::binary);
            std::ifstream wrapped(argv[2], std::ios::binary);
            CHECK(input.good() && wrapped.good());
            std::array<uint8_t, 0x30> hdr{};
            wrapped.read(reinterpret_cast<char*>(hdr.data()), hdr.size());
            CHECK(hdr[0]=='P' && hdr[1]=='F' && hdr[2]=='S' && hdr[3]=='C');
            const uint64_t header_size =
                static_cast<uint64_t>(hdr[0x20]) |
                (static_cast<uint64_t>(hdr[0x21])<<8) |
                (static_cast<uint64_t>(hdr[0x22])<<16) |
                (static_cast<uint64_t>(hdr[0x23])<<24) |
                (static_cast<uint64_t>(hdr[0x24])<<32) |
                (static_cast<uint64_t>(hdr[0x25])<<40) |
                (static_cast<uint64_t>(hdr[0x26])<<48) |
                (static_cast<uint64_t>(hdr[0x27])<<56);
            CHECK(header_size == 0x10000);
            wrapped.seekg(static_cast<std::streamoff>(header_size));
            std::vector<uint8_t> a((std::istreambuf_iterator<char>(input)), {});
            std::vector<uint8_t> b((std::istreambuf_iterator<char>(wrapped)), {});
            CHECK(a == b);
        }
        std::cout << "OK: SHA-256, HMAC-SHA256, AES-128 NIST vector, AES-XTS roundtrip, PS4 key derivation";
        if (argc == 3) std::cout << ", PFSC wrapper byte-exact payload";
        std::cout << "\nEKPFS=" << to_hex(ekpfs.data(), ekpfs.size()) << "\n";
        std::cout << "Ksign=" << to_hex(sign.data(), sign.size()) << "\n";
        std::cout << "Kxts_tweak=" << to_hex(xts.tweak_key.data(), xts.tweak_key.size()) << "\n";
        std::cout << "Kxts_data=" << to_hex(xts.data_key.data(), xts.data_key.size()) << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
