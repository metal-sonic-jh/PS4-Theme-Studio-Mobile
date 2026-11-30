#include "pkg_container_format.h"

#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: pkg_container_format_selftest <reference.pkg>\n";
        return 2;
    }
    try {
        const auto pkg = themepkg::pkg::inspect_pkg_file(argv[1]);
        const auto& h = pkg.header;
        if (h.content_type != 0x1b) throw std::runtime_error("expected AC content type 0x1B");
        if (h.iro_tag != 2) throw std::runtime_error("expected system-theme IRO_TAG=2");
        if (h.content_id != "UP0001-MSJH00000_00-METALSONICTHEME0")
            throw std::runtime_error("unexpected Content ID in reference PKG");
        if (!pkg.has_param_sfo || !pkg.has_icon0_png || !pkg.has_pic1_png || !pkg.has_pfs_image)
            throw std::runtime_error("one or more required theme PKG components are missing");
        if (pkg.entries.size() != h.entry_count) throw std::runtime_error("entry count mismatch");
        std::cout << "OK: PKG header and metadata table parsed; AC=0x1B; IRO_TAG=2; "
                  << "PARAM_SFO/ICON0_PNG/PIC1_PNG/PFS present\n"
                  << "CONTENT_ID=" << h.content_id << "\n"
                  << "ENTRIES=" << pkg.entries.size() << "\n"
                  << "PKG_BYTES=" << h.package_size << "\n"
                  << "PFS_OFFSET=" << h.pfs_image_offset << " PFS_BYTES=" << h.pfs_image_size << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
