#include "pfs_external_image.h"
#include "pfs_external_validate.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace themepkg::pfs;

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

void write_u32(std::vector<uint8_t>& bytes, size_t offset, uint32_t value) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw std::runtime_error("write_u32 out of range");
    for (unsigned i = 0; i < 4; ++i)
        bytes[offset + i] = static_cast<uint8_t>((value >> (i * 8u)) & 0xFFu);
}

void write_u64(std::vector<uint8_t>& bytes, size_t offset, uint64_t value) {
    if (offset > bytes.size() || bytes.size() - offset < 8)
        throw std::runtime_error("write_u64 out of range");
    for (unsigned i = 0; i < 8; ++i)
        bytes[offset + i] = static_cast<uint8_t>((value >> (i * 8u)) & 0xFFu);
}

template <typename F>
void must_reject(F&& fn, const char* message) {
    bool rejected = false;
    try { fn(); }
    catch (const std::exception&) { rejected = true; }
    require(rejected, message);
}

std::vector<uint8_t> pattern(size_t size, uint8_t salt) {
    std::vector<uint8_t> bytes(size);
    for (size_t i = 0; i < size; ++i)
        bytes[i] = static_cast<uint8_t>((i * 29u + salt) & 0xFFu);
    return bytes;
}
}

int main() {
    try {
        // A two-block PFSC is enough to exercise the no-indirect layout.
        const auto direct_pfsc = pattern(2u * kPfsBlockSize, 0x31);
        const auto direct_layout = calculate_outer_pfs_layout(direct_pfsc.size());
        const auto direct_image = build_outer_pfs_image(direct_layout, direct_pfsc);
        const auto direct_report = validate_outer_pfs_image_bytes(direct_image, direct_pfsc);
        require(direct_report.total_blocks == 8, "direct-only total block count mismatch");
        require(direct_report.indirect_block == 0, "direct-only image must not have indirect metadata");
        require(direct_report.uroot_block == 5 && direct_report.payload_start_block == 6,
                "direct-only block placement mismatch");
        require(direct_report.inner_pfs_size == kPfsBlockSize,
                "direct-only compressed size mismatch");

        // The 13-block case forces one single-indirect reference.
        const auto indirect_pfsc = pattern(13u * kPfsBlockSize, 0x57);
        const auto indirect_layout = calculate_outer_pfs_layout(indirect_pfsc.size());
        const auto indirect_image = build_outer_pfs_image(indirect_layout, indirect_pfsc);
        const auto indirect_report = validate_outer_pfs_image_bytes(indirect_image, indirect_pfsc);
        require(indirect_report.total_blocks == 20, "13-block total block count mismatch");
        require(indirect_report.indirect_block == 5 && indirect_report.indirect_entries == 1,
                "13-block indirect metadata mismatch");
        require(indirect_report.uroot_block == 6 && indirect_report.payload_start_block == 7,
                "13-block payload placement mismatch");

        // Realistic Metal Sonic-sized PFSC payload: 105 inner-PFS blocks + PFSC header.
        const uint64_t inner_size = 6'881'280;
        const auto metal_pfsc = pattern(static_cast<size_t>(kPfscHeaderSize + inner_size), 0xA3);
        const auto metal_layout = calculate_outer_pfs_layout(metal_pfsc.size());
        const auto metal_image = build_outer_pfs_image(metal_layout, metal_pfsc);
        const auto metal_report = validate_outer_pfs_image_bytes(metal_image, metal_pfsc);
        require(metal_report.payload_blocks == 106, "Metal Sonic payload block count mismatch");
        require(metal_report.indirect_entries == 94, "Metal Sonic indirect entry count mismatch");
        require(metal_report.total_blocks == 113, "Metal Sonic outer block count mismatch");
        require(metal_report.pfsc_size == 6'946'816, "Metal Sonic PFSC byte size mismatch");
        require(metal_report.inner_pfs_size == 6'881'280, "Metal Sonic compressed size mismatch");
        require(metal_image.size() == 7'405'568, "Metal Sonic outer image byte size mismatch");

        // Prove the parser catches the exact regressions found in the comparison.
        auto wrong_nblock = metal_image;
        write_u64(wrong_nblock, 0x28, metal_report.total_blocks);
        must_reject([&] { (void)validate_outer_pfs_image_bytes(wrong_nblock, metal_pfsc); },
                    "validator accepted nblock confused with ndblock");

        auto wrong_fpt = metal_image;
        write_u32(wrong_fpt, 3u * kPfsBlockSize, 0xB71C7A4Au);
        must_reject([&] { (void)validate_outer_pfs_image_bytes(wrong_fpt, metal_pfsc); },
                    "validator accepted old FPT path hash");

        auto wrong_compressed_size = metal_image;
        write_u64(wrong_compressed_size, kPfsBlockSize + 3u * 0x2C8u + 16u,
                  metal_pfsc.size());
        must_reject([&] { (void)validate_outer_pfs_image_bytes(wrong_compressed_size, metal_pfsc); },
                    "validator accepted PFSC size in compressed-size field");

        auto wrong_indirect = metal_image;
        write_u32(wrong_indirect, 5u * kPfsBlockSize + 32u, 20u);
        must_reject([&] { (void)validate_outer_pfs_image_bytes(wrong_indirect, metal_pfsc); },
                    "validator accepted incorrect first indirect data block");

        std::cout << "OK: independent raw-byte PFS validation against LibOrbisPkg layout, header fields, inode metadata, FPT path hash, directory entries, reserved block, indirect pointers, PFSC sizes and byte-for-byte payload\n";
        std::cout << "DIRECT_ONLY_BLOCKS=" << direct_report.total_blocks
                  << " INDIRECT_13_BLOCKS=" << indirect_report.total_blocks
                  << " METAL_PFSC_BLOCKS=" << metal_report.payload_blocks
                  << " METAL_INDIRECT_ENTRIES=" << metal_report.indirect_entries
                  << " METAL_OUTER_BLOCKS=" << metal_report.total_blocks
                  << " METAL_OUTER_BYTES=" << metal_image.size() << "\n";
        std::cout << "OK: validator rejected nblock, FPT hash, compressed-size and indirect-pointer regressions\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
