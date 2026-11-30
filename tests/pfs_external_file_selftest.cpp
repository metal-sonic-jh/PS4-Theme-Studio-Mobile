#include "pfs_external_file.h"
#include "pfs_external_image.h"
#include "pfs_external_layout.h"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::pfs;

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Could not reopen generated PFS file");
    return std::vector<uint8_t>(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>());
}

} // namespace

int main() {
    const std::string path = "pfs_external_file_selftest.tmp";
    std::remove(path.c_str());

    try {
        const uint64_t pfsc_size = 2ull * kPfsBlockSize;
        PfsExternalLayout layout = calculate_outer_pfs_layout(pfsc_size);
        std::vector<uint8_t> pfsc(static_cast<size_t>(pfsc_size));
        for (size_t i = 0; i < pfsc.size(); ++i) {
            pfsc[i] = static_cast<uint8_t>((i * 37u + 11u) & 0xFFu);
        }

        const std::vector<uint8_t> expected = build_outer_pfs_image(layout, pfsc);
        const uint64_t written = write_outer_pfs_image_file(path, layout, pfsc);
        require(written == expected.size(), "reported byte count mismatch");

        const std::vector<uint8_t> actual = read_file(path);
        require(actual.size() == expected.size(), "file size differs from memory image");
        require(actual == expected, "file bytes differ from memory image");

        bool rejected_empty_path = false;
        try {
            (void)write_outer_pfs_image_file("", layout, pfsc);
        } catch (const std::invalid_argument&) {
            rejected_empty_path = true;
        }
        require(rejected_empty_path, "empty output path was not rejected");

        bool rejected_invalid_layout = false;
        PfsExternalLayout invalid = layout;
        invalid.total_size += kPfsBlockSize;
        try {
            (void)write_outer_pfs_image_file(path, invalid, pfsc);
        } catch (const std::invalid_argument&) {
            rejected_invalid_layout = true;
        }
        require(rejected_invalid_layout, "invalid layout was not rejected");

        const std::vector<uint8_t> after_rejection = read_file(path);
        require(after_rejection == expected,
                "invalid input truncated or modified the existing output");

        std::remove(path.c_str());
        std::cout << "OK: filesystem PFS image writing, exact file size, byte-for-byte readback, empty-path rejection, invalid-layout rejection and preservation of existing output\n";
        std::cout << "PFSC_BYTES=" << pfsc.size()
                  << " OUTER_BYTES=" << written
                  << " READBACK_BYTES=" << actual.size() << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::remove(path.c_str());
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
