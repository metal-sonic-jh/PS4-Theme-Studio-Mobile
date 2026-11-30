#include "pkg_project_source.h"
#include <iostream>
#include <string>
int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "usage: test <theme-root>\n"; return 2; }
    const auto report = themepkg::pkgformat::inspect_theme_project_source(argv[1]);
    if (!report.valid) { std::cerr << "FAIL project source preflight: " << report.error << "\n"; return 1; }
    if (!report.semantic_validation_passed || report.semantic_png_count != 15 ||
        report.semantic_png_chunks_checked != 687 || report.semantic_at9_bytes == 0) {
        std::cerr << "FAIL semantic report was not propagated into project source report\n"; return 1;
    }
    std::cout << "PASS source inventory and mandatory Q14 semantic gate\n";
    std::cout << "PASS semantic counters propagated to PKG source report\n";
    std::cout << "PROJECT_FILES=" << report.file_count << "\n";
    std::cout << "PROJECT_BYTES=" << report.total_bytes << "\n";
    std::cout << "INNER_PFS_SOURCE_BYTES=" << report.inner_pfs_bytes << "\n";
    std::cout << "PNG_FILES=" << report.semantic_png_count << "\n";
    std::cout << "PNG_CHUNKS=" << report.semantic_png_chunks_checked << "\n";
    std::cout << "PNG_BYTES=" << report.semantic_png_bytes_checked << "\n";
    std::cout << "AT9_BYTES=" << report.semantic_at9_bytes << "\n";
    std::cout << "RESULT=PASS\n";
    return 0;
}
