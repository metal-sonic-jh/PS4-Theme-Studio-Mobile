#include "pkg_project_source.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using themepkg::pkgformat::inspect_theme_project_source;

namespace {
void write_bytes(const fs::path& path, const unsigned char* data, std::size_t size) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!out) throw std::runtime_error("fixture write failed");
}
void write_text(const fs::path& path, const std::string& value) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << value;
    if (!out) throw std::runtime_error("fixture write failed");
}
void expect(bool value, const char* label) {
    if (!value) throw std::runtime_error(label);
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
    const std::size_t crc_start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    append_be32(out, crc32(out.data() + crc_start, out.size() - crc_start));
}
void write_png(const fs::path& path, std::uint32_t width, std::uint32_t height) {
    std::vector<std::uint8_t> png{137, 80, 78, 71, 13, 10, 26, 10};
    std::vector<std::uint8_t> ihdr;
    append_be32(ihdr, width);
    append_be32(ihdr, height);
    ihdr.insert(ihdr.end(), {8, 6, 0, 0, 0});
    append_png_chunk(png, "IHDR", ihdr);
    append_png_chunk(png, "IDAT", {0x78, 0x9c, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01});
    append_png_chunk(png, "IEND", {});
    write_bytes(path, png.data(), png.size());
}
void write_at9(const fs::path& path, bool truncate_fmt = false, std::uint32_t bitrate_kbps = 144) {
    std::vector<std::uint8_t> wave;
    const auto append_le32 = [&](std::uint32_t v) {
        wave.push_back(static_cast<std::uint8_t>(v));
        wave.push_back(static_cast<std::uint8_t>(v >> 8u));
        wave.push_back(static_cast<std::uint8_t>(v >> 16u));
        wave.push_back(static_cast<std::uint8_t>(v >> 24u));
    };
    const auto append_chunk = [&](const char id[4], const std::vector<std::uint8_t>& payload) {
        wave.insert(wave.end(), id, id + 4);
        append_le32(static_cast<std::uint32_t>(payload.size()));
        wave.insert(wave.end(), payload.begin(), payload.end());
        if (payload.size() & 1u) wave.push_back(0);
    };
    wave.insert(wave.end(), {'R', 'I', 'F', 'F'});
    append_le32(0); // Patched with total file length minus 8 below.
    wave.insert(wave.end(), {'W', 'A', 'V', 'E'});
    std::vector<std::uint8_t> fmt;
    const auto fmt_le16 = [&](std::uint16_t v) {
        fmt.push_back(static_cast<std::uint8_t>(v));
        fmt.push_back(static_cast<std::uint8_t>(v >> 8u));
    };
    const auto fmt_le32 = [&](std::uint32_t v) {
        fmt.push_back(static_cast<std::uint8_t>(v));
        fmt.push_back(static_cast<std::uint8_t>(v >> 8u));
        fmt.push_back(static_cast<std::uint8_t>(v >> 16u));
        fmt.push_back(static_cast<std::uint8_t>(v >> 24u));
    };
    const std::uint32_t frame_bytes = bitrate_kbps * 1000u * 256u / (8u * 48000u);
    const std::uint32_t superframe_bytes = frame_bytes * 4u;
    const std::uint32_t byte_rate = superframe_bytes * 48000u / 1024u;
    const std::uint32_t config = (0xfeu << 24) | (7u << 20) | (2u << 17) |
        ((frame_bytes - 1u) << 5) | (2u << 3);
    fmt_le16(0xfffe); fmt_le16(2); fmt_le32(48000); fmt_le32(byte_rate);
    fmt_le16(static_cast<std::uint16_t>(superframe_bytes)); fmt_le16(0); fmt_le16(34);
    fmt_le16(1024); fmt_le32(3);
    const std::uint8_t guid[16] = {0xd2,0x42,0xe1,0x47,0xba,0x36,0x8d,0x4d,
        0x88,0xfc,0x61,0x65,0x4f,0x8c,0x83,0x6c};
    fmt.insert(fmt.end(), guid, guid + 16);
    fmt_le32(1);
    fmt.push_back(static_cast<std::uint8_t>(config >> 24u));
    fmt.push_back(static_cast<std::uint8_t>(config >> 16u));
    fmt.push_back(static_cast<std::uint8_t>(config >> 8u));
    fmt.push_back(static_cast<std::uint8_t>(config));
    fmt.insert(fmt.end(), {0,0,0,0});
    if (truncate_fmt) fmt.resize(40);
    append_chunk("fmt ", fmt);
    append_chunk("data", std::vector<std::uint8_t>(superframe_bytes, 0x55));
    const std::uint32_t riff_size = static_cast<std::uint32_t>(wave.size() - 8u);
    for (unsigned i = 0; i < 4; ++i)
        wave[4u + i] = static_cast<std::uint8_t>(riff_size >> (i * 8u));
    write_bytes(path, wave.data(), wave.size());
}
void make_fixture(const fs::path& root, bool music_enabled = true, bool include_music = true) {
    static constexpr unsigned char sfo[] = {0x00, 0x50, 0x53, 0x46, 1, 1, 0, 0};
    const std::string xml =
        "<theme><format-version>4.0</format-version><themecolor>0</themecolor>"
        "<label>Test Theme</label><fontcolor>#FFFFFFFF</fontcolor>"
        "<fontshadowcolor>#80000000</fontshadowcolor><focuscolor>#FF00FFFF</focuscolor>"
        "<homescreen-dimmer>#00000000</homescreen-dimmer>"
        "<functionscreen-dimmer>#00000000</functionscreen-dimmer>"
        "<titlename-dimmer>#00000000</titlename-dimmer>"
        "<homebgm-enable>" + std::string(music_enabled ? "True" : "False") + "</homebgm-enable></theme>\n";
    write_text(root / "theme.xml", xml);
    write_bytes(root / "sce_sys/param.sfo", sfo, sizeof(sfo));
    write_png(root / "sce_sys/icon0.png", 512, 512);
    write_png(root / "sce_sys/pic1.png", 1920, 1080);
    write_png(root / "texture/background/background_home.png", 1920, 1080);
    write_png(root / "texture/background/background_functions.png", 1920, 1080);
    write_png(root / "texture/function_icon/notification.png", 128, 128);
    write_png(root / "texture/function_icon/notification_glow.png", 152, 152);
    if (include_music) write_at9(root / "sound/bgm_home.at9");
    write_text(root / "project.json", "private metadata");
    write_text(root / "imports/source.tmp", "temporary");
}
}

