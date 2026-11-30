#include "pkg_special_entries_assembler.h"
#include "pkg_container_writer.h"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
std::vector<std::uint8_t> read_file(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open reference file: " + p);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
void check_ref(const std::vector<std::uint8_t>& got, const std::string& root,
               const char* name, bool compare) {
    const auto ref = read_file(root + "/" + name + ".plaintext.bin");
    require(got.size() == ref.size(), "generated payload size differs from reference");
    if (compare) require(got == ref, "generated payload differs byte-for-byte from reference");
}
}
int main(int argc, char** argv) {
 try {
    if (argc != 2) throw std::runtime_error("usage: selftest SPECIAL_ENTRIES_DIR");
    const std::string root = argv[1];
    themepkg::special::ThemeSpecialEntryOptions options;
    options.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
    options.passcode = std::string(32, '0');
    const auto payloads = themepkg::special::assemble_theme_special_entry_payloads(options);
    require(payloads.size() == 6, "assembler must return exactly six entries");
    const std::uint32_t ids[] = {0x10u, 0x20u, 0x80u, 0x400u, 0x401u, 0x409u};
    const std::size_t sizes[] = {0x800u, 0x100u, 0x180u, 0x400u, 0x200u, 0x2000u};
    for (std::size_t i=0; i<6; ++i) {
      require(payloads[i].id == ids[i], "special entry ID/order mismatch");
      require(payloads[i].bytes.size() == sizes[i], "special entry fixed size mismatch");
    }
    std::cout << "PASS six special entries emitted in reference metadata order\n";
    check_ref(payloads[0].bytes, root, "KEYS", true);
    std::cout << "PASS ENTRY_KEYS matches reference plaintext byte-for-byte\n";
    check_ref(payloads[1].bytes, root, "IMAGE_KEY", true);
    std::cout << "PASS IMAGE_KEY matches reference plaintext byte-for-byte\n";
    check_ref(payloads[2].bytes, root, "GENERAL_DIGESTS", false);
    require(std::all_of(payloads[2].bytes.begin(), payloads[2].bytes.end(),
                        [](std::uint8_t b){return b==0;}),
            "GENERAL_DIGESTS placeholder must be zero initialized");
    std::cout << "PASS GENERAL_DIGESTS reserves exact size and is zero pending finalizer\n";
    check_ref(payloads[3].bytes, root, "LICENSE_DAT", true);
    std::cout << "PASS LICENSE_DAT matches reference plaintext byte-for-byte\n";
    check_ref(payloads[4].bytes, root, "LICENSE_INFO", true);
    std::cout << "PASS LICENSE_INFO matches reference plaintext byte-for-byte\n";
    check_ref(payloads[5].bytes, root, "PSRESERVED_DAT", true);
    std::cout << "PASS PSRESERVED_DAT matches reference plaintext byte-for-byte\n";

    auto bad = options; bad.content_id.pop_back();
    bool rejected=false; try { (void)themepkg::special::assemble_theme_special_entry_payloads(bad); }
    catch (const std::exception&) { rejected=true; }
    require(rejected, "invalid Content ID must be rejected");
    bad=options; bad.entitlement_key.assign(15, 0);
    rejected=false; try { (void)themepkg::special::assemble_theme_special_entry_payloads(bad); }
    catch (const std::exception&) { rejected=true; }
    require(rejected, "invalid entitlement key length must be rejected");
    std::cout << "PASS invalid Content ID and entitlement lengths rejected\n";
    std::cout << "NOTE IMAGE_KEY, LICENSE_DAT and LICENSE_INFO are plaintext outputs here; existing metadata-aware body writer must encrypt them.\n";
    std::cout << "NOTE GENERAL_DIGESTS is finalized by the digest finalizer after candidate assembly.\n";
    std::cout << "RESULT=PASS\n";
    return 0;
 } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
