#pragma once
#include <cstdint>
#include <string>
namespace themepkg::semantic {
struct ThemeSemanticReport {
    bool valid = false;
    uint32_t png_count = 0;
    uint32_t png_chunks_checked = 0;
    uint64_t png_bytes_checked = 0;
    uint64_t at9_bytes = 0;
    uint32_t at9_data_chunks = 0;
    std::string error;
};
ThemeSemanticReport validate_static_theme_project(const std::string& project_root);
}
