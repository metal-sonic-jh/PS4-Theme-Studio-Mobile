#include "../app/src/main/cpp/pkg_engine/pkg_project_payloads.h"
#include "../app/src/main/cpp/pkg_engine/pkg_container_writer.h"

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
    if (!out) throw std::runtime_error("fixture write failed");
}
void write_text(const fs::path& path, const std::string& value) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << value;
    if (!out) throw std::runtime_error("fixture write failed");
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
void append_be32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    out.push_back(static_cast<std::uint8_t>(value >> 24u));
    out.push_back(static_cast<std::uint8_t>(value >> 16u));
    out.push_back(static_cast<std::uint8_t>(value >> 8u));
    out.push_back(static_cast<std::uint8_t>(value));
}
void append_png_chunk(std::vector<std::uint8_t>& out, const char type[4],
                      const std::vector<std::uint8_t>& data) {
    append_be32(out, static_cast<std::uint32_t>(data.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    append_be32(out, crc32(out.data() + start, out.size() - start));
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
std::vector<std::uint8_t> make_at9() {
    std::vector<std::uint8_t> wave;
    auto le32 = [&](std::uint32_t v) {
        wave.push_back(static_cast<std::uint8_t>(v));
        wave.push_back(static_cast<std::uint8_t>(v >> 8u));
        wave.push_back(static_cast<std::uint8_t>(v >> 16u));
        wave.push_back(static_cast<std::uint8_t>(v >> 24u));
    };
    auto chunk = [&](const char id[4], const std::vector<std::uint8_t>& data) {
        wave.insert(wave.end(), id, id + 4);
        le32(static_cast<std::uint32_t>(data.size()));
        wave.insert(wave.end(), data.begin(), data.end());
        if (data.size() & 1u) wave.push_back(0);
    };
    wave.insert(wave.end(), {'R','I','F','F'}); le32(0);
    wave.insert(wave.end(), {'W','A','V','E'});
    std::vector<std::uint8_t> fmt;
    auto f16 = [&](std::uint16_t v) { fmt.push_back(static_cast<std::uint8_t>(v)); fmt.push_back(static_cast<std::uint8_t>(v >> 8u)); };
    auto f32 = [&](std::uint32_t v) { for (unsigned i=0;i<4;++i) fmt.push_back(static_cast<std::uint8_t>(v >> (8u*i))); };
    f16(0xfffe); f16(2); f32(48000); f32(18000); f16(384); f16(0); f16(34);
    f16(0); f32(3);
    const std::uint8_t guid[16] = {0xd2,0x42,0xe1,0x47,0xba,0x36,0x8d,0x4d,0x88,0xfc,0x61,0x65,0x4f,0x8c,0x83,0x6c};
    fmt.insert(fmt.end(), guid, guid + 16); f32(1);
    fmt.insert(fmt.end(), {0xfe,0x74,0x0b,0xf0,0,0,0,0});
    chunk("fmt ", fmt);
    chunk("data", std::vector<std::uint8_t>(384, 0x55));
    const std::uint32_t riff_size = static_cast<std::uint32_t>(wave.size() - 8u);
    for (unsigned i=0;i<4;++i) wave[4u+i] = static_cast<std::uint8_t>(riff_size >> (8u*i));
    return wave;
}
void make_project(const fs::path& root) {
    write_text(root / "theme.xml",
        "<theme><format-version>4.0</format-version><themecolor>0</themecolor>"
        "<label>Payload Test</label><fontcolor>#FFFFFFFF</fontcolor>"
        "<fontshadowcolor>#80000000</fontshadowcolor><focuscolor>#FF00FFFF</focuscolor>"
        "<homescreen-dimmer>#00000000</homescreen-dimmer>"
        "<functionscreen-dimmer>#00000000</functionscreen-dimmer>"
        "<titlename-dimmer>#00000000</titlename-dimmer>"
        "<homebgm-enable>True</homebgm-enable></theme>\n");
    write_bytes(root / "sce_sys/param.sfo", {0x00,0x50,0x53,0x46,1,1,0,0});
    write_bytes(root / "sce_sys/icon0.png", make_png(512, 512));
    write_bytes(root / "sce_sys/pic1.png", make_png(1920, 1080));
    write_bytes(root / "texture/background/background_home.png", make_png(1920, 1080));
    write_bytes(root / "texture/background/background_functions.png", make_png(1920, 1080));
    write_bytes(root / "texture/function_icon/notification.png", make_png(128, 128));
    write_bytes(root / "texture/function_icon/notification_glow.png", make_png(152, 152));
    write_bytes(root / "sound/bgm_home.at9", make_at9());
    write_text(root / "project.json", "private editor metadata");
}
const std::vector<std::uint8_t>& payload_for(const std::vector<PkgBodyPayload>& payloads, std::uint32_t id) {
    for (const auto& p : payloads) if (p.id == id) return p.bytes;
    throw std::runtime_error("mapped payload ID is missing");
}
}

int main() {
    const fs::path base = fs::temp_directory_path() / "ps4_theme_payloads_q17_current";
    try {
        std::error_code ec;
        fs::remove_all(base, ec);
        const fs::path project = base / "theme";
        const fs::path gp4 = project / "GP4";
        make_project(project);
        const std::vector<std::uint8_t> outer(0x10000, 0x5a);
        const std::vector<std::uint8_t> inner(0x10000, 0xa5);
        write_bytes(gp4 / "payload_test_outer.pfs", outer);
        write_bytes(gp4 / "payload_test_inner.pfsc", inner);

        auto report = load_theme_project_pkg_payloads(project.string());
        expect(report.valid, "current project preflight and payload mapping succeed");
        expect(report.body_payloads.size() == 3u, "exactly three external body payloads are mapped");
        expect(payload_for(report.body_payloads, kEntryParamSfo).size() == 8u,
               "PARAM.SFO maps to its current PKG entry ID");
        expect(payload_for(report.body_payloads, kEntryIcon0Png) == make_png(512, 512),
               "ICON0.PNG bytes are preserved");
        expect(payload_for(report.body_payloads, kEntryPic1Png) == make_png(1920, 1080),
               "PIC1.PNG bytes are preserved");
        expect(report.outer_pfs_image == outer, "outer PFS image is loaded byte-for-byte");
        expect(report.inner_pfsc_bytes == inner.size(), "inner PFSC companion is checked for block alignment");

        const auto missing = load_theme_project_pkg_payloads((base / "missing").string());
        expect(!missing.valid && missing.body_payloads.empty() && missing.outer_pfs_image.empty(),
               "missing project is rejected without partial output");

        fs::remove(gp4 / "payload_test_inner.pfsc");
        const auto missing_inner = load_theme_project_pkg_payloads(project.string());
        expect(!missing_inner.valid && missing_inner.body_payloads.empty() && missing_inner.outer_pfs_image.empty(),
               "missing inner PFSC is rejected atomically");

        fs::remove_all(base, ec);
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::error_code ec;
        fs::remove_all(base, ec);
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
