#include "kvag_encoder.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

static uint32_t le32(const std::vector<uint8_t>& b, size_t p) {
    return uint32_t(b[p]) | (uint32_t(b[p+1]) << 8) | (uint32_t(b[p+2]) << 16) | (uint32_t(b[p+3]) << 24);
}
int main() {
    themevag::Pcm16 pcm; pcm.sample_rate = 44100; pcm.channels = 2;
    for (int i = 0; i < 4410; ++i) {
        const int16_t s = static_cast<int16_t>((i % 200) * 250 - 25000);
        pcm.samples.push_back(s); pcm.samples.push_back(static_cast<int16_t>(-s));
    }
    std::vector<uint8_t> out; std::string error;
    assert(themevag::encode_kvag_ima_ssi(pcm, 44100, 2, out, error));
    assert(out.size() == 14 + 4410);
    assert(out[0] == 'K' && out[1] == 'V' && out[2] == 'A' && out[3] == 'G');
    assert(le32(out, 4) == 4410 && le32(out, 8) == 44100);
    assert(out[12] == 1 && out[13] == 0);
    themevag::Pcm16 mono; mono.sample_rate = 44100; mono.channels = 1;
    mono.samples.assign(4411, 1234);
    assert(themevag::encode_kvag_ima_ssi(mono, 48000, 2, out, error));
    assert(out[0] == 'K' && out[12] == 1);
    assert(le32(out, 8) == 48000);
    assert(out.size() == 14 + 4801);
    std::cout << "KVAG encoder self-test: PASS\n";
}
