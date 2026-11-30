#include "pkg_entry_encryption.h"
#include "pkg_engine_crypto.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;

std::uint32_t read_be32(const Bytes& data, std::size_t offset) {
    if (offset > data.size() || data.size() - offset < 4)
        throw std::runtime_error("Truncated PKG while reading a 32-bit field.");
    return (static_cast<std::uint32_t>(data[offset]) << 24) |
           (static_cast<std::uint32_t>(data[offset + 1]) << 16) |
           (static_cast<std::uint32_t>(data[offset + 2]) << 8) |
           static_cast<std::uint32_t>(data[offset + 3]);
}

std::string hex(const std::uint8_t* data, std::size_t size) {
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < size; ++i)
        out << std::setw(2) << static_cast<unsigned>(data[i]);
    return out.str();
}

std::string sha256_hex(const Bytes& data) {
    const auto digest = themepkg::crypto::sha256(data.data(), data.size());
    return hex(digest.data(), digest.size());
}

Bytes read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open reference PKG: " + path);
    input.seekg(0, std::ios::end);
    const std::streamoff length = input.tellg();
    if (length < 0) throw std::runtime_error("Cannot determine reference PKG length.");
    input.seekg(0, std::ios::beg);
    Bytes bytes(static_cast<std::size_t>(length));
    if (!bytes.empty()) {
        input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!input) throw std::runtime_error("Failed to read complete reference PKG.");
    }
    return bytes;
}

struct ExpectedEntry {
    std::uint32_t id;
    std::uint32_t flags1;
    std::uint32_t flags2;
    std::uint32_t data_offset;
    std::uint32_t data_size;
    const char* ciphertext_sha256;
    const char* plaintext_sha256;
};

