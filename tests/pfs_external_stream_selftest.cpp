#include "pfs_external_file.h"
#include "pfs_external_image.h"
#include "pfs_external_layout.h"
#include "pfs_external_stream.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::pfs;

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Could not read streamed output");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
void run_case(const std::string& path, uint64_t pfsc_size) {
    PfsExternalLayout layout = calculate_outer_pfs_layout(pfsc_size);
    std::vector<uint8_t> payload(static_cast<size_t>(pfsc_size));
    for (size_t i = 0; i < payload.size(); ++i)
        payload[i] = static_cast<uint8_t>((i * 29u + 17u) & 0xFFu);
    const auto expected = build_outer_pfs_image(layout, payload);
    const uint64_t written = write_outer_pfs_image_file_streaming(path, layout, payload);
    const auto actual = read_file(path);
    require(written == layout.total_size, "reported streamed size mismatch");
    require(actual.size() == layout.total_size, "streamed file size mismatch");
    require(actual == expected, "streamed bytes differ from in-memory reference");
    std::remove(path.c_str());
}
}
int main() {
    const std::string small_path = "pfs_external_stream_small.tmp";
    const std::string indirect_path = "pfs_external_stream_indirect.tmp";
    const std::string metal_path = "pfs_external_stream_metal.tmp";
    std::remove(small_path.c_str());
    std::remove(indirect_path.c_str());
    std::remove(metal_path.c_str());
    try {
        run_case(small_path, 2ull * kPfsBlockSize);
        run_case(indirect_path, 14ull * kPfsBlockSize);
        run_case(metal_path, 106ull * kPfsBlockSize);

        PfsExternalLayout invalid = calculate_outer_pfs_layout(2ull * kPfsBlockSize);
        std::vector<uint8_t> payload(2ull * kPfsBlockSize, 0x5A);
        invalid.total_size += kPfsBlockSize;
        bool rejected = false;
        try {
            (void)write_outer_pfs_image_file_streaming(small_path, invalid, payload);
        } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "invalid layout was not rejected");

        std::cout << "OK: block-streamed PFS output, bounded 64 KiB working block, byte-for-byte match with in-memory assembler, direct and single-indirect payloads, exact sizes and invalid-layout rejection\n";
        std::cout << "BLOCK_SIZE=" << kPfsBlockSize
                  << " SMALL_PFSC_BYTES=" << 2ull * kPfsBlockSize
                  << " INDIRECT_PFSC_BYTES=" << 14ull * kPfsBlockSize
                  << " INDIRECT_ENTRIES=" << (14u - kPfsDirectBlockCount)
                  << " METAL_PFSC_BLOCKS=106"
                  << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::remove(small_path.c_str());
        std::remove(indirect_path.c_str());
        std::remove(metal_path.c_str());
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