int main() {
    try {
        const fs::path base = fs::temp_directory_path() / "ps4_theme_project_source_42o";
        fs::remove_all(base);
        const fs::path valid = base / "valid";
        make_fixture(valid);
        auto report = inspect_theme_project_source(valid.string());
        expect(report.valid, "valid real-project layout accepted");
        expect(report.file_count == 9, "mandatory files inventoried and private files excluded");
        expect(report.inner_pfs_bytes > 0 && report.total_bytes >= report.inner_pfs_bytes,
               "inner-PFS and total byte counts calculated");
        expect(report.files.front().relative_path == "sce_sys/icon0.png",
               "manifest is deterministic and sorted");

        const fs::path no_music = base / "no_music_disabled";
        make_fixture(no_music, false, false);
        report = inspect_theme_project_source(no_music.string());
        expect(report.valid && report.semantic_validation_passed && report.semantic_at9_bytes == 0,
               "home music may be absent when homebgm-enable is False");
        expect(!fs::exists(no_music / "sound"),
               "sound/ directory may be absent when home music is disabled");

        const fs::path missing_enabled_music = base / "missing_music_enabled";
        make_fixture(missing_enabled_music, true, false);
        report = inspect_theme_project_source(missing_enabled_music.string());
        expect(!report.valid && report.error.find("sound/") != std::string::npos,
               "home music remains mandatory when homebgm-enable is True");

        const std::array<std::uint32_t, 4> supported_bitrates = {{72, 96, 120, 144}};
        for (const std::uint32_t bitrate : supported_bitrates) {
            const fs::path at9_profile = base / ("at9_" + std::to_string(bitrate));
            make_fixture(at9_profile, true, false);
            write_at9(at9_profile / "sound/bgm_home.at9", false, bitrate);
            report = inspect_theme_project_source(at9_profile.string());
            expect(report.valid,
                   ("ATRAC9 " + std::to_string(bitrate) + " kbps profile accepted").c_str());
        }

        for (const std::uint32_t bitrate : {168u, 192u}) {
            const fs::path at9_profile = base / ("at9_unsupported_" + std::to_string(bitrate));
            make_fixture(at9_profile, true, false);
            write_at9(at9_profile / "sound/bgm_home.at9", false, bitrate);
            report = inspect_theme_project_source(at9_profile.string());
            expect(!report.valid && report.error.find("supported stereo bitrates") != std::string::npos,
                   ("ATRAC9 " + std::to_string(bitrate) + " kbps profile rejected above PS4 playback limit").c_str());
        }

        const fs::path flexible_preview = base / "flexible_preview_and_custom_icons";
        make_fixture(flexible_preview, false, false);
        write_png(flexible_preview / "texture/preview.png", 740, 416);
        write_png(flexible_preview / "texture/content_icon/custom_extra.png", 96, 80);
        write_text(flexible_preview / "theme.xml",
            "<theme><format-version>4.0</format-version><themecolor>0</themecolor>"
            "<label>Metal &amp; Sonic</label><fontcolor>#FFFFFFFF</fontcolor>"
            "<fontshadowcolor>#80000000</fontshadowcolor><focuscolor>#FF00FFFF</focuscolor>"
            "<homescreen-dimmer>#00000000</homescreen-dimmer>"
            "<functionscreen-dimmer>#00000000</functionscreen-dimmer>"
            "<titlename-dimmer>#00000000</titlename-dimmer>"
            "<homebgm-enable>False</homebgm-enable></theme>\n");
        report = inspect_theme_project_source(flexible_preview.string());
        expect(report.valid,
               "escaped XML label, non-1920 preview and extra custom PNG are accepted");

        const fs::path known_4k_icon = base / "known_4k_icon";
        make_fixture(known_4k_icon, false, false);
        write_png(known_4k_icon / "texture/content_icon/browser_4k.png", 660, 660);
        report = inspect_theme_project_source(known_4k_icon.string());
        expect(report.valid, "recognized 4K content icon accepts its 660x660 profile");

        const fs::path bad_known_4k_icon = base / "bad_known_4k_icon";
        make_fixture(bad_known_4k_icon, false, false);
        write_png(bad_known_4k_icon / "texture/content_icon/browser_4k.png", 512, 512);
        report = inspect_theme_project_source(bad_known_4k_icon.string());
        expect(!report.valid && report.error.find("660x660") != std::string::npos,
               "recognized 4K content icon still rejects the wrong dimensions");

        const fs::path missing = base / "missing";
        make_fixture(missing);
        fs::remove(missing / "sce_sys/pic1.png");
        report = inspect_theme_project_source(missing.string());
        expect(!report.valid && report.error.find("pic1.png") != std::string::npos,
               "missing mandatory PIC1 rejected");

        const fs::path bad_png = base / "bad_png";
        make_fixture(bad_png);
        write_text(bad_png / "sce_sys/icon0.png", "not-png");
        report = inspect_theme_project_source(bad_png.string());
        expect(!report.valid && report.error.find("PNG") != std::string::npos,
               "invalid metadata PNG signature rejected");

        const fs::path bad_sfo = base / "bad_sfo";
        make_fixture(bad_sfo);
        write_text(bad_sfo / "sce_sys/param.sfo", "not-sfo");
        report = inspect_theme_project_source(bad_sfo.string());
        expect(!report.valid && report.error.find("PSF") != std::string::npos,
               "invalid PARAM.SFO magic rejected");

        const fs::path no_bg = base / "no_bg";
        make_fixture(no_bg);
        fs::remove(no_bg / "texture/background/background_home.png");
        fs::remove(no_bg / "texture/background/background_functions.png");
        report = inspect_theme_project_source(no_bg.string());
        expect(report.valid && report.semantic_validation_passed,
               "both system backgrounds are optional when PIC1_PNG and ICON0_PNG are present");

        const fs::path bad_function_icon = base / "bad_function_icon";
        make_fixture(bad_function_icon);
        write_png(bad_function_icon / "texture/function_icon/notification.png", 127, 128);
        report = inspect_theme_project_source(bad_function_icon.string());
        expect(!report.valid && report.error.find("function icon base PNG must be 128x128") != std::string::npos,
               "all recognized function-icon base slots enforce 128x128 dimensions");

        const fs::path bad_at9 = base / "bad_at9";
        make_fixture(bad_at9);
        write_at9(bad_at9 / "sound/bgm_home.at9", true);
        report = inspect_theme_project_source(bad_at9.string());
        expect(!report.valid && report.error.find("ATRAC9 extension requires at least 52 bytes") != std::string::npos,
               "truncated ATRAC9 fmt extension rejected safely");

        fs::remove_all(base);
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
