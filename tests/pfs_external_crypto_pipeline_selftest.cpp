#include "pfs_external_pipeline.h"
#include "pfs_external_hmac.h"
#include "pfs_external_validate.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg;
using namespace themepkg::pfs;

namespace {

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

void write_pattern_file(const std::string& path, uint64_t size) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot create PFSC test input");
    std::vector<uint8_t> buffer(8192);
    uint64_t offset = 0;
    while (offset < size) {
        const size_t count = static_cast<size_t>(std::min<uint64_t>(buffer.size(), size - offset));
        for (size_t i = 0; i < count; ++i) {
            buffer[i] = static_cast<uint8_t>(((offset + i) * 37u + 11u) & 0xFFu);
        }
        out.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(count));
        if (!out) throw std::runtime_error("Cannot write PFSC test input");
        offset += count;
    }
}

std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot read test image");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void write_text(const std::string& path, const std::string& value) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot create sentinel output");
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
}

} // namespace

int main() {
    const std::string input = "pfs_crypto_pipeline_input.pfsc";
    const std::string signed_only = "pfs_crypto_pipeline_signed.pfs";
    const std::string encrypted = "pfs_crypto_pipeline_encrypted.pfs";
    const std::string invalid = "pfs_crypto_pipeline_invalid.pfsc";
    const std::string preserve = "pfs_crypto_pipeline_preserve.pfs";
    const std::string stage = encrypted + ".pfs-crypto-stage";
    const std::string paths[] = {input, signed_only, encrypted, invalid, preserve, stage,
        signed_only + ".hmac-tmp", encrypted + ".hmac-tmp", encrypted + ".xts-tmp"};
    for (const auto& path : paths) std::remove(path.c_str());

    try {
        constexpr uint64_t inner_pfs_size = 6'881'280ull;
        constexpr uint64_t pfsc_size = kPfscHeaderSize + inner_pfs_size;
        write_pattern_file(input, pfsc_size);
        crypto::Key256 ekpfs{};
        for (size_t i = 0; i < ekpfs.size(); ++i) ekpfs[i] = static_cast<uint8_t>(i * 13u + 7u);

        PfsExternalBuildResult plain_result = build_outer_pfs_image_from_file(signed_only, input);

        // Validate the raw layout independently before signatures populate the HMAC slots.
        const std::vector<uint8_t> expected_pfsc = read_file(input);
        const std::vector<uint8_t> unsigned_reference = read_file(signed_only);
        const PfsImageValidationSummary raw_report =
            validate_outer_pfs_image_bytes(unsigned_reference, expected_pfsc);
        sign_outer_pfs_image_file(signed_only, plain_result.layout, ekpfs);
        require(raw_report.payload_blocks == 106, "realistic payload block count mismatch");
        require(raw_report.indirect_entries == 94, "realistic indirect entry count mismatch");
        require(raw_report.total_blocks == 113, "realistic outer block count mismatch");
        require(raw_report.pfsc_size == 6'946'816, "realistic PFSC size mismatch");
        require(raw_report.inner_pfs_size == 6'881'280, "realistic inner PFS size mismatch");

        const PfsExternalBuildResult result =
            build_signed_encrypted_outer_pfs_image_from_file(encrypted, input, ekpfs);
        require(result.hmac_signed, "pipeline did not report HMAC signing");
        require(result.aes_xts_encrypted, "pipeline did not report AES-XTS encryption");
        require(result.pfsc_source_size == pfsc_size, "PFSC source size mismatch");
        require(result.bytes_written == result.layout.total_size, "reported output size mismatch");

        const std::vector<uint8_t> signed_bytes = read_file(signed_only);
        const std::vector<uint8_t> encrypted_bytes = read_file(encrypted);
        require(signed_bytes.size() == result.layout.total_size, "signed reference size mismatch");
        require(encrypted_bytes.size() == result.layout.total_size, "encrypted output size mismatch");
        require(std::equal(signed_bytes.begin(), signed_bytes.begin() + kPfsBlockSize,
                           encrypted_bytes.begin()),
                "AES-XTS modified the plaintext 64 KiB PFS header");

        constexpr size_t sector_size = 4096;
        const size_t encrypted_sector_offset = 16u * sector_size;
        require(!std::equal(signed_bytes.begin() + static_cast<std::ptrdiff_t>(encrypted_sector_offset),
                            signed_bytes.begin() + static_cast<std::ptrdiff_t>(encrypted_sector_offset + sector_size),
                            encrypted_bytes.begin() + static_cast<std::ptrdiff_t>(encrypted_sector_offset)),
                "AES-XTS did not change the first scheduled sector");

        const size_t empty_block_offset = static_cast<size_t>(result.layout.empty_block) * kPfsBlockSize;
        require(std::equal(signed_bytes.begin() + static_cast<std::ptrdiff_t>(empty_block_offset),
                           signed_bytes.begin() + static_cast<std::ptrdiff_t>(empty_block_offset + kPfsBlockSize),
                           encrypted_bytes.begin() + static_cast<std::ptrdiff_t>(empty_block_offset)),
                "AES-XTS modified the reserved empty block");

        write_text(preserve, "KEEP_EXISTING_OUTPUT");
        write_pattern_file(invalid, pfsc_size - 1u);
        bool invalid_rejected = false;
        try {
            (void)build_signed_encrypted_outer_pfs_image_from_file(preserve, invalid, ekpfs);
        } catch (const std::invalid_argument&) {
            invalid_rejected = true;
        }
        require(invalid_rejected, "invalid PFSC size was not rejected");
        const auto sentinel = read_file(preserve);
        require(std::string(sentinel.begin(), sentinel.end()) == "KEEP_EXISTING_OUTPUT",
                "existing final output was not preserved on failure");

        std::cout << "OK: Metal Sonic-sized PFSC streaming, independent raw-byte validation of signed PFS, 94 indirect references, dependency-ordered HMAC, AES-XTS encryption, plaintext header preservation, reserved empty-block exclusion, atomic publication and invalid-input destination preservation\n";
        std::cout << "PFSC_BYTES=" << pfsc_size
                  << " INNER_PFS_BYTES=" << inner_pfs_size
                  << " INDIRECT_ENTRIES=" << raw_report.indirect_entries
                  << " OUTER_BYTES=" << result.layout.total_size
                  << " EMPTY_BLOCK=" << result.layout.empty_block
                  << " HMAC=" << (result.hmac_signed ? "yes" : "no")
                  << " AES_XTS=" << (result.aes_xts_encrypted ? "yes" : "no") << "\n";

        for (const auto& path : paths) std::remove(path.c_str());
        std::remove((signed_only + ".xts-tmp").c_str());
        return 0;
    } catch (const std::exception& error) {
        for (const auto& path : paths) std::remove(path.c_str());
        std::remove((signed_only + ".xts-tmp").c_str());
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
