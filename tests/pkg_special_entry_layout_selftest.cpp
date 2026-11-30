#include "../app/src/main/cpp/pkg_engine/pkg_special_entry_analysis.h"
#include <iostream>
#include <stdexcept>
int main(int argc,char**argv) {
    try {
        if(argc!=2) throw std::runtime_error("usage: test <PS4_THEME_SPECIAL_ENTRIES directory>");
        const auto r=themepkg::pkg::analyze_special_entry_reference(
            argv[1],"UP0001-MSJH00000_00-METALSONICTHEME0",std::string(32,'0'));
        if(!r.valid) throw std::runtime_error(r.error);
        for(const auto& c:r.checks) std::cout << "PASS: " << c << '\n';
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch(const std::exception&e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
