#include "pfs_real_project_validator.h"
#include "pfs_external_crypto_plan.h"
#include "pfs_external_layout.h"
#include "pfs_external_validate.h"
#include "pkg_engine_crypto.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace themepkg::pfs { namespace {
std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open input: " + path);
    f.seekg(0, std::ios::end); auto n=f.tellg();
    if (n < 0 || static_cast<uint64_t>(n) > 128ull*1024*1024) throw std::runtime_error("Input size invalid: " + path);
    f.seekg(0); std::vector<uint8_t> b(static_cast<size_t>(n));
    if (!b.empty()) f.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()));
    if (!f || static_cast<size_t>(f.gcount()) != b.size()) throw std::runtime_error("Short read: " + path);
    return b;
}
uint32_t u32(const std::vector<uint8_t>& b,size_t o){ if(o>b.size()||b.size()-o<4) throw std::runtime_error("truncated u32"); return uint32_t(b[o])|uint32_t(b[o+1])<<8|uint32_t(b[o+2])<<16|uint32_t(b[o+3])<<24; }
uint64_t u64(const std::vector<uint8_t>& b,size_t o){ if(o>b.size()||b.size()-o<8) throw std::runtime_error("truncated u64"); uint64_t v=0; for(unsigned i=0;i<8;i++)v|=uint64_t(b[o+i])<<(8*i); return v; }
bool eq(const std::vector<uint8_t>& a,const std::vector<uint8_t>& b){return a==b;}
void validate_pfsc(const std::vector<uint8_t>& pfsc,const std::vector<uint8_t>& inner,uint32_t& count){
    constexpr uint64_t B=0x10000, T=0x400; if(pfsc.size()<2*B || pfsc.size()%B || inner.empty() || inner.size()%B) throw std::runtime_error("PFSC/inner PFS size alignment invalid");
    if(pfsc[0]!='P'||pfsc[1]!='F'||pfsc[2]!='S'||pfsc[3]!='C'||u32(pfsc,4)!=0||u32(pfsc,8)!=6||u32(pfsc,12)!=B||u32(pfsc,16)!=B||u32(pfsc,24)!=T||u64(pfsc,32)!=B||u64(pfsc,40)!=inner.size()||u64(pfsc,0x20)!=B||u64(pfsc,0x28)!=inner.size()) throw std::runtime_error("PFSC header fields mismatch");
    const uint64_t sectors=inner.size()/B; if(sectors+1>106) throw std::runtime_error("PFSC sector table exceeds supported profile");
    uint64_t prev=0; for(uint64_t i=0;i<=sectors;i++){uint64_t off=u64(pfsc,T+i*8); if(off<B||off>pfsc.size()||(i&&off<=prev)) throw std::runtime_error("PFSC offset table is not strictly increasing/in range"); if(i&&off-prev!=B) throw std::runtime_error("PFSC sector is compressed or has unexpected size"); prev=off;}
    if(prev!=pfsc.size()||u64(pfsc,T+(sectors)*8)!=pfsc.size()) throw std::runtime_error("PFSC final offset does not equal EOF");
    if(pfsc.size()!=B+inner.size()) throw std::runtime_error("PFSC logical size differs from inner PFS");
    if(!std::equal(inner.begin(),inner.end(),pfsc.begin()+static_cast<std::ptrdiff_t>(B))) throw std::runtime_error("PFSC payload does not reconstruct the supplied inner PFS");
    if(u64(inner,0)!=1||u64(inner,8)!=20130315||u32(inner,0x20)!=B||u64(inner,0x38)!=inner.size()/B) throw std::runtime_error("Inner PFS superblock fields mismatch");
    count=static_cast<uint32_t>(sectors);
}
void verify_job(const std::vector<uint8_t>& image,const PfsSignatureJob& job,const themepkg::crypto::Key256& key){
    if(job.source_offset>image.size()||job.hash_size>image.size()-job.source_offset||job.signature_offset>image.size()||36>image.size()-job.signature_offset) throw std::runtime_error("PFS HMAC job outside decrypted image");
    std::vector<uint8_t> data(image.begin()+static_cast<std::ptrdiff_t>(job.source_offset),image.begin()+static_cast<std::ptrdiff_t>(job.source_offset+job.hash_size));
    const size_t rel=static_cast<size_t>(job.signature_offset-job.source_offset);
    if(job.kind==PfsSignatureKind::Header){ if(rel>data.size()||36>data.size()-rel) throw std::runtime_error("Header HMAC slot outside hash range"); std::fill(data.begin()+rel,data.begin()+rel+36,0); }
    const auto digest=themepkg::crypto::hmac_sha256(key.data(),key.size(),data.data(),data.size());
    if(!std::equal(digest.begin(),digest.end(),image.begin()+static_cast<std::ptrdiff_t>(job.signature_offset))) throw std::runtime_error("PFS HMAC mismatch at block " + std::to_string(job.block_index));
    if(u32(image,static_cast<size_t>(job.signature_offset)+32)!=job.block_index) throw std::runtime_error("PFS signed block index mismatch");
}
}
RealProjectPfsValidationReport validate_real_theme_pfs_chain(const std::string& outer_path,const std::string& pfsc_path,const std::string& inner_path,const std::string& content_id,const std::string& passcode){
    RealProjectPfsValidationReport r;
    try {
        auto encrypted=read_file(outer_path), expected_pfsc=read_file(pfsc_path), expected_inner=read_file(inner_path);
        r.outer_bytes=encrypted.size(); r.pfsc_bytes=expected_pfsc.size(); r.inner_pfs_bytes=expected_inner.size();
        if(content_id.size()!=36||passcode.size()!=32) throw std::runtime_error("Content ID/passcode length invalid");
        if(encrypted.size()%0x10000 || encrypted.size()<0x10000) throw std::runtime_error("Outer PFS size/alignment invalid");
        auto layout=calculate_outer_pfs_layout(expected_pfsc.size());
        if(layout.total_size!=encrypted.size()) throw std::runtime_error("Outer PFS size does not match PFSC-derived layout");
        std::array<uint8_t,16> seed{}; std::copy(encrypted.begin()+0x370,encrypted.begin()+0x380,seed.begin()); layout.header.seed=seed;
        auto plan=make_pfs_external_crypto_plan(layout);
        auto ekpfs=themepkg::crypto::derive_content_key(content_id,passcode,1);
        auto xts=themepkg::crypto::derive_pfs_xts_keys(ekpfs,seed);
        if(plan.xts_sector_size!=0x1000) throw std::runtime_error("Unexpected XTS sector profile");
        for(const auto& job:plan.xts_sectors){ if(job.byte_offset+0x1000>encrypted.size()) throw std::runtime_error("XTS sector outside outer PFS"); std::vector<uint8_t> sector(encrypted.begin()+static_cast<std::ptrdiff_t>(job.byte_offset),encrypted.begin()+static_cast<std::ptrdiff_t>(job.byte_offset+0x1000)); themepkg::crypto::aes128_xts_crypt_sector(sector,job.sector_index,xts,false); std::copy(sector.begin(),sector.end(),encrypted.begin()+static_cast<std::ptrdiff_t>(job.byte_offset)); }
        r.xts_sectors=static_cast<uint32_t>(plan.xts_sectors.size());
        const auto sign_key=themepkg::crypto::derive_pfs_sign_key(ekpfs,seed);
        for(const auto& job:plan.data_signatures){verify_job(encrypted,job,sign_key);++r.hmac_checks;}
        for(const auto& job:plan.final_signatures){verify_job(encrypted,job,sign_key);++r.hmac_checks;}
        auto normalized=encrypted;
        for(const auto& job:plan.data_signatures) std::fill(normalized.begin()+static_cast<std::ptrdiff_t>(job.signature_offset),normalized.begin()+static_cast<std::ptrdiff_t>(job.signature_offset+32),0);
        for(const auto& job:plan.final_signatures) std::fill(normalized.begin()+static_cast<std::ptrdiff_t>(job.signature_offset),normalized.begin()+static_cast<std::ptrdiff_t>(job.signature_offset+32),0);
        std::fill(normalized.begin()+0x380,normalized.begin()+0x3A4,0);
        // The byte-level structural verifier expects the pre-signature form.
        (void)validate_outer_pfs_image_bytes(normalized,expected_pfsc);
        const uint64_t payload_offset=uint64_t(layout.payload_start_block)*0x10000;
        std::vector<uint8_t> extracted_pfsc(encrypted.begin()+static_cast<std::ptrdiff_t>(payload_offset),encrypted.begin()+static_cast<std::ptrdiff_t>(payload_offset+expected_pfsc.size()));
        if(!eq(extracted_pfsc,expected_pfsc)) throw std::runtime_error("Decrypted outer PFS payload differs byte-for-byte from supplied PFSC");
        validate_pfsc(expected_pfsc,expected_inner,r.pfsc_sectors);
        r.valid=true;
    } catch(const std::exception& e){r.error=e.what();}
    return r;
}
} // namespace themepkg::pfs
