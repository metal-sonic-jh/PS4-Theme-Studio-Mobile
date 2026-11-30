#include "at9.h"
#include "kvag_decoder.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

static std::vector<uint8_t> read_all(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open input: " + path);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
static void write_all(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) throw std::runtime_error("cannot open output: " + path);
    f.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!f) throw std::runtime_error("failed writing output: " + path);
}
int main(int argc, char** argv) {
    if (argc < 3 || argc > 5) {
        std::cerr << "Usage: kvag_to_at9 input.vag output.at9 [bitrate_kbps=144] [loop=0|1]\n";
        return 2;
    }
    try {
        const auto raw = read_all(argv[1]);
        at9::Audio decoded;
        std::string error;
        if (!themeaudio::decode_kvag(raw, decoded, error)) throw std::runtime_error(error);
        at9::Options options;
        options.bitrate_kbps = argc >= 4 ? std::stoi(argv[3]) : 144;
        options.loop = argc >= 5 ? (std::string(argv[4]) == "1") : true;
        options.duration_sec = 0;
        options.normalize = false;
        options.fade_in = 0;
        options.fade_out = 0;
        options.true_peak_db = -2.0;
        const auto result = at9::make_snd0(decoded, options);
        write_all(argv[2], result.at9);
        std::cout << "KVAG " << decoded.rate << " Hz / " << decoded.channels << " ch -> ATRAC9 "
                  << result.seconds << " s / " << options.bitrate_kbps << " kbps / "
                  << result.at9.size() << " bytes\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    }
}
