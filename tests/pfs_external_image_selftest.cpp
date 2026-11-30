#include "pfs_external_image.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace themepkg::pfs;

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
uint32_t read_u32(const std::vector<uint8_t>& b, size_t p) {
    if (p + 4 > b.size()) throw std::runtime_error("read_u32 out of range");
    return static_cast<uint32_t>(b[p]) |
           (static_cast<uint32_t>(b[p+1]) << 8u) |
           (static_cast<uint32_t>(b[p+2]) << 16u) |
           (static_cast<uint32_t>(b[p+3]) << 24u);
}
bool all_zero(const std::vector<uint8_t>& b, size_t start, size_t count) {
    return start <= b.size() && count <= b.size() - start &&
        std::all_of(b.begin() + start, b.begin() + start + count,
                    [](uint8_t v) { return v == 0; });
}
}

int main() {
    try {
        // Small image checks all metadata regions and exact payload placement.
        std::vector<uint8_t> small_payload(2u * kPfsBlockSize);
        for (size_t i = 0; i < small_payload.size(); ++i)
            small_payload[i] = static_cast<uint8_t>((i * 37u + 11u) & 0xFFu);
        const auto small_layout = calculate_outer_pfs_layout(small_payload.size());
        const auto small = build_outer_pfs_image(small_layout, small_payload);
        require(small.size() == small_layout.total_size, "small image size mismatch");
        require(std::equal(small_layout.flat_path_table.begin(),
                           small_layout.flat_path_table.end(),
                           small.begin() + static_cast<size_t>(small_layout.flat_path_table_block) * kPfsBlockSize),
                "FPT bytes mismatch");
        require(std::equal(small_layout.super_root_dirents.begin(),
                           small_layout.super_root_dirents.end(),
                           small.begin() + static_cast<size_t>(small_layout.super_root_block) * kPfsBlockSize),
                "super-root dirents mismatch");
        require(std::equal(small_layout.uroot_dirents.begin(),
                           small_layout.uroot_dirents.end(),
                           small.begin() + static_cast<size_t>(small_layout.uroot_dir_block) * kPfsBlockSize),
                "uroot dirents mismatch");
        const size_t small_payload_offset =
            static_cast<size_t>(small_layout.payload_start_block) * kPfsBlockSize;
        require(std::equal(small_payload.begin(), small_payload.end(),
                           small.begin() + small_payload_offset),
                "PFSC bytes not preserved");
        require(small_payload_offset + small_payload.size() == small.size(),
                "block-aligned PFSC payload must end at the image boundary");
        require(all_zero(small, static_cast<size_t>(small_layout.empty_block) * kPfsBlockSize,
                         kPfsBlockSize), "empty block must remain zero");

        // 13 blocks forces the single-indirect block and verifies its references.
        std::vector<uint8_t> indirect_payload(13u * kPfsBlockSize, 0xA7);
        const auto indirect_layout = calculate_outer_pfs_layout(indirect_payload.size());
        const auto indirect = build_outer_pfs_image(indirect_layout, indirect_payload);
        const size_t indirect_offset =
            static_cast<size_t>(indirect_layout.payload_indirect_block) * kPfsBlockSize;
        require(all_zero(indirect, indirect_offset, 32),
                "first indirect signature must remain zero before signing");
        require(read_u32(indirect, indirect_offset + 32) == 19,
                "first indirect data block pointer mismatch");
        require(all_zero(indirect, indirect_offset + 36, 36),
                "unused indirect reference must remain zero");
        require(indirect.size() == 20u * kPfsBlockSize,
                "13-block image total size mismatch");

        // Metal Sonic-sized PFSC image (106 blocks).
        const size_t inner_size = 6'881'280;
        const size_t pfsc_size = kPfsBlockSize + inner_size;
        std::vector<uint8_t> metal_payload(pfsc_size);
        for (size_t i = 0; i < metal_payload.size(); ++i)
            metal_payload[i] = static_cast<uint8_t>((i * 13u + 5u) & 0xFFu);
        const auto metal_layout = calculate_outer_pfs_layout(metal_payload.size());
        const auto metal = build_outer_pfs_image(metal_layout, metal_payload);
        require(metal_layout.payload_data_blocks == 106, "Metal Sonic PFSC block count mismatch");
        require(metal_layout.total_blocks == 113, "Metal Sonic outer block count mismatch");
        const size_t metal_offset =
            static_cast<size_t>(metal_layout.payload_start_block) * kPfsBlockSize;
        require(std::equal(metal_payload.begin(), metal_payload.end(),
                           metal.begin() + metal_offset),
                "Metal Sonic PFSC payload differs from source");
        require(metal.size() == 113u * kPfsBlockSize,
                "Metal Sonic outer image size mismatch");
        require(read_u32(metal, static_cast<size_t>(metal_layout.payload_indirect_block) *
                         kPfsBlockSize + 32) == 19,
                "Metal Sonic first indirect pointer mismatch");

        bool rejected_mismatch = false;
        try {
            (void)build_outer_pfs_image(metal_layout, std::vector<uint8_t>(pfsc_size - 1, 0));
        } catch (const std::invalid_argument&) { rejected_mismatch = true; }
        require(rejected_mismatch, "payload/layout size mismatch was not rejected");

        std::cout << "OK: outer PFS image assembly, superblock, inode table, super-root, FPT, reserved blocks, uroot, PFSC payload scatter-copy, zero padding, single-indirect block, Metal Sonic-sized image and mismatch guards\n";
        std::cout << "SMALL_IMAGE_BYTES=" << small.size()
                  << " INDIRECT_13_IMAGE_BYTES=" << indirect.size()
                  << " METAL_SONIC_PFSC_BYTES=" << pfsc_size
                  << " METAL_SONIC_OUTER_BLOCKS=" << metal_layout.total_blocks
                  << " METAL_SONIC_OUTER_BYTES=" << metal.size() << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
