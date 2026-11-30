#include "pkg_special_entry_reference.h"
#include <iostream>
int main(int argc,char**argv){if(argc<3||argc>4){std::cerr<<"Usage: pkg_special_entry_dump <reference.pkg> <output_dir> [32-char-passcode]\n";return 2;}
 auto r=themepkg::pkgformat::dump_theme_special_entries(argv[1],argv[2],argc==4?argv[3]:"00000000000000000000000000000000");
 if(!r.success){std::cerr<<"RESULT=FAIL: "<<r.error<<"\n";return 1;}
 std::cout<<"CONTENT_ID="<<r.content_id<<"\n";for(const auto&e:r.entries)std::cout<<e.name<<" SIZE="<<e.data_size<<" ENCRYPTED="<<(e.decrypted?"YES":"NO")<<" PLAINTEXT_SHA256="<<e.plaintext_sha256<<"\n";
 std::cout<<"OUTPUT_FILES="<<argv[2]<<"\nRESULT=PASS\n";return 0;}
