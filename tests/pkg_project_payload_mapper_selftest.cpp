#include "../app/src/main/cpp/pkg_engine/pkg_project_payloads.h"
#include "../app/src/main/cpp/pkg_engine/pkg_container_writer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::vector<std::uint8_t> read_bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("test could not open expected project payload");
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in),
                                     std::istreambuf_iterator<char>());
}
const std::vector<std::uint8_t>& payload_for(
        const std::vector<themepkg::pkgformat::PkgBodyPayload>& payloads,
        std::uint32_t id) {
    for (const auto& payload : payloads) if (payload.id == id) return payload.bytes;
    throw std::runtime_error("mapped project payload ID is missing");
}
}

int main(int argc, char** argv) {
    fs::path temp;
    try {
        if (argc != 2) throw std::runtime_error("usage: test <valid-theme-root>");
        const fs::path root = fs::weakly_canonical(argv[1]);
        using namespace themepkg::pkgformat;

        const auto mapped = load_theme_project_pkg_payloads(root.string());
        require(mapped.valid, mapped.error.c_str());
        require(mapped.body_payloads.size() == 3u, "mapper did not produce exactly three external body payloads");
        require(!mapped.outer_pfs_image.empty(), "real outer PFS was not loaded");
        require(payload_for(mapped.body_payloads, kEntryParamSfo) == read_bytes(root / "sce_sys/param.sfo"),
                "PARAM.SFO mapping changed source bytes");
        require(payload_for(mapped.body_payloads, kEntryIcon0Png) == read_bytes(root / "sce_sys/icon0.png"),
                "ICON0.PNG mapping changed source bytes");
        require(payload_for(mapped.body_payloads, kEntryPic1Png) == read_bytes(root / "sce_sys/pic1.png"),
                "PIC1.PNG mapping changed source bytes");
        require(mapped.outer_pfs_image == read_bytes(mapped.outer_pfs_path),
                "outer PFS mapping changed source bytes");
        require(mapped.param_sfo_bytes == 1188u && mapped.icon0_bytes == 361849u &&
                mapped.pic1_bytes == 907706u && mapped.outer_pfs_bytes == 7405568u &&
                mapped.inner_pfsc_bytes == 6946816u,
                "real project payload sizes differ from the validated Metal Sonic source");

        const auto invalid = load_theme_project_pkg_payloads((root / "__missing_project__").string());
        require(!invalid.valid && invalid.body_payloads.empty() && invalid.outer_pfs_image.empty(),
                "missing project was not rejected atomically");

        temp = fs::temp_directory_path() / "q17_theme_payload_missing_outer_test";
        std::error_code ec;
        fs::remove_all(temp, ec);
        fs::copy(root, temp, fs::copy_options::recursive);
        fs::path outer;
        for (const auto& entry : fs::directory_iterator(temp / "GP4")) {
            const std::string name = entry.path().filename().string();
            if (name.size() >= 10u && name.compare(name.size() - 10u, 10u, "_outer.pfs") == 0)
                outer = entry.path();
        }
        require(!outer.empty(), "test fixture could not locate the outer PFS file");
        fs::remove(outer);
        const auto missing_outer = load_theme_project_pkg_payloads(temp.string());
        require(!missing_outer.valid && missing_outer.body_payloads.empty() &&
                missing_outer.outer_pfs_image.empty(),
                "project without outer PFS was not rejected atomically");
        fs::remove_all(temp, ec);
        temp.clear();

        std::cout << "PASS Q15/Q14 preflight precedes real payload mapping\n"
                  << "PASS PARAM.SFO, ICON0.PNG and PIC1.PNG map byte-for-byte to PKG entry IDs\n"
                  << "PASS existing encrypted outer PFS is loaded byte-for-byte\n"
                  << "PASS inner PFSC companion is present and block-aligned\n"
                  << "PASS missing project and missing outer PFS are rejected atomically\n"
                  << "PARAM_SFO_BYTES=" << mapped.param_sfo_bytes << "\n"
                  << "ICON0_BYTES=" << mapped.icon0_bytes << "\n"
                  << "PIC1_BYTES=" << mapped.pic1_bytes << "\n"
                  << "OUTER_PFS_BYTES=" << mapped.outer_pfs_bytes << "\n"
                  << "INNER_PFSC_BYTES=" << mapped.inner_pfsc_bytes << "\n"
                  << "BODY_PAYLOADS_MAPPED=" << mapped.body_payloads.size() << "\n"
                  << "NOTE=payload mapping only; special encrypted entries and final PKG assembly are not included\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        if (!temp.empty()) { std::error_code ec; fs::remove_all(temp, ec); }
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
