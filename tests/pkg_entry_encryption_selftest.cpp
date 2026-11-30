#include "pkg_entry_encryption.h"
#include "pkg_engine_crypto.h"

#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
std::vector<std::uint8_t> from_hex(const std::string& hex) {
    std::vector<std::uint8_t> out;
    for (std::size_t i = 0; i < hex.size(); i += 2)
        out.push_back(static_cast<std::uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
    return out;
}
}

int main() {
    using namespace ps4theme::pkg;
    try {
        EntryMetaForEncryption meta;
        meta.id = 0x00000400u;
        meta.name_table_offset = 0;
        meta.flags1 = 0x80000000u;
        meta.flags2 = 0x00003000u; // encrypted, key index 3
        meta.data_offset = 0x2DA0u;
        meta.data_size = 64;

        const auto serialized = serialize_entry_meta(meta);
        require(serialized.size() == 32, "metadata serialization length");
        require(serialized[0] == 0 && serialized[1] == 0 && serialized[2] == 4 && serialized[3] == 0,
                "metadata ID big-endian");
        require(serialized[8] == 0x80 && serialized[12] == 0 && serialized[13] == 0 && serialized[14] == 0x30,
                "metadata flags big-endian");
        for (std::size_t i = 24; i < 32; ++i) require(serialized[i] == 0, "metadata zero padding");
        std::cout << "PASS: 32-byte MetaEntry serialization\n";

        // NIST SP 800-38A AES-128-CBC first block vector, using the same AES primitive.
        const auto key_bytes = from_hex("2b7e151628aed2a6abf7158809cf4f3c");
        const auto iv_bytes = from_hex("000102030405060708090a0b0c0d0e0f");
        const auto plain_bytes = from_hex("6bc1bee22e409f96e93d7e117393172a");
        const auto expected_bytes = from_hex("7649abac8119b246cee98e9b12e9197d");
        themepkg::crypto::Key128 key{};
        std::array<std::uint8_t, 16> block{};
        std::copy(key_bytes.begin(), key_bytes.end(), key.begin());
        std::copy(plain_bytes.begin(), plain_bytes.end(), block.begin());
        for (std::size_t i = 0; i < 16; ++i) block[i] ^= iv_bytes[i];
        themepkg::crypto::aes128_encrypt_block(key, block);
        require(std::equal(block.begin(), block.end(), expected_bytes.begin()), "NIST AES-CBC known vector");
        std::cout << "PASS: NIST AES-128-CBC known vector\n";

        const std::string content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        const std::string passcode(32, '0');
        std::vector<std::uint8_t> plain(64);
        for (std::size_t i = 0; i < plain.size(); ++i) plain[i] = static_cast<std::uint8_t>((i * 37u + 11u) & 0xffu);
        const auto cipher = encrypt_pkg_entry(plain, meta, content_id, passcode);
        require(cipher.size() == plain.size(), "ciphertext length preserved");
        require(cipher != plain, "ciphertext differs from plaintext");
        const auto recovered = decrypt_pkg_entry(cipher, meta, content_id, passcode);
        require(recovered == plain, "entry encryption/decryption round trip");
        std::cout << "PASS: PKG entry AES-CBC round trip (key index 3)\n";

        auto changed_meta = meta;
        changed_meta.data_offset += 16;
        const auto changed_recovery = decrypt_pkg_entry(cipher, changed_meta, content_id, passcode);
        require(changed_recovery != plain, "metadata-bound key changes with data offset");
        std::cout << "PASS: metadata-bound key derivation\n";

        bool rejected = false;
        try { (void)encrypt_pkg_entry(plain, EntryMetaForEncryption{}, content_id, passcode); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "unencrypted metadata rejected");
        rejected = false;
        try { (void)encrypt_pkg_entry(std::vector<std::uint8_t>(17, 0), meta, content_id, passcode); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "non-block-aligned input rejected");
        rejected = false;
        try { (void)encrypt_pkg_entry(plain, meta, "BAD", passcode); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "invalid content ID rejected");
        std::cout << "PASS: invalid flags, lengths and identifiers rejected\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "RESULT=FAIL: " << e.what() << "\n";
        return 1;
    }
}