constexpr std::array<ExpectedEntry, 3> kExpected{{
    {0x00000020u, 0xE0000000u, 0x00003000u, 0x00002800u, 0x00000100u,
     "6d75822fbdda420aeca902f0acfffe3b18a7d65bab4bcf7d7b4b595000b7a1ea",
     "5205b51a1f1766006a4ae886b0c0c8c32734104efd16a5f1930f9b9f43b60207"},
    {0x00000400u, 0x80000000u, 0x00003000u, 0x00002DA0u, 0x00000400u,
     "1c14178ff653671380f061e93a18271ba869c12b47199d8238c09520d5512dbf",
     "1ab56124c399b577792223c61cfb7cbe2e134b7bb91d42f1e93d1a0ee7f737c7"},
    {0x00000401u, 0x80000000u, 0x00002000u, 0x000031A0u, 0x00000200u,
     "89259897fdd4a6e1f60765763944643fa22a92bca5226efd60f8cfd4e7f347c9",
     "ca63d29d51b62224fe39f58b45ed4413d8e92b5538eece3629a716c384d1f980"}
}};

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2) {
            std::cerr << "Usage: " << argv[0] << " <Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg>\n";
            return 2;
        }

        const Bytes pkg = read_file(argv[1]);
        require(pkg.size() == 8978432u, "Reference PKG length mismatch.");
        require(read_be32(pkg, 0x00) == 0x7F434E54u, "PKG magic mismatch.");

        const std::uint32_t entry_count = read_be32(pkg, 0x10);
        const std::uint32_t metadata_offset = read_be32(pkg, 0x18);
        const std::uint32_t body_offset = read_be32(pkg, 0x24);
        const std::uint32_t body_size = read_be32(pkg, 0x2C);
        require(entry_count == 12u, "Reference metadata entry count mismatch.");
        require(metadata_offset == 0x2A80u, "Reference metadata table offset mismatch.");
        require(body_offset == 0x2000u && body_size == 0x17E000u,
                "Reference body range mismatch.");
        require(metadata_offset <= pkg.size() &&
                static_cast<std::uint64_t>(entry_count) * 32u <= pkg.size() - metadata_offset,
                "Metadata table lies outside the reference PKG.");

        const std::string content_id(reinterpret_cast<const char*>(pkg.data() + 0x40), 36);
        require(content_id == "UP0001-MSJH00000_00-METALSONICTHEME0",
                "Unexpected reference Content ID.");
        const std::string passcode(32, '0');

        std::map<std::uint32_t, const ExpectedEntry*> expected_by_id;
        for (const auto& expected : kExpected)
            expected_by_id.emplace(expected.id, &expected);

        std::size_t encrypted_count = 0;
        std::size_t matched_count = 0;
        for (std::uint32_t i = 0; i < entry_count; ++i) {
            const std::size_t meta_offset = static_cast<std::size_t>(metadata_offset) +
                                            static_cast<std::size_t>(i) * 32u;
            const std::uint32_t id = read_be32(pkg, meta_offset);
            const std::uint32_t name_offset = read_be32(pkg, meta_offset + 4u);
            const std::uint32_t flags1 = read_be32(pkg, meta_offset + 8u);
            const std::uint32_t flags2 = read_be32(pkg, meta_offset + 12u);
            const std::uint32_t data_offset = read_be32(pkg, meta_offset + 16u);
            const std::uint32_t data_size = read_be32(pkg, meta_offset + 20u);

            if ((flags1 & 0x80000000u) == 0) continue;
            ++encrypted_count;

            const auto expected_it = expected_by_id.find(id);
            require(expected_it != expected_by_id.end(),
                    "Unexpected encrypted entry ID in reference PKG: " + std::to_string(id));
            const ExpectedEntry& expected = *expected_it->second;
            require(flags1 == expected.flags1 && flags2 == expected.flags2,
                    "Encrypted entry flags mismatch for ID " + std::to_string(id));
            require(data_offset == expected.data_offset && data_size == expected.data_size,
                    "Encrypted entry range mismatch for ID " + std::to_string(id));
            require(data_offset >= body_offset &&
                    static_cast<std::uint64_t>(data_offset) + data_size <=
                        static_cast<std::uint64_t>(body_offset) + body_size,
                    "Encrypted entry lies outside the PKG body.");

            ps4theme::pkg::EntryMetaForEncryption meta;
            meta.id = id;
            meta.name_table_offset = name_offset;
            meta.flags1 = flags1;
            meta.flags2 = flags2;
            meta.data_offset = data_offset;
            meta.data_size = data_size;
            const auto serialized_meta = ps4theme::pkg::serialize_entry_meta(meta);
            require(serialized_meta.size() == 32u, "Metadata serialization length mismatch.");
            require(std::equal(serialized_meta.begin(), serialized_meta.end(),
                               pkg.begin() + static_cast<std::ptrdiff_t>(meta_offset)),
                    "Serialized metadata differs from the original PKG metadata.");

            Bytes ciphertext(pkg.begin() + static_cast<std::ptrdiff_t>(data_offset),
                             pkg.begin() + static_cast<std::ptrdiff_t>(data_offset + data_size));
            require(sha256_hex(ciphertext) == expected.ciphertext_sha256,
                    "Reference ciphertext SHA-256 mismatch for ID " + std::to_string(id));

            const Bytes plaintext = ps4theme::pkg::decrypt_pkg_entry(
                ciphertext, meta, content_id, passcode);
            require(sha256_hex(plaintext) == expected.plaintext_sha256,
                    "Independent plaintext SHA-256 mismatch for ID " + std::to_string(id));

            const Bytes regenerated = ps4theme::pkg::encrypt_pkg_entry(
                plaintext, meta, content_id, passcode);
            require(regenerated == ciphertext,
                    "Regenerated ciphertext differs from the real PKG entry for ID " + std::to_string(id));

            std::cout << "PASS: real PKG entry 0x" << std::hex << id << std::dec
                      << " (key index " << ((flags2 & 0xF000u) >> 12)
                      << ", " << data_size << " bytes)\n";
            ++matched_count;
        }

        require(encrypted_count == kExpected.size(),
                "Unexpected number of encrypted entries in reference PKG.");
        require(matched_count == kExpected.size(),
                "Not all reference encrypted entries were verified.");

        std::cout << "PASS: original PKG ciphertext matches regenerated ciphertext byte-for-byte\n";
        std::cout << "PASS: independent plaintext digests match for all encrypted entries\n";
        std::cout << "REFERENCE_ENCRYPTED_ENTRIES=" << matched_count << "\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "RESULT=FAIL: " << error.what() << "\n";
        return 1;
    }
}
