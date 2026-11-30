#include "kvag_encoder.h"
#include "kvag_decoder.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>
int main() {
    themevag::Pcm16 input; input.sample_rate = 44100; input.channels = 2;
    for (int i = 0; i < 4410; ++i) {
        const double phase = 6.283185307179586 * 440.0 * i / 44100.0;
        const int16_t sample = static_cast<int16_t>(std::sin(phase) * 12000.0);
        input.samples.push_back(sample); input.samples.push_back(sample);
    }
    std::vector<uint8_t> bytes; std::string error;
    assert(themevag::encode_kvag_ima_ssi(input, 44100, 2, bytes, error));
    at9::Audio decoded;
    assert(themeaudio::decode_kvag(bytes, decoded, error));
    assert(decoded.rate == 44100 && decoded.channels == 2);
    assert(decoded.pcm.size() == input.samples.size());
    double mse = 0;
    for (size_t i = 0; i < input.samples.size(); ++i) {
        const double original = input.samples[i] / 32768.0;
        const double diff = original - decoded.pcm[i]; mse += diff * diff;
    }
    mse /= input.samples.size();
    assert(std::isfinite(mse) && mse < 0.02);
    std::cout << "KVAG encode/decode roundtrip: PASS (MSE=" << mse << ")\n";
}
