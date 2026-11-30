#include "pfs_external_crypto_plan.h"
#include "pkg_engine_crypto.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::pfs;
using namespace themepkg::crypto;

#define CHECK(x) do { if (!(x)) throw std::runtime_error("FAILED: " #x); } while (0)

static std::string to_hex(const uint8_t* data, size_t size) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    out.reserve(size * 2);
    for (size_t i = 0; i < size; ++i) {
        out.push_back(digits[data[i] >> 4]);
        out.push_back(digits[data[i] & 0x0Fu]);
    }
    return out;
}

static const PfsSignatureJob& job_of_kind(
    const std::vector<PfsSignatureJob>& jobs, PfsSignatureKind kind) {
    const auto it = std::find_if(jobs.begin(), jobs.end(),
        [kind](const PfsSignatureJob& job) { return job.kind == kind; });
    if (it == jobs.end()) throw std::runtime_error("Expected signature job was not planned");
    return *it;
}

static void validate_crypto_profile_known_answers() {
    const std::string content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
    const std::string passcode(32, '0');
    const Hash256 ekpfs = derive_content_key(content_id, passcode, 1);
    CHECK(to_hex(ekpfs.data(), ekpfs.size()) ==
          "c1c7f957277154a34f19daba5c4b050e9d6b26d64d0150654c64c58ea37cdbc7");

    const std::array<uint8_t, 16> seed{};
    const Hash256 sign_key = derive_pfs_sign_key(ekpfs, seed);
    CHECK(to_hex(sign_key.data(), sign_key.size()) ==
          "5fa47d87a3d2b4b8157722d935ac7991b52c5d45dff5227a52800f01cecb9195");

    const XtsKeys xts_keys = derive_pfs_xts_keys(ekpfs, seed);
    CHECK(to_hex(xts_keys.tweak_key.data(), xts_keys.tweak_key.size()) ==
          "109b0c38bcfeb3de1bfaf2ef350cccf5");
    CHECK(to_hex(xts_keys.data_key.data(), xts_keys.data_key.size()) ==
          "8a94efb9b6989f918ac3742d9a479882");

    // Independent AES-XTS-128 reference generated with Python cryptography 46.0.0.
    std::vector<uint8_t> sector(0x1000);
    for (size_t i = 0; i < sector.size(); ++i)
        sector[i] = static_cast<uint8_t>((i * 7u + 3u) & 0xFFu);
    aes128_xts_crypt_sector(sector, 0x50, xts_keys, true);
    const Hash256 ciphertext_digest = sha256(sector.data(), sector.size());
    CHECK(to_hex(ciphertext_digest.data(), ciphertext_digest.size()) ==
          "8d6785d5b3990e9ecaa8b89febb3ab760effd2a52531d4018c312a2018589151");
    CHECK(to_hex(sector.data(), 32) ==
          "e5681d7b8d78cdd9c6f58398ea9d1900258fca9551d6eee365eb6e30ec1aebb1");
    aes128_xts_crypt_sector(sector, 0x50, xts_keys, false);
    for (size_t i = 0; i < sector.size(); ++i)
        CHECK(sector[i] == static_cast<uint8_t>((i * 7u + 3u) & 0xFFu));
}

static void validate_small_layout() {
    const PfsExternalLayout layout = calculate_outer_pfs_layout(2ull * kPfsBlockSize);
    const PfsExternalCryptoPlan plan = make_pfs_external_crypto_plan(layout);
    CHECK(layout.total_blocks == 8);
    CHECK(plan.data_signatures.size() == 3);
    CHECK(plan.final_signatures.size() == 4);
    CHECK(plan.xts_sectors.size() == 96);
    CHECK(plan.xts_sectors.front().sector_index == 16);
    CHECK(plan.xts_sectors.back().sector_index == 127);
    CHECK(plan.data_signatures[0].block_index == 7);
    CHECK(plan.data_signatures[1].block_index == 6);
    CHECK(plan.data_signatures[2].block_index == 5);
    CHECK(plan.final_signatures[0].kind == PfsSignatureKind::FlatPathTable);
    CHECK(plan.final_signatures[1].kind == PfsSignatureKind::SuperRootDirectory);
    CHECK(plan.final_signatures[2].kind == PfsSignatureKind::InodeTable);
    CHECK(plan.final_signatures[3].kind == PfsSignatureKind::Header);
}

