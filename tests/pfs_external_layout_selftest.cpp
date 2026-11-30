#include "pfs_external_layout.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>

using namespace themepkg::pfs;

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

uint32_t read_u32(const std::vector<uint8_t>& bytes, size_t offset) {
    if (offset + 4 > bytes.size()) throw std::runtime_error("read_u32 out of range");
    return static_cast<uint32_t>(bytes[offset]) |
           (static_cast<uint32_t>(bytes[offset + 1]) << 8u) |
           (static_cast<uint32_t>(bytes[offset + 2]) << 16u) |
           (static_cast<uint32_t>(bytes[offset + 3]) << 24u);
}
}

int main() {
    try {
        const auto small = calculate_outer_pfs_layout(2ull * kPfsBlockSize);
        require(small.block_size == 0x10000, "block size mismatch");
        require(small.inode_count == 4 && small.inode_blocks == 1, "inode table layout mismatch");
        require(small.inode_block_start == 1, "inode block should begin at block 1");
        require(small.super_root_block == 2, "super-root block mismatch");
        require(small.flat_path_table_block == 3 && small.flat_path_table_size == 8,
                "FPT block or size mismatch");
        require(read_u32(small.flat_path_table, 0) == 0x7A61BFD3u,
                "FPT path hash mismatch");
        require(read_u32(small.flat_path_table, 4) == kOuterPfsPayloadInode,
                "FPT inode value mismatch");
        require(small.post_fpt_padding_block == 4 && small.empty_block == 4,
                "LibOrbisPkg single empty block after FPT mismatch");
        require(small.indirect_metadata_count == 0, "small payload must not use indirect block");
        require(small.uroot_dir_block == 5 && small.payload_start_block == 6,
                "small payload data layout mismatch");
        require(small.total_blocks == 8 && small.total_size == 8ull * 0x10000,
                "small PFS total size mismatch");
        require(small.super_root_dirents_size == 56, "super-root dirent size mismatch");
        require(small.uroot_dirents_size == 80, "uroot dirent size mismatch");
        require(small.inodes.size() == 4, "serialized inode plan count mismatch");
        require(small.inodes[0].serialized_inode.direct[0].block == 2,
                "super-root inode block pointer mismatch");
        require(small.inodes[1].serialized_inode.direct[0].block == 3,
                "FPT inode block pointer mismatch");
        require(small.inodes[2].serialized_inode.direct[0].block == 5,
                "uroot inode block pointer mismatch");
        require(small.inodes[3].serialized_inode.direct[0].block == 6,
                "payload inode block pointer mismatch");
        const auto small_inode_bytes = serialize_dinode_s32(small.inodes[3].serialized_inode);
        require(small_inode_bytes.size() == kDinodeS32Size,
                "serialized payload inode size mismatch");
        require(read_u32(small_inode_bytes, 0x84) == 6,
                "serialized payload direct block pointer mismatch");

        const auto indirect = calculate_outer_pfs_layout(13ull * 0x10000);
        require(indirect.payload_data_blocks == 13, "13-block payload count mismatch");
        require(indirect.indirect_metadata_count == 1 && indirect.payload_indirect_block == 5,
                "single-indirect allocation mismatch");
        require(indirect.uroot_dir_block == 6 && indirect.payload_start_block == 7,
                "single-indirect data start mismatch");
        require(indirect.payload_indirect_entries == 1, "single-indirect entry count mismatch");
        require(indirect.inodes[3].serialized_inode.indirect[0].block == 5,
                "payload inode indirect pointer mismatch");
        require(indirect.inodes[3].data_blocks.front() == 7 &&
                indirect.inodes[3].data_blocks.back() == 19,
                "payload data block range mismatch");
        require(indirect.total_blocks == 20, "13-block PFS total block count mismatch");

        const uint64_t metal_sonic_inner_pfs_size = 6'881'280;
        const uint64_t metal_sonic_pfsc_size = 0x10000 + metal_sonic_inner_pfs_size;
        const auto realistic = calculate_outer_pfs_layout(metal_sonic_pfsc_size);
        require(realistic.payload_data_blocks == 106, "Metal Sonic PFSC payload block count mismatch");
        require(realistic.indirect_metadata_count == 1, "Metal Sonic-sized payload should use one indirect block");
        require(realistic.total_size == static_cast<uint64_t>(realistic.total_blocks) * 0x10000,
                "total size must be a block multiple");
        const auto realistic_inode_bytes = serialize_dinode_s32(realistic.inodes[3].serialized_inode);
        require(read_u32(realistic_inode_bytes, 0x84) == 7,
                "serialized payload direct block 0 mismatch");
        require(read_u32(realistic_inode_bytes, 0x84 + 11 * 36) == 18,
                "serialized payload direct block 11 mismatch");
        require(read_u32(realistic_inode_bytes, 0x64 + 12 * 36 + 32) == 5,
                "serialized payload single-indirect pointer mismatch");
        const auto header_bytes = serialize_pfs_header_block(realistic.header);
        require(header_bytes.size() == kPfsBlockSize, "serialized PFS header size mismatch");
        require(read_u32(header_bytes, 0x020) == kPfsBlockSize,
                "serialized PFS header block size mismatch");
        require(read_u32(header_bytes, 0x028) == 1,
                "serialized PFS header nblock must remain 1");
        require(read_u32(header_bytes, 0x030) == realistic.inode_count,
                "serialized PFS header dinode count mismatch");
        require(read_u32(header_bytes, 0x038) == realistic.total_blocks,
                "serialized PFS header data block count mismatch");
        require(read_u32(header_bytes, 0x040) == realistic.inode_blocks,
                "serialized PFS header inode block count mismatch");
        require(read_u32(header_bytes, 0x0D8) == 1,
                "serialized PFS header inode-block signature pointer mismatch");

        bool rejected_empty = false;
        try { (void)calculate_outer_pfs_layout(0); }
        catch (const std::invalid_argument&) { rejected_empty = true; }
        require(rejected_empty, "empty PFSC payload was not rejected");

        bool rejected_double_indirect = false;
        try { (void)calculate_outer_pfs_layout(
            static_cast<uint64_t>(kPfsDirectBlockCount + kPfsIndirectEntriesPerBlock + 1) * 0x10000); }
        catch (const std::length_error&) { rejected_double_indirect = true; }
        require(rejected_double_indirect, "unsupported double-indirect payload was not rejected clearly");

        std::cout << "OK: outer PFS block layout, inode ordering, FPT hash/value, super-root and uroot dirents, serialized inode and header fields, reserved blocks, direct and single-indirect payload allocation, Metal Sonic-sized PFSC planning, overflow guards\n";
        std::cout << "SMALL_TOTAL_BLOCKS=" << small.total_blocks
                  << " INDIRECT_13_TOTAL_BLOCKS=" << indirect.total_blocks
                  << " METAL_SONIC_INNER_PFS_BYTES=" << metal_sonic_inner_pfs_size
                  << " METAL_SONIC_PFSC_BYTES=" << metal_sonic_pfsc_size
                  << " METAL_SONIC_PFSC_BLOCKS=" << realistic.payload_data_blocks
                  << " METAL_SONIC_OUTER_BLOCKS=" << realistic.total_blocks << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
