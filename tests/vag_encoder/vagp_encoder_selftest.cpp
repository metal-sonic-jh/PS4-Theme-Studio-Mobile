#include "vagp_encoder.h"
#include "hevag_coefficients.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
constexpr int kRate = 48000;
constexpr size_t kHeaderBytes = 48;
constexpr size_t kFrameBytes = 16;
constexpr size_t kStereoPairBytes = 32;
constexpr size_t kLeadingFrames = 1;
constexpr size_t kTerminalFrames = 1;

uint32_t read_be32(const std::vector<uint8_t>& bytes, size_t offset) {
    return (static_cast<uint32_t>(bytes[offset]) << 24)
            | (static_cast<uint32_t>(bytes[offset + 1]) << 16)
            | (static_cast<uint32_t>(bytes[offset + 2]) << 8)
            | static_cast<uint32_t>(bytes[offset + 3]);
}

int clamp16(long value) {
    return static_cast<int>(std::max(-32768L, std::min(32767L, value)));
}

float coefficient(int predictor, int tap) {
    return static_cast<float>(themevag::hevag_detail::kHevagCoefficients[predictor][tap]) / 8192.0f;
}

const uint8_t* get_frame(const std::vector<uint8_t>& encoded, size_t frame, size_t channel) {
    return encoded.data() + kHeaderBytes + frame * kStereoPairBytes + channel * kFrameBytes;
}

bool decode_channel_and_check(const themevag::Pcm16& input,
                              const std::vector<uint8_t>& encoded,
                              size_t channel,
                              size_t audioBlocks,
                              long double& mse_out) {
    const size_t inputFrames = input.samples.size() / static_cast<size_t>(input.channels);
    std::array<float, 4> history{{0, 0, 0, 0}};
    long double errorSum = 0.0L;
    size_t compared = 0;
    for (size_t block = 0; block < audioBlocks; ++block) {
        const uint8_t* frame = get_frame(encoded, kLeadingFrames + block, channel);
        const int predictor = (frame[0] >> 4) | (frame[1] & 0xf0);
        const int shift = frame[0] & 0x0f;
        const int flag = frame[1] & 0x0f;
        const int expectedFlag = (block + 1u == audioBlocks) ? 1 : 0;
        if (predictor > 127 || shift > 12 || flag != expectedFlag) {
            std::fprintf(stderr, "Invalid HEVAG predictor/shift/flag on channel %zu.\n", channel);
            return false;
        }
        for (size_t i = 0; i < 28u; ++i) {
            const uint8_t packed = frame[2u + i / 2u];
            int nibble = (i & 1u) ? (packed >> 4) : (packed & 0x0f);
            if (nibble >= 8) nibble -= 16;
            const float excitation = static_cast<float>(nibble * (1 << (12 - shift)));
            const float decoded = excitation
                    + history[0] * coefficient(predictor, 0)
                    + history[1] * coefficient(predictor, 1)
                    + history[2] * coefficient(predictor, 2)
                    + history[3] * coefficient(predictor, 3);
            history[3] = history[2];
            history[2] = history[1];
            history[1] = history[0];
            history[0] = decoded;

            const size_t sampleIndex = block * 28u + i;
            if (sampleIndex < inputFrames) {
                const int expected = input.samples[sampleIndex * static_cast<size_t>(input.channels)
                        + (input.channels == 1 ? 0u : channel)];
                const int actual = clamp16(std::lrint(decoded));
                const long double delta = static_cast<long double>(expected - actual);
                errorSum += delta * delta;
                ++compared;
            }
        }
    }
    if (compared == 0) return false;
    mse_out = errorSum / static_cast<long double>(compared);
    return true;
}

