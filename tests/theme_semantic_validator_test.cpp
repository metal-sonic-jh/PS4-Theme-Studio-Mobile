#include "pfs_inner_theme_validator.h"
#include "theme_semantic_validator.h"
#include <cstdlib>
#include <iostream>
#include <string>
int main(){const char* pfs=std::getenv("INNER_PFS");const char* root=std::getenv("THEME_ROOT");if(!pfs||!root){std::cerr<<"FAIL INNER_PFS and THEME_ROOT are required\n";return 2;}auto structural=themepkg::pfs::validate_inner_theme_pfs_against_project(pfs,root);if(!structural.valid){std::cerr<<"FAIL Q13 structural prerequisite: "<<structural.error<<"\n";return 1;}std::cout<<"PASS Q13 inner PFS/project byte identity prerequisite\n";auto r=themepkg::semantic::validate_static_theme_project(root);if(!r.valid){std::cerr<<"FAIL semantic validation: "<<r.error<<"\n";return 1;}std::cout<<"PASS theme.xml required fields, values and colors\n";std::cout<<"PASS PNG signatures, chunk bounds, CRC32 and IEND\n";std::cout<<"PASS static resource dimensions and icon profiles\n";std::cout<<"PASS ATRAC9 RIFF/WAVE container and codec profile\n";std::cout<<"PNG_FILES="<<r.png_count<<"\nPNG_CHUNKS="<<r.png_chunks_checked<<"\nPNG_BYTES="<<r.png_bytes_checked<<"\nAT9_BYTES="<<r.at9_bytes<<"\nAT9_DATA_CHUNKS="<<r.at9_data_chunks<<"\nRESULT=PASS\n";return 0;}
