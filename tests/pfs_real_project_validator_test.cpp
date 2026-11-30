#include "pfs_real_project_validator.h"
#include <cstdlib>
#include <iostream>
int main(int argc,char**argv){
 if(argc!=4){std::cerr<<"usage: test <outer.pfs> <inner.pfsc> <inner.pfs>\n";return 2;}
 auto r=themepkg::pfs::validate_real_theme_pfs_chain(argv[1],argv[2],argv[3],"UP0001-MSJH00000_00-METALSONICTHEME0",std::string(32,'0'));
 if(!r.valid){std::cerr<<"FAIL "<<r.error<<"\n";return 1;}
 std::cout<<"PASS outer PFS AES-XTS decryption\nPASS independent HMAC verification\nPASS outer PFS byte structure and block references\nPASS embedded PFSC matches reference byte-for-byte\nPASS PFSC offset table and sector layout\nPASS inner PFS matches PFSC reconstruction\nPASS inner PFS superblock\nHMAC_CHECKS="<<r.hmac_checks<<"\nXTS_SECTORS="<<r.xts_sectors<<"\nPFSC_SECTORS="<<r.pfsc_sectors<<"\nOUTER_BYTES="<<r.outer_bytes<<"\nPFSC_BYTES="<<r.pfsc_bytes<<"\nINNER_PFS_BYTES="<<r.inner_pfs_bytes<<"\nRESULT=PASS\n";
 return 0;
}
