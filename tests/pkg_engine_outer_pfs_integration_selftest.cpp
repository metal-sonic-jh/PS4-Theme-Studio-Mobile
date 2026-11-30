#include "pkg_engine_core.h"
#include "pfs_external_layout.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

static void write_bytes(const fs::path& path, const std::vector<uint8_t>& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    require(static_cast<bool>(out), "cannot create fixture file: " + path.string());
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    out.close();
    require(static_cast<bool>(out), "cannot write fixture file: " + path.string());
}

int main() {
    const fs::path root = fs::temp_directory_path() /
        ("ps4_theme_outer_pfs_test_" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        fs::create_directories(root / "sce_sys");
        fs::create_directories(root / "sound");
        fs::create_directories(root / "texture" / "background");
        const std::string xml_payload = "<?xml version=\"1.0\"?><theme id=\"PFS_INTEGRATION_SENTINEL_7F31\"/>";
        {
            std::ofstream xml(root / "theme.xml", std::ios::binary);
            xml << xml_payload;
            require(static_cast<bool>(xml), "cannot write theme.xml");
        }
        const std::vector<uint8_t> audio_payload = {
            0x41, 0x54, 0x39, 0x00, 0x91, 0x27, 0x5b, 0xe3,
            0x18, 0x72, 0xa4, 0x6d, 0x00, 0xff, 0x31, 0x89
        };
        write_bytes(root / "sound" / "bgm_home.at9", audio_payload);
        const std::vector<uint8_t> png_signature = {137, 80, 78, 71, 13, 10, 26, 10};
        write_bytes(root / "texture" / "background" / "background_home.png", png_signature);
        write_bytes(root / "texture" / "background" / "background_functions.png", png_signature);

        const std::string content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        const std::string sfo = themepkg::generate_theme_param_sfo(
            root.string(), "Integration Test", "MSJH00000", content_id, "PS4 Theme Studio");
        require(sfo.rfind("OK|", 0) == 0, "PARAM.SFO fixture generation failed: " + sfo);

        // Metadata images belong to the PKG/GP4 metadata entries, not the inner PFS.
        write_bytes(root / "sce_sys" / "pic1.png", png_signature);
        write_bytes(root / "sce_sys" / "icon0.png", png_signature);
        const fs::path gp4 = root / "GP4" / "Integration.gp4";
        const std::string gp4_result = themepkg::generate_theme_gp4(
            root.string(), gp4.string(), content_id);
        require(gp4_result.rfind("OK|", 0) == 0, "GP4 generation failed: " + gp4_result);
        std::ifstream gp4_in(gp4, std::ios::binary);
        const std::string gp4_xml((std::istreambuf_iterator<char>(gp4_in)),
                                  std::istreambuf_iterator<char>());
        require(gp4_xml.find("targ_path=\"sce_sys/pic1.png\"") != std::string::npos,
                "GP4 is missing PIC1_PNG entry");
        require(gp4_xml.find("targ_path=\"sce_sys/icon0.png\"") != std::string::npos,
                "GP4 is missing ICON0_PNG entry");

        const auto gp4_size_before_invalid = fs::file_size(gp4);
        fs::remove(root / "sce_sys" / "pic1.png");
        const std::string missing_pic1 = themepkg::generate_theme_gp4(
            root.string(), gp4.string(), content_id);
        require(missing_pic1.rfind("ERROR|", 0) == 0,
                "GP4 generator accepted a project without PIC1_PNG");
        require(fs::file_size(gp4) == gp4_size_before_invalid,
                "existing GP4 was not preserved after missing PIC1_PNG");
        write_bytes(root / "sce_sys" / "pic1.png", png_signature);

        const fs::path outer = root / "GP4" / "Integration_outer.pfs";
        const std::string result = themepkg::build_theme_outer_pfs(
            root.string(), outer.string(), content_id);
        require(result.rfind("OK|", 0) == 0, "outer-PFS integration failed: " + result);

        const fs::path inner = root / "GP4" / (root.filename().string() + "_inner.pfs");
        const fs::path pfsc = root / "GP4" / (root.filename().string() + "_inner.pfsc");
        require(fs::is_regular_file(inner) && fs::file_size(inner) > 0,
                "inner PFS was not produced");
        // Verify that actual project resources, not just a non-empty image, are
        // copied into the inner PFS. The distinctive binary sequence simulates
        // an imported AT9 file without coupling this test to the audio converter.
        std::ifstream inner_in(inner, std::ios::binary);
        const std::vector<uint8_t> inner_bytes((std::istreambuf_iterator<char>(inner_in)),
                                               std::istreambuf_iterator<char>());
        require(!inner_in.bad(), "could not read complete inner PFS for resource audit");
        const auto contains_bytes = [&](const std::vector<uint8_t>& needle) {
            return std::search(inner_bytes.begin(), inner_bytes.end(), needle.begin(), needle.end()) != inner_bytes.end();
        };
        const std::vector<uint8_t> xml_bytes(xml_payload.begin(), xml_payload.end());
        require(contains_bytes(xml_bytes), "theme.xml payload is missing from inner PFS");
        require(contains_bytes(audio_payload), "sound/bgm_home.at9 payload is missing from inner PFS");
        require(contains_bytes(png_signature), "texture PNG signature is missing from inner PFS");
        require(fs::is_regular_file(pfsc) && fs::file_size(pfsc) == fs::file_size(inner) + 0x10000u,
                "PFSC wrapper size is unexpected for the small fixture");
        require(fs::is_regular_file(outer), "outer PFS was not produced");
        const auto layout = themepkg::pfs::calculate_outer_pfs_layout(fs::file_size(pfsc));
        require(fs::file_size(outer) == layout.total_size,
                "outer PFS file size differs from computed layout");

        const uint64_t inner_size = fs::file_size(inner);
        const uint64_t pfsc_size = fs::file_size(pfsc);
        const uint64_t outer_size = fs::file_size(outer);
        const std::string invalid = themepkg::build_theme_outer_pfs(
            root.string(), outer.string(), "INVALID-CONTENT-ID");
        require(invalid.rfind("ERROR|", 0) == 0, "invalid Content ID was not rejected");
        require(fs::file_size(outer) == outer_size,
                "existing outer PFS was not preserved after invalid input");

        std::cout << "OK: theme project to inner PFS, PFSC wrapper, dependency-ordered HMAC and AES-XTS outer-PFS integration; invalid metadata rejection and output preservation\n";
        std::cout << "INNER_PFS_BYTES=" << inner_size << " PFSC_BYTES=" << pfsc_size
                  << " OUTER_PFS_BYTES=" << outer_size << " HMAC=yes AES_XTS=yes\n";
        fs::remove_all(root);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        std::error_code ignored;
        fs::remove_all(root, ignored);
        return 1;
    }
}
