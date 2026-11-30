#include "pkg_system_entry_reference_audit.h"
#include <iomanip>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <reference-theme.pkg>\n";
        return 2;
    }
    const auto r = themepkg::pkgformat::audit_theme_system_entries_in_reference_pkg(argv[1]);
    if (!r.valid) {
        std::cerr << "RESULT=FAIL: " << r.error << "\n";
        return 1;
    }
    std::cout << "PASS PKG header, metadata table and body ranges are valid\n";
    for (const auto& x : r.items) {
        std::cout << "PASS system entry 0x" << std::hex << std::setw(8) << std::setfill('0') << x.id
                  << std::dec << " size=" << x.data_size << " flags1=0x" << std::hex << x.flags1
                  << " flags2=0x" << x.flags2 << std::dec
                  << " all_zero=" << (x.all_zero ? "yes" : "no") << "\n";
    }
    std::cout << "PASS encrypted image-key and license entries are identified as ciphertext; no bytes exported\n";
    std::cout << "PASS PS_RESERVED_DAT matches the zero-filled reference profile\n";
    std::cout << "REFERENCE_PKG_BYTES=" << r.package_size << "\n";
    std::cout << "SPECIAL_ENTRIES_AUDITED=" << r.items.size() << "\n";
    std::cout << "RESULT=PASS\n";
    return 0;
}
