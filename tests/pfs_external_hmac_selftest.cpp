#include "pfs_external_hmac.h"
#include "pfs_external_image.h"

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
    const std::string path = "pfs_external_hmac_selftest_image.bin";
    const std::string content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
    const std::string passcode(32, '0');
    const Key256 ekpfs = derive_content_key(content_id, passcode, 1);
    try {
        const std::vector<uint8_t> pfsc(2u * kPfsBlockSize, 0x5Au);
        const PfsExternalLayout layout = calculate_outer_pfs_layout(pfsc.size());
        const std::vector<uint8_t> image = build_outer_pfs_image(layout, pfsc);
        write_file(path, image);

        const PfsExternalCryptoPlan plan = make_pfs_external_crypto_plan(layout);
        sign_outer_pfs_image_file(path, layout, ekpfs);
        const std::vector<uint8_t> signed_image = read_file(path);
        CHECK(signed_image.size() == image.size());

        size_t signatures_checked = 0;
        auto check_jobs = [&](const std::vector<PfsSignatureJob>& jobs) {
            for (const auto& job : jobs) {
                std::vector<uint8_t> source(job.hash_size);
                std::copy(signed_image.begin() + static_cast<std::ptrdiff_t>(job.source_offset),
                          signed_image.begin() + static_cast<std::ptrdiff_t>(job.source_offset + job.hash_size),
                          source.begin());
                // Header's HMAC slot is inside its hash range and is zeroed
                // for the digest calculation, as in the reference builder.
                if (job.kind == PfsSignatureKind::Header) {
                    std::fill(source.begin() + 0x380, source.begin() + 0x3A4, 0);
                }
                const Hash256 expected = hmac_sha256(
                    derive_pfs_sign_key(ekpfs, layout.header.seed).data(), 32,
                    source.data(), source.size());
                CHECK(std::equal(expected.begin(), expected.end(),
                    signed_image.begin() + static_cast<std::ptrdiff_t>(job.signature_offset)));
                const size_t block_number_offset =
                    static_cast<size_t>(job.signature_offset + 32u);
                const uint32_t stored_block =
                    static_cast<uint32_t>(signed_image[block_number_offset]) |
                    (static_cast<uint32_t>(signed_image[block_number_offset + 1]) << 8) |
                    (static_cast<uint32_t>(signed_image[block_number_offset + 2]) << 16) |
                    (static_cast<uint32_t>(signed_image[block_number_offset + 3]) << 24);
                CHECK(stored_block == job.block_index);
                ++signatures_checked;
            }
        };
        check_jobs(plan.data_signatures);
        check_jobs(plan.final_signatures);
        CHECK(signatures_checked == plan.data_signatures.size() + plan.final_signatures.size());
        CHECK(signed_image != image);
        sign_outer_pfs_image_file(path, layout, ekpfs);
        CHECK(read_file(path) == signed_image);

        // A bad-size image must be rejected without modifying its existing bytes.
        const std::vector<uint8_t> sentinel = {1,2,3,4,5};
        write_file(path, sentinel);
        bool rejected = false;
        try { sign_outer_pfs_image_file(path, layout, ekpfs); }
        catch (const std::exception&) { rejected = true; }
        CHECK(rejected);
        CHECK(read_file(path) == sentinel);

        std::remove(path.c_str());
        std::cout << "OK: transactional and idempotent PFS HMAC-SHA256 signing, 36-byte signed block references, little-endian block numbers, dependency-ordered metadata signatures, full header self-slot zeroing, exact signature verification and invalid-size destination preservation\n";
        std::cout << "DATA_SIGNATURES=" << plan.data_signatures.size()
                  << " FINAL_SIGNATURES=" << plan.final_signatures.size()
                  << " TOTAL_SIGNATURES=" << signatures_checked
                  << " BLOCK_SIZE=" << kPfsBlockSize << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::remove(path.c_str());
        std::cerr << e.what() << "\n";
        return 1;
    }
}