bool validate_reference_layout(const std::vector<uint8_t>& encoded,
                               const themevag::Pcm16& input,
                               long double& mseLeft,
                               long double& mseRight) {
    if (encoded.size() < kHeaderBytes + 3u * kStereoPairBytes
            || std::memcmp(encoded.data(), "VAGp", 4) != 0) {
        std::fprintf(stderr, "VAGp signature/header missing.\n");
        return false;
    }
    if (read_be32(encoded, 4) != 0x00020001u
            || read_be32(encoded, 12) != encoded.size() - kHeaderBytes
            || read_be32(encoded, 16) != static_cast<uint32_t>(kRate)
            || read_be32(encoded, 28) != 0x00000200u
            || encoded[30] != 2u || encoded[31] != 0u
            || ((encoded.size() - kHeaderBytes) % kStereoPairBytes) != 0u) {
        std::fprintf(stderr, "VAGp v2.1 stereo header/interleave values are invalid.\n");
        return false;
    }

    const size_t inputFrames = input.samples.size() / static_cast<size_t>(input.channels);
    const size_t audioBlocks = (inputFrames + 27u) / 28u;
    const size_t framesPerChannel = kLeadingFrames + audioBlocks + kTerminalFrames;
    const size_t expectedBytes = kHeaderBytes + framesPerChannel * kStereoPairBytes;
    if (encoded.size() != expectedBytes) {
        std::fprintf(stderr, "VAGp stereo frame count does not match the input.\n");
        return false;
    }

    for (size_t channel = 0; channel < 2u; ++channel) {
        const uint8_t* leading = get_frame(encoded, 0, channel);
        if (std::any_of(leading, leading + kFrameBytes,
                        [](uint8_t value) { return value != 0u; })) {
            std::fprintf(stderr, "Expected one leading zero frame on channel %zu.\n", channel);
            return false;
        }
        const uint8_t* terminal = get_frame(encoded, framesPerChannel - 1u, channel);
        if (terminal[0] != 0x00 || terminal[1] != 0x07
                || std::any_of(terminal + 2, terminal + kFrameBytes,
                        [](uint8_t value) { return value != 0x77; })) {
            std::fprintf(stderr, "Flag-7 terminal frame does not match Slime Rancher reference.\n");
            return false;
        }
    }

    if (!decode_channel_and_check(input, encoded, 0u, audioBlocks, mseLeft)) return false;
    if (!decode_channel_and_check(input, encoded, 1u, audioBlocks, mseRight)) return false;
    return true;
}
} // namespace

int main() {
    themevag::Pcm16 input;
    input.sample_rate = kRate;
    input.channels = 2;
    const size_t inputFrames = static_cast<size_t>(kRate) * 2u;
    input.samples.resize(inputFrames * 2u);
    for (size_t i = 0; i < inputFrames; ++i) {
        const long double t = static_cast<long double>(i) / kRate;
        const long double left = 18000.0L * std::sin(2.0L * 3.14159265358979323846L * 440.0L * t)
                + 5000.0L * std::sin(2.0L * 3.14159265358979323846L * 880.0L * t);
        const long double right = 15000.0L * std::sin(2.0L * 3.14159265358979323846L * 660.0L * t)
                + 3500.0L * std::sin(2.0L * 3.14159265358979323846L * 1320.0L * t);
        input.samples[i * 2u] = static_cast<int16_t>(std::lround(left));
        input.samples[i * 2u + 1u] = static_cast<int16_t>(std::lround(right));
    }

    std::vector<uint8_t> encoded;
    std::string error;
    if (!themevag::encode_vagp_hevag(input, kRate, "se_cursor", encoded, error)) {
        std::fprintf(stderr, "VAGp/HEVAG encode failed: %s\n", error.c_str());
        return 1;
    }

    long double mseLeft = 0.0L;
    long double mseRight = 0.0L;
    if (!validate_reference_layout(encoded, input, mseLeft, mseRight)) return 2;
    if (mseLeft > 100000.0L || mseRight > 100000.0L) {
        std::fprintf(stderr, "HEVAG decoded MSE too high: L=%Lf R=%Lf\n", mseLeft, mseRight);
        return 3;
    }
    if (std::memcmp(encoded.data() + 32u, "se_cursor", 9u) != 0) {
        std::fprintf(stderr, "VAGp sound name field was not written.\n");
        return 4;
    }

    // A mono MP3 must become dual-mono VAGp stereo, matching the theme references.
    themevag::Pcm16 mono;
    mono.sample_rate = kRate;
    mono.channels = 1;
    mono.samples.assign(1001u, 1234);
    std::vector<uint8_t> dualMono;
    if (!themevag::encode_vagp_hevag(mono, kRate, "mono_test", dualMono, error)) return 5;
    const size_t monoFramesPerChannel = 1u + (mono.samples.size() + 27u) / 28u + 1u;
    for (size_t frame = 0; frame < monoFramesPerChannel; ++frame) {
        if (std::memcmp(get_frame(dualMono, frame, 0u), get_frame(dualMono, frame, 1u), kFrameBytes) != 0) {
            std::fprintf(stderr, "Mono MP3 was not duplicated into dual-mono VAGp.\n");
            return 6;
        }
    }

    themevag::Pcm16 invalid = input;
    invalid.sample_rate = 7000;
    if (themevag::encode_vagp_hevag(invalid, kRate, "invalid", encoded, error)) {
        std::fprintf(stderr, "HEVAG accepted an invalid input sample rate.\n");
        return 7;
    }
    invalid = input;
    invalid.samples.resize(static_cast<size_t>(kRate) * 31u * 2u);
    if (themevag::encode_vagp_hevag(invalid, kRate, "too-long", encoded, error)) {
        std::fprintf(stderr, "HEVAG accepted navigation audio longer than 30 seconds.\n");
        return 8;
    }

    std::printf("VAGp v2.1 HEVAG stereo/interleave/reference layout: PASS (MSE L=%Lf R=%Lf)\n",
            mseLeft, mseRight);
    return 0;
}
