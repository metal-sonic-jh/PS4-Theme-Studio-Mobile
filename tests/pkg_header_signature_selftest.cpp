#include "pkg_header_signature.h"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
using Bytes=std::vector<uint8_t>;
static Bytes read_file(const char* p){std::ifstream f(p,std::ios::binary);if(!f)return {};return Bytes(std::istreambuf_iterator<char>(f),{});}
static bool check(bool v,const std::string& s){std::cout<<(v?"PASS: ":"FAIL: ")<<s<<'\n';return v;}
int main(int argc,char**argv){if(argc<2){std::cerr<<"USAGE: pkg_header_signature_selftest <reference.pkg> [other.pkg ...]\n";return 2;}bool ok=true;Bytes first;
for(int i=1;i<argc;i++){Bytes b=read_file(argv[i]);if(i==1)first=b;auto r=ps4theme::pkg::verify_pkg_header_signature_reproduction(b.data(),b.size());const std::string label="LibOrbisPkg deterministic header signature reproduces byte-for-byte: "+std::string(argv[i]);ok &= check(r.structure_valid&&r.header_digest_matches&&r.signature_reproduced,label);if(!r.structure_valid)std::cout<<"DETAIL="<<r.error<<'\n';}
if(first.size()>=0x1100){Bytes h=first;h[0x30]^=1;auto rh=ps4theme::pkg::verify_pkg_header_signature_reproduction(h.data(),h.size());ok &= check(rh.structure_valid&&!rh.header_digest_matches&&!rh.signature_reproduced,"header mutation invalidates digest and deterministic signature");Bytes d=first;d[0xFE0]^=1;auto rd=ps4theme::pkg::verify_pkg_header_signature_reproduction(d.data(),d.size());ok &= check(rd.structure_valid&&!rd.header_digest_matches&&!rd.signature_reproduced,"stored header-digest mutation is detected");Bytes s=first;s[0x1000]^=1;auto rs=ps4theme::pkg::verify_pkg_header_signature_reproduction(s.data(),s.size());ok &= check(rs.structure_valid&&rs.header_digest_matches&&!rs.signature_reproduced,"signature-byte mutation is detected");auto short_r=ps4theme::pkg::verify_pkg_header_signature_reproduction(first.data(),0x10FF);ok &= check(!short_r.structure_valid,"truncated PKG header/signature range is rejected");}
std::cout<<"NOTE: deterministic fPKG signature reproduction is not Sony authenticity verification.\nRESULT="<<(ok?"PASS":"FAIL")<<'\n';return ok?0:1;}