static void validate_indirect_layout() {
    const PfsExternalLayout layout = calculate_outer_pfs_layout(14ull * kPfsBlockSize);
    const PfsExternalCryptoPlan plan = make_pfs_external_crypto_plan(layout);
    CHECK(layout.payload_data_blocks == 14);
    CHECK(layout.total_blocks == 21);
    CHECK(plan.data_signatures.size() == 15);
    CHECK(plan.final_signatures.size() == 5);
    CHECK(plan.xts_sectors.size() == 304);
    CHECK(plan.final_signatures[0].kind == PfsSignatureKind::IndirectMetadata);
    CHECK(plan.final_signatures[0].block_index == layout.payload_indirect_block);
    CHECK(plan.final_signatures[0].signature_offset ==
          static_cast<uint64_t>(kPfsBlockSize) + 3ull * kDinodeS32Size + 0x64u + 12ull * 36u);
    CHECK(plan.final_signatures.back().kind == PfsSignatureKind::Header);
    CHECK(plan.data_signatures.front().signature_offset ==
          static_cast<uint64_t>(layout.payload_indirect_block) * kPfsBlockSize + 36ull);
}

static void validate_metal_sonic_layout() {
    constexpr uint64_t inner_pfs_bytes = 6'881'280;
    constexpr uint64_t pfsc_bytes = kPfscHeaderSize + inner_pfs_bytes;
    const PfsExternalLayout layout = calculate_outer_pfs_layout(pfsc_bytes);
    const PfsExternalCryptoPlan plan = make_pfs_external_crypto_plan(layout);

    CHECK(layout.payload_data_blocks == 106);
    CHECK(layout.total_blocks == 113);
    CHECK(layout.total_size == 7'405'568);
    CHECK(plan.data_signatures.size() == 107);
    CHECK(plan.final_signatures.size() == 5);
    CHECK(plan.xts_sectors.size() == 1776);
    CHECK(plan.xts_sectors.front().sector_index == 16);
    CHECK(plan.xts_sectors[47].sector_index == 63);
    CHECK(plan.xts_sectors[48].sector_index == 80);
    CHECK(plan.xts_sectors.back().sector_index == 1807);

    for (const auto& sector : plan.xts_sectors) {
        CHECK(sector.sector_index / 16u != 4u);
        CHECK(sector.byte_offset == sector.sector_index * 0x1000u);
    }

    CHECK(plan.final_signatures[0].kind == PfsSignatureKind::IndirectMetadata);
    CHECK(plan.final_signatures[1].kind == PfsSignatureKind::FlatPathTable);
    CHECK(plan.final_signatures[2].kind == PfsSignatureKind::SuperRootDirectory);
    CHECK(plan.final_signatures[3].kind == PfsSignatureKind::InodeTable);
    CHECK(plan.final_signatures[4].kind == PfsSignatureKind::Header);
    CHECK(plan.final_signatures[4].block_index == 0);
    CHECK(plan.final_signatures[4].signature_offset == 0x380);
    CHECK(plan.final_signatures[4].hash_size == 0x5A0);

    const auto& indirect_job = job_of_kind(plan.final_signatures,
                                           PfsSignatureKind::IndirectMetadata);
    CHECK(indirect_job.hash_size == kPfsBlockSize);
    CHECK(indirect_job.signature_offset + 36 <= layout.total_size);
    CHECK(plan.sign_before_encrypt);
}

int main() {
    try {
        validate_crypto_profile_known_answers();
        validate_small_layout();
        validate_indirect_layout();
        validate_metal_sonic_layout();
        std::cout << "OK: PFS crypto execution plan, LibOrbisPkg signature dependency order, HMAC slot offsets, XTS sector 16 start, empty-block exclusion, EKPFS/subkey known answers and independent AES-XTS-128 reference vector\n";
        std::cout << "SMALL_SIGS=7 SMALL_XTS_SECTORS=96 INDIRECT_SIGS=20 INDIRECT_XTS_SECTORS=304 METAL_DATA_SIGS=107 METAL_FINAL_SIGS=5 METAL_XTS_SECTORS=1776 METAL_OUTER_BLOCKS=113\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
