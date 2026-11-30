#include "pfs_external_image.h"
#include "pfs_external_layout.h"
#include "pfs_external_source_stream.h"

#include <algorithm>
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
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Could not read test file");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void write_pattern_file(const std::string& path, uint64_t size) {
    std::ofstream output(path, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!output) throw std::runtime_error("Could not create PFSC test input");
    std::vector<uint8_t> chunk(8192);
    uint64_t offset = 0;
    while (offset < size) {
        const size_t count = static_cast<size_t>(std::min<uint64_t>(chunk.size(), size - offset));
        for (size_t i = 0; i < count; ++i) {
            chunk[i] = static_cast<uint8_t>(((offset + i) * 29u + 17u) & 0xFFu);
        }
        output.write(reinterpret_cast<const char*>(chunk.data()),
                     static_cast<std::streamsize>(count));
        if (!output.good()) throw std::runtime_error("Could not write PFSC test input");
        offset += count;
    }
    output.close();
    if (output.fail()) throw std::runtime_error("Could not close PFSC test input");
}

void write_text_file(const std::string& path, const std::string& content);

void run_case(const std::string& input_path, const std::string& output_path,
              uint64_t pfsc_size) {
    const PfsExternalLayout layout = calculate_outer_pfs_layout(pfsc_size);
    write_pattern_file(input_path, pfsc_size);
    write_text_file(output_path, "OLD_OUTPUT_MUST_BE_REPLACED");

    std::vector<uint8_t> reference_payload(static_cast<size_t>(pfsc_size));
    for (size_t i = 0; i < reference_payload.size(); ++i) {
        reference_payload[i] = static_cast<uint8_t>((i * 29u + 17u) & 0xFFu);
    }
    const std::vector<uint8_t> expected =
        build_outer_pfs_image(layout, reference_payload);

    const uint64_t written = write_outer_pfs_image_file_streaming_from_file(
        output_path, input_path, layout);
    const std::vector<uint8_t> actual = read_file(output_path);
    require(written == layout.total_size, "reported outer-PFS size mismatch");
    require(actual.size() == layout.total_size, "outer-PFS file size mismatch");
    require(actual == expected, "file-sourced stream differs from in-memory reference");

    std::remove(input_path.c_str());
    std::remove(output_path.c_str());
}

void write_text_file(const std::string& path, const std::string& content) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << content;
    output.close();
    if (!output) throw std::runtime_error("Could not write sentinel file");
}

void require_text_file(const std::string& path, const std::string& expected) {
    const auto bytes = read_file(path);
    require(std::string(bytes.begin(), bytes.end()) == expected,
            "existing destination was not preserved");
}
} // namespace

int main() {
    const std::string small_input = "pfs_source_stream_small.pfsc";
    const std::string small_output = "pfs_source_stream_small.pfs";
    const std::string indirect_input = "pfs_source_stream_indirect.pfsc";
    const std::string indirect_output = "pfs_source_stream_indirect.pfs";
    const std::string metal_input = "pfs_source_stream_metal.pfsc";
    const std::string metal_output = "pfs_source_stream_metal.pfs";
    const std::string invalid_input = "pfs_source_stream_invalid.pfsc";
    const std::string sentinel_output = "pfs_source_stream_preserve.pfs";

    const std::string paths[] = {small_input, small_output, indirect_input, indirect_output,
        metal_input, metal_output, invalid_input, sentinel_output};
    for (const auto& path : paths) std::remove(path.c_str());

    try {
        run_case(small_input, small_output, 2ull * kPfsBlockSize);
        run_case(indirect_input, indirect_output, 14ull * kPfsBlockSize);
        run_case(metal_input, metal_output, 106ull * kPfsBlockSize);

        const PfsExternalLayout valid_layout = calculate_outer_pfs_layout(2ull * kPfsBlockSize);
        write_pattern_file(invalid_input, 2ull * kPfsBlockSize - 1u);
        write_text_file(sentinel_output, "KEEP_EXISTING_OUTPUT");
        bool short_rejected = false;
        try {
            (void)write_outer_pfs_image_file_streaming_from_file(
                sentinel_output, invalid_input, valid_layout);
        } catch (const std::invalid_argument&) { short_rejected = true; }
        require(short_rejected, "short PFSC source was not rejected");
        require_text_file(sentinel_output, "KEEP_EXISTING_OUTPUT");

        bool same_path_rejected = false;
        try {
            (void)write_outer_pfs_image_file_streaming_from_file(
                invalid_input, invalid_input,
                valid_layout);
        } catch (const std::invalid_argument&) { same_path_rejected = true; }
        require(same_path_rejected, "same input/output path was not rejected");
        require(read_file(invalid_input).size() == 2ull * kPfsBlockSize - 1u,
                "same-path rejection damaged PFSC source");

        bool missing_rejected = false;
        try {
            (void)write_outer_pfs_image_file_streaming_from_file(
                sentinel_output, "no_such_pfsc_source_file.bin", valid_layout);
        } catch (const std::runtime_error&) { missing_rejected = true; }
        require(missing_rejected, "missing PFSC source was not rejected");
        require_text_file(sentinel_output, "KEEP_EXISTING_OUTPUT");

        std::cout << "OK: file-backed PFSC streaming, bounded 64 KiB working block, byte-for-byte match with in-memory assembler, direct and single-indirect payloads, exact source-size checks, same-file rejection and destination preservation\n";
        std::cout << "BLOCK_SIZE=" << kPfsBlockSize
                  << " SMALL_PFSC_BYTES=" << 2ull * kPfsBlockSize
                  << " INDIRECT_PFSC_BYTES=" << 14ull * kPfsBlockSize
                  << " INDIRECT_ENTRIES=" << (14u - kPfsDirectBlockCount)
                  << " METAL_PFSC_BLOCKS=106"
                  << " WORKING_BUFFER_BYTES=" << kPfsBlockSize << "\n";

        for (const auto& path : paths) std::remove(path.c_str());
        return 0;
    } catch (const std::exception& error) {
        for (const auto& path : paths) std::remove(path.c_str());
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
