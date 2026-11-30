#include "../app/src/main/cpp/pkg_engine/pkg_project_payloads.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using namespace themepkg::pkgformat;
namespace {
void write_bytes(const fs::path& path, const unsigned char* data, std::size_t size) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!out) throw std::runtime_error("fixture write failed");
}
void write_text(const fs::path& path, const std::string& value) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary); out << value;
    if (!out) throw std::runtime_error("fixture write failed");
}
void expect(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS: " << label << '\n';
}
void make_project(const fs::path& root) {
    static constexpr unsigned char sfo[] = {0x00,0x50,0x53,0x46,1,1,0,0};
    static constexpr unsigned char png[] = {137,80,78,71,13,10,26,10,0,1,2,3};
    write_text(root/"theme.xml", "<theme/>\n");
    write_bytes(root/"sce_sys/param.sfo",sfo,sizeof(sfo));
    write_bytes(root/"sce_sys/icon0.png",png,sizeof(png));
    write_bytes(root/"sce_sys/pic1.png",png,sizeof(png));
    write_bytes(root/"texture/background/background_home.png",png,sizeof(png));
    write_bytes(root/"texture/background/background_functions.png",png,sizeof(png));
    write_text(root/"sound/snd0.at9","audio-data");
}
}
int main() {
    try {
        const fs::path base=fs::temp_directory_path()/"ps4_theme_payloads_42p";
        fs::remove_all(base);
        const fs::path project=base/"theme"; make_project(project);
        const fs::path pfs=base/"theme_outer.pfs";
        const std::string pfs_data="outer-pfs-binary-fixture"; write_text(pfs,pfs_data);
        auto r=load_theme_project_pkg_payloads(project.string(),pfs.string());
        expect(r.loaded,"real project files and external PFS loaded");
        expect(r.payloads.param_sfo.size()==8 && r.payloads.icon0_png.size()==12 && r.payloads.pic1_png.size()==12,
               "standalone PARAM.SFO, ICON0 and PIC1 bytes preserved");
        expect(std::string(r.payloads.outer_pfs.begin(),r.payloads.outer_pfs.end())==pfs_data,
               "external PFS copied byte-for-byte");
        expect(r.payloads.source_files_bytes==32,"source payload byte total calculated");

        write_text(project/"sce_sys/icon0.png","changed-size");
        r=load_theme_project_pkg_payloads(project.string(),pfs.string());
        expect(!r.loaded && r.payloads.icon0_png.empty(),"changed source after inventory rejected atomically");

        make_project(project);
        r=load_theme_project_pkg_payloads(project.string(),pfs.string(),4);
        expect(!r.loaded && r.payloads.outer_pfs.empty(),"external PFS size limit enforced atomically");
        fs::remove_all(base);
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n'; return 1;
    }
}
