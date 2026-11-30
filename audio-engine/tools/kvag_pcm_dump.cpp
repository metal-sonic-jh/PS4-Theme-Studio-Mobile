#include "kvag_decoder.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <vector>
#include <cmath>
int main(int argc, char** argv) {
  if (argc != 3) return 2;
  std::ifstream in(argv[1], std::ios::binary);
  if (!in) return 3;
  std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  at9::Audio a; std::string e;
  if (!themeaudio::decode_kvag(bytes,a,e)) { std::cerr << e << "\n"; return 1; }
  std::ofstream out(argv[2], std::ios::binary);
  for (float f : a.pcm) {
    int v = static_cast<int>(std::lround(f * 32768.0f));
    if (v < -32768) v = -32768; if (v > 32767) v = 32767;
    const uint16_t u = static_cast<uint16_t>(static_cast<int16_t>(v));
    char b[2] = {static_cast<char>(u & 255), static_cast<char>(u >> 8)};
    out.write(b,2);
  }
}
