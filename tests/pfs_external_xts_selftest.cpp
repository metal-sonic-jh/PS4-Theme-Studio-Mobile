#include "pfs_external_xts.h"
#include "pfs_external_crypto_plan.h"
#include "pfs_external_hmac.h"
#include "pfs_external_image.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::pfs;
using namespace themepkg::crypto;

#define CHECK(x) do { if (!(x)) throw std::runtime_error("FAILED: " #x); } while (0)

static std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    CHECK(static_cast<bool>(in));
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),
                                std::istreambuf_iterator<char>());
}

static void write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    CHECK(static_cast<bool>(out));
    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    CHECK(static_cast<bool>(out));
}

int main() {
    const std::string path = "pfs_external_xts_selftest_image.bin";
    const std::string content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
    const std::string passcode(32, '0');
    const Key256 ekpfs = derive_content_key(content_id, passcode, 1);
    try {
        std::vector<uint8_t> pfsc(2u * kPfsBlockSize);
        for (size_t i = 0; i < pfsc.size(); ++i)
            pfsc[i] = static_cast<uint8_t>((i * 13u + 0x39u) & 0xFFu);
        const PfsExternalLayout layout = calculate_outer_pfs_layout(pfsc.size());
        const PfsExternalCryptoPlan plan = make_pfs_external_crypto_plan(layout);
        CHECK(layout.total_blocks == 8);
        CHECK(plan.xts_sectors.size() == 96);

        const std::vector<uint8_t> image = build_outer_pfs_image(layout, pfsc);
        write_file(path, image);
        sign_outer_pfs_image_file(path, layout, ekpfs);
        const std::vector<uint8_t> signed_plaintext = read_file(path);
        CHECK(signed_plaintext.size() == layout.total_size);

        encrypt_outer_pfs_image_file(path, layout, ekpfs);
        const std::vector<uint8_t> ciphertext = read_file(path);
        CHECK(ciphertext.size() == signed_plaintext.size());
        CHECK(ciphertext != signed_plaintext);

        // The header (sectors 0..15) and reserved empty PFS block 4
        // (sectors 64..79) must remain byte-for-byte plaintext.
        CHECK(std::equal(ciphertext.begin(), ciphertext.begin() + kPfsBlockSize,
                         signed_plaintext.begin()));
        const size_t empty_begin = 4u * kPfsBlockSize;
        const size_t empty_end = empty_begin + kPfsBlockSize;
        CHECK(std::equal(ciphertext.begin() + static_cast<std::ptrdiff_t>(empty_begin),
                         ciphertext.begin() + static_cast<std::ptrdiff_t>(empty_end),
                         signed_plaintext.begin() + static_cast<std::ptrdiff_t>(empty_begin)));

        std::vector<uint8_t> encrypted_coverage(ciphertext.size(), 0);
        size_t sectors_checked = 0;
        const XtsKeys keys = derive_pfs_xts_keys(ekpfs, layout.header.seed);
        for (const auto& job : plan.xts_sectors) {
            CHECK(job.byte_offset == job.sector_index * 0x1000u);
            std::vector<uint8_t> sector(0x1000u);
            const size_t offset = static_cast<size_t>(job.byte_offset);
            std::copy(ciphertext.begin() + static_cast<std::ptrdiff_t>(offset),
                      ciphertext.begin() + static_cast<std::ptrdiff_t>(offset + sector.size()),
                      sector.begin());
            CHECK(!std::equal(sector.begin(), sector.end(),
                              signed_plaintext.begin() + static_cast<std::ptrdiff_t>(offset)));
            aes128_xts_crypt_sector(sector, job.sector_index, keys, false);
            CHECK(std::equal(sector.begin(), sector.end(),
                             signed_plaintext.begin() + static_cast<std::ptrdiff_t>(offset)));
            std::fill(encrypted_coverage.begin() + static_cast<std::ptrdiff_t>(offset),
                      encrypted_coverage.begin() + static_cast<std::ptrdiff_t>(offset + sector.size()),
                      1);
            ++sectors_checked;
        }
        CHECK(sectors_checked == 96);

        // No bytes outside the selected XTS sectors may have changed.
        for (size_t i = 0; i < ciphertext.size(); ++i) {
            if (encrypted_coverage[i] == 0)
                CHECK(ciphertext[i] == signed_plaintext[i]);
        }

        // Invalid file length is rejected without modifying the destination.
        const std::vector<uint8_t> sentinel = {9,8,7,6,5,4};
        write_file(path, sentinel);
        bool rejected = false;
        try { encrypt_outer_pfs_image_file(path, layout, ekpfs); }
        catch (const std::exception&) { rejected = true; }
        CHECK(rejected);
        CHECK(read_file(path) == sentinel);

        std::remove(path.c_str());
        std::cout << "OK: transactional file-backed AES-XTS-128 encryption, 4 KiB sectors, little-endian sector tweaks, start at sector 16, reserved block exclusion, exact decrypt roundtrip and invalid-size destination preservation\n";
        std::cout << "XTS_SECTORS=" << sectors_checked
                  << " SECTOR_SIZE=4096 HEADER_PLAINTEXT_BYTES=" << kPfsBlockSize
                  << " EMPTY_BLOCK=4 WORKING_SECTOR_BYTES=4096\n";
        return 0;
    } catch (const std::exception& e) {
        std::remove(path.c_str());
        std::cerr << e.what() << "\n";
        return 1;
    }
}
