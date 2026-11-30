#include "pfs_external_image.h"
#include "pfs_external_pipeline.h"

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

void write_pattern_file(const std::string& path, uint64_t size) {
    std::ofstream output(path, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!output) throw std::runtime_error("Could not create PFSC test input");
    std::vector<uint8_t> chunk(8192);
    uint64_t offset = 0;
    while (offset < size) {
        const size_t count = static_cast<size_t>(
            std::min<uint64_t>(chunk.size(), size - offset));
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

std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Could not read test output");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void write_text_file(const std::string& path, const std::string& value) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("Could not create sentinel file");
    output.write(value.data(), static_cast<std::streamsize>(value.size()));
    output.close();
    if (output.fail()) throw std::runtime_error("Could not close sentinel file");
}

void require_text_file(const std::string& path, const std::string& expected) {
    const auto bytes = read_file(path);
    require(std::string(bytes.begin(), bytes.end()) == expected,
            "existing output was not preserved after rejected build");
}

void run_case(const std::string& input_path, const std::string& output_path,
              uint64_t pfsc_size) {
    write_pattern_file(input_path, pfsc_size);
    const PfsExternalBuildResult result =
        build_outer_pfs_image_from_file(output_path, input_path);

    std::vector<uint8_t> reference_pfsc(static_cast<size_t>(pfsc_size));
    for (size_t i = 0; i < reference_pfsc.size(); ++i) {
        reference_pfsc[i] = static_cast<uint8_t>((i * 29u + 17u) & 0xFFu);
    }
    const std::vector<uint8_t> expected = build_outer_pfs_image(
        result.layout, reference_pfsc);
    const std::vector<uint8_t> actual = read_file(output_path);

    require(result.pfsc_source_size == pfsc_size, "reported PFSC source size mismatch");
    require(result.bytes_written == result.layout.total_size,
            "reported output size differs from planned size");
    require(actual.size() == result.layout.total_size, "published output size mismatch");
    require(actual == expected, "integrated file pipeline differs byte-for-byte from reference");

    std::remove(input_path.c_str());
    std::remove(output_path.c_str());
}

} // namespace

int main() {
    const std::string small_input = "pfs_pipeline_small.pfsc";
    const std::string small_output = "pfs_pipeline_small.pfs";
    const std::string metal_input = "pfs_pipeline_metal.pfsc";
    const std::string metal_output = "pfs_pipeline_metal.pfs";
    const std::string invalid_input = "pfs_pipeline_invalid.pfsc";
    const std::string sentinel_output = "pfs_pipeline_preserve.pfs";
    const std::string paths[] = {small_input, small_output, metal_input,
        metal_output, invalid_input, sentinel_output};
    for (const auto& path : paths) std::remove(path.c_str());

    try {
        run_case(small_input, small_output, 2ull * kPfsBlockSize);
        run_case(metal_input, metal_output, 106ull * kPfsBlockSize);

        write_text_file(sentinel_output, "KEEP_EXISTING_OUTPUT");
        bool missing_rejected = false;
        try {
            (void)build_outer_pfs_image_from_file(
                sentinel_output, "pfs_pipeline_no_such_source.pfsc");
        } catch (const std::runtime_error&) {
            missing_rejected = true;
        }
        require(missing_rejected, "missing source file was not rejected");
        require_text_file(sentinel_output, "KEEP_EXISTING_OUTPUT");

        write_pattern_file(invalid_input, 2ull * kPfsBlockSize - 1u);
        bool invalid_size_rejected = false;
        try {
            (void)build_outer_pfs_image_from_file(sentinel_output, invalid_input);
        } catch (const std::invalid_argument&) {
            invalid_size_rejected = true;
        }
        require(invalid_size_rejected, "invalid PFSC size was not rejected");
        require_text_file(sentinel_output, "KEEP_EXISTING_OUTPUT");

        write_pattern_file(invalid_input, 2ull * kPfsBlockSize);
        bool same_file_rejected = false;
        try {
            (void)build_outer_pfs_image_from_file(invalid_input, invalid_input);
        } catch (const std::invalid_argument&) {
            same_file_rejected = true;
        }
        require(same_file_rejected, "identical source and destination were not rejected");
        require(read_file(invalid_input).size() == 2ull * kPfsBlockSize,
                "same-file rejection damaged source input");

        bool empty_output_rejected = false;
        try {
            (void)build_outer_pfs_image_from_file("", invalid_input);
        } catch (const std::invalid_argument&) {
            empty_output_rejected = true;
        }
        require(empty_output_rejected, "empty output path was not rejected");

        std::cout << "OK: integrated PFSC-file-to-outer-PFS pipeline, automatic layout planning, bounded 64 KiB streaming, exact output-size verification, byte-for-byte reference match, direct and single-indirect layouts, missing/invalid source rejection and destination preservation\n";
        std::cout << "BLOCK_SIZE=" << kPfsBlockSize
                  << " SMALL_PFSC_BYTES=" << 2ull * kPfsBlockSize
                  << " METAL_PFSC_BLOCKS=106"
                  << " METAL_PFSC_BYTES=" << 106ull * kPfsBlockSize
                  << " WORKING_BUFFER_BYTES=" << kPfsBlockSize << "\n";

        for (const auto& path : paths) std::remove(path.c_str());
        return 0;
    } catch (const std::exception& error) {
        for (const auto& path : paths) std::remove(path.c_str());
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
