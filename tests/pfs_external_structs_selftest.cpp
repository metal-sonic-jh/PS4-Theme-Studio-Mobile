#include "pfs_external_structs.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::pfs;

namespace {

uint32_t read_u32(const std::vector<uint8_t>& data, size_t offset) {
    return static_cast<uint32_t>(data.at(offset)) |
           (static_cast<uint32_t>(data.at(offset + 1)) << 8) |
           (static_cast<uint32_t>(data.at(offset + 2)) << 16) |
           (static_cast<uint32_t>(data.at(offset + 3)) << 24);
}

uint64_t read_u64(const std::vector<uint8_t>& data, size_t offset) {
    uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) value |= static_cast<uint64_t>(data.at(offset + i)) << (8u * i);
    return value;
}

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

} // namespace

int main() {
    try {
        const auto inode32 = serialize_dinode_s32(DinodeS32{});
        expect(inode32.size() == 0x2C8, "DinodeS32 must be exactly 0x2C8 bytes");

        DinodeS64 inode64_value;
        inode64_value.blocks = 7;
        inode64_value.direct[0].block = 0x12345678;
        const auto inode64 = serialize_dinode_s64(inode64_value);
        expect(inode64.size() == 0x310, "DinodeS64 must be exactly 0x310 bytes");
        expect(read_u32(inode64, 0x60) == 7, "DinodeS64 blocks field offset is incorrect");
        expect(read_u32(inode64, 0x64) == 0, "DinodeS64 explicit padding must be zero");
        expect(read_u64(inode64, 0x68 + 32) == 0x12345678, "DinodeS64 first direct block offset is incorrect");

        PfsHeader header;
        header.mode = PfsModeSigned | PfsModeEncrypted | PfsModeUnknownFlagAlwaysSet;
        header.nblock = 123;
        header.dinode_count = 4;
        header.data_block_count = 100;
        header.dinode_block_count = 1;
        header.inode_block_signature.blocks = 1;
        header.inode_block_signature.size = kPfsBlockSize;
        header.inode_block_signature.size_compressed = kPfsBlockSize;
        header.inode_block_signature.direct[0].block = 2;
        header.seed[0] = 0xA5;
        const auto block = serialize_pfs_header_block(header);
        expect(block.size() == kPfsBlockSize, "PFS header must occupy one 64 KiB block");
        expect(read_u64(block, 0x00) == 1, "PFS header version mismatch");
        expect(read_u64(block, 0x08) == 20130315, "PFS header magic mismatch");
        expect(read_u32(block, 0x20) == kPfsBlockSize, "PFS block size field mismatch");
        expect(read_u64(block, 0x28) == 123, "PFS nblock offset mismatch");
        expect(read_u64(block, 0x30) == 4, "PFS dinode count offset mismatch");
        expect(read_u32(block, kPfsHeaderUnknownIndexOffset) == 1, "PFS unknown index offset mismatch");
        expect(block.at(kPfsHeaderSeedOffset) == 0xA5, "PFS seed offset mismatch");
        expect(read_u64(block, kPfsHeaderInodeSigOffset + 0x68 + 32) == 2,
               "PFS header inode signature direct block offset mismatch");

        const auto dirent = serialize_dirent(PfsDirent{9, DirentType::Directory, "uroot"});
        expect(dirent.size() == 24, "'uroot' dirent must occupy 24 bytes");
        expect(read_u32(dirent, 0) == 9, "dirent inode number mismatch");
        expect(read_u32(dirent, 4) == static_cast<uint32_t>(DirentType::Directory), "dirent type mismatch");
        expect(read_u32(dirent, 8) == 5, "dirent name length mismatch");
        expect(read_u32(dirent, 12) == 24, "dirent record size mismatch");
        expect(std::string(dirent.begin() + 16, dirent.begin() + 21) == "uroot", "dirent name mismatch");

        bool rejected_non_ascii = false;
        try { (void)serialize_dirent(PfsDirent{1, DirentType::File, "caf\xC3\xA9"}); }
        catch (const std::invalid_argument&) { rejected_non_ascii = true; }
        expect(rejected_non_ascii, "non-ASCII dirent names must be rejected instead of corrupted");

        std::cout << "OK: DinodeS32 size, DinodeS64 layout, PFS superblock offsets, seed/index offsets, dirent layout, ASCII validation\n";
        std::cout << "PFS_HEADER_BLOCK_SIZE=" << block.size() << "\n";
        std::cout << "DINODE_S32_SIZE=" << inode32.size() << " DINODE_S64_SIZE=" << inode64.size() << " UROOT_DIRENT_SIZE=" << dirent.size() << "\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "FAIL: " << ex.what() << "\n";
        return 1;
    }
}
