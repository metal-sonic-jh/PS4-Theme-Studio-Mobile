#include "../app/src/main/cpp/pkg_engine/pkg_project_payloads.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace themepkg::pkgformat;

namespace {
void write_bytes(const fs::path& path, const std::vector<std::uint8_t>& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw std::runtime_error("fixture write failed: " + path.string());
}

void write_text(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << text;
    if (!out) throw std::runtime_error("fixture write failed: " + path.string());
}

void expect(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS: " << label << '\n';
}

std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1u) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc ^ 0xffffffffu;
}

void append_be32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value >> 24u));
    bytes.push_back(static_cast<std::uint8_t>(value >> 16u));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8u));
    bytes.push_back(static_cast<std::uint8_t>(value));
}

void append_png_chunk(std::vector<std::uint8_t>& png, const char type[4],
                      const std::vector<std::uint8_t>& data) {
    append_be32(png, static_cast<std::uint32_t>(data.size()));
    const std::size_t crc_start = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), data.begin(), data.end());
    append_be32(png, crc32(png.data() + crc_start, png.size() - crc_start));
}

std::vector<std::uint8_t> make_png(std::uint32_t width, std::uint32_t height) {
    std::vector<std::uint8_t> png{137, 80, 78, 71, 13, 10, 26, 10};
    std::vector<std::uint8_t> ihdr;
    append_be32(ihdr, width);
    append_be32(ihdr, height);
    ihdr.insert(ihdr.end(), {8, 6, 0, 0, 0});
    append_png_chunk(png, "IHDR", ihdr);
    append_png_chunk(png, "IDAT", {0x78, 0x9c, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01});
    append_png_chunk(png, "IEND", {});
    return png;
}

void make_project(const fs::path& root) {
    write_text(root / "theme.xml",
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
        "<theme><format-version>4.0</format-version><themecolor>0</themecolor>"
        "<label>Payload Fixture</label><fontcolor>#FFFFFFFF</fontcolor>"
        "<fontshadowcolor>#FF000000</fontshadowcolor><focuscolor>#FF1E9BFF</focuscolor>"
        "<homescreen-dimmer>#00FFFFFF</homescreen-dimmer>"
        "<functionscreen-dimmer>#00FFFFFF</functionscreen-dimmer>"
        "<titlename-dimmer>#00FFFFFF</titlename-dimmer>"
        "<homebgm-enable>False</homebgm-enable></theme>\n");
    write_bytes(root / "sce_sys/param.sfo", {0x00, 0x50, 0x53, 0x46, 1, 1, 0, 0});
    write_bytes(root / "sce_sys/icon0.png", make_png(512, 512));
    write_bytes(root / "sce_sys/pic1.png", make_png(1920, 1080));
    write_bytes(root / "texture/background/background_home.png", make_png(1920, 1080));
    write_bytes(root / "texture/background/background_functions.png", make_png(1920, 1080));
}

void make_gp4_outputs(const fs::path& gp4) {
    write_bytes(gp4 / "Payload_outer.pfs", std::vector<std::uint8_t>(0x10000, 0x5a));
    write_bytes(gp4 / "Payload_inner.pfsc", std::vector<std::uint8_t>(0x10000, 0xa5));
}
}

int main() {
    try {
        const fs::path base = fs::temp_directory_path() / "ps4_theme_payloads_q27_test";
        fs::remove_all(base);
        const fs::path project = base / "theme";
        const fs::path gp4 = base / "GP4-output";
        make_project(project);
        make_gp4_outputs(gp4);

        auto report = load_theme_project_pkg_payloads(project.string(), gp4.string());
        expect(report.valid, "real project files and GP4 PFS outputs loaded");
        expect(report.param_sfo_bytes == 8 && report.icon0_bytes > 8 && report.pic1_bytes > 8,
               "standalone PARAM.SFO, ICON0 and PIC1 byte counts preserved");
        expect(report.outer_pfs_image.size() == 0x10000 && report.outer_pfs_bytes == 0x10000,
               "outer PFS image copied byte-for-byte with its recorded size");
        expect(report.inner_pfsc_bytes == 0x10000,
               "inner PFSC output must be present and 0x10000-byte aligned");
        expect(report.body_payloads.size() == 3 &&
                   report.body_payloads[0].id == kEntryParamSfo &&
                   report.body_payloads[1].id == kEntryIcon0Png &&
                   report.body_payloads[2].id == kEntryPic1Png,
               "PKG payload entries use the expected PS4 system-entry IDs");

        write_text(project / "sce_sys/icon0.png", "changed-size");
        report = load_theme_project_pkg_payloads(project.string(), gp4.string());
        expect(!report.valid && report.body_payloads.empty() && report.outer_pfs_image.empty(),
               "changed source after inventory is rejected atomically");

        make_project(project);
        fs::remove(gp4 / "Payload_inner.pfsc");
        report = load_theme_project_pkg_payloads(project.string(), gp4.string());
        expect(!report.valid && report.outer_pfs_image.empty(),
               "missing inner PFSC is rejected atomically");

        fs::remove_all(base);
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
