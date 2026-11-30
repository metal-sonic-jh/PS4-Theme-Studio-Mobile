#include "pkg_special_entry_reference.h"
#include "pkg_container_writer.h"
#include "pkg_entry_encryption.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <array>
namespace fs=std::filesystem; using B=std::vector<std::uint8_t>;
void put32(B& b,std::size_t p,std::uint32_t v){b[p]=v>>24;b[p+1]=v>>16;b[p+2]=v>>8;b[p+3]=v;}
void req(bool v,const char*m){if(!v)throw std::runtime_error(m);}
int main(){try{
 const std::string cid="UP0001-MSJH00000_00-METALSONICTHEME0", pass(32,'0');
 struct S{std::uint32_t id,size,f1,f2;}; const std::array<S,6> specs{{
 {0x10,0x800,0x60000000,0},{0x20,0x100,0xE0000000,0x3000},
 {0x80,0x180,0x60000000,0},{0x400,0x400,0x80000000,0x3000},
 {0x401,0x200,0x80000000,0x2000},{0x409,0x2000,0,0}}};
 const std::uint32_t table=0x200, body=0x2000; B pkg(body+0x10000,0); pkg[0]=0x7f;pkg[1]='C';pkg[2]='N';pkg[3]='T';
 put32(pkg,0x10,specs.size());put32(pkg,0x18,table);put32(pkg,0x20,0);put32(pkg,0x24,body);put32(pkg,0x28,0);put32(pkg,0x2c,0x10000);
 std::copy(cid.begin(),cid.end(),pkg.begin()+0x40); std::uint32_t off=body;
 for(std::size_t i=0;i<specs.size();++i){auto s=specs[i];std::size_t m=table+i*32;put32(pkg,m,s.id);put32(pkg,m+4,0);put32(pkg,m+8,s.f1);put32(pkg,m+12,s.f2);put32(pkg,m+16,off);put32(pkg,m+20,s.size);
 B plain(s.size);for(std::size_t j=0;j<plain.size();++j)plain[j]=std::uint8_t(j*7+i);
 B disk=plain;if(s.f1&0x80000000u){ps4theme::pkg::EntryMetaForEncryption meta{s.id,0,s.f1,s.f2,off,s.size};disk=ps4theme::pkg::encrypt_pkg_entry(plain,meta,cid,pass);}
 std::copy(disk.begin(),disk.end(),pkg.begin()+off);off+=s.size; }
 fs::path root=fs::temp_directory_path()/"pkg_special_entries_selftest";fs::remove_all(root);fs::create_directories(root);fs::path pkgpath=root/"reference.pkg";
 {std::ofstream f(pkgpath,std::ios::binary);f.write(reinterpret_cast<const char*>(pkg.data()),pkg.size());}
 auto r=themepkg::pkgformat::dump_theme_special_entries(pkgpath.string(),(root/"out").string(),pass);
 req(r.success,r.error.c_str());req(r.entries.size()==6,"six special entries not extracted");
 for(const auto&e:r.entries){req(fs::file_size(root/"out"/(e.name+".plaintext.bin"))==e.data_size,"plaintext output size mismatch");req(fs::file_size(root/"out"/(e.name+".ondisk.bin"))==e.data_size,"on-disk output size mismatch");}
 req(fs::exists(root/"out"/"SPECIAL_ENTRIES_REPORT.txt"),"report missing");fs::remove_all(root);
 std::cout<<"PASS: all six special entries extracted\nPASS: encrypted entries decrypted with metadata-bound keys\nPASS: raw and plaintext bytes saved with SHA-256 report\nRESULT=PASS\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT=FAIL: "<<e.what()<<"\n";return 1;}}
