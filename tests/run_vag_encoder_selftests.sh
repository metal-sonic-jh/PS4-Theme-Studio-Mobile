#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-c++}"
OUT="${TMPDIR:-/tmp}/ps4-theme-studio-vag-tests"
mkdir -p "$OUT"
CPP="$ROOT/app/src/main/cpp"

"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$CPP/vag/include" \
  "$ROOT/tests/vag_encoder/kvag_encoder_selftest.cpp" \
  "$CPP/vag/src/kvag_encoder.cpp" -o "$OUT/kvag_encoder_selftest"
"$OUT/kvag_encoder_selftest"

"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$CPP/vag/include" -I"$CPP/include" -I"$CPP/at9" \
  "$ROOT/tests/vag_encoder/kvag_roundtrip_selftest.cpp" \
  "$CPP/vag/src/kvag_encoder.cpp" "$CPP/src/kvag_decoder.cpp" \
  -o "$OUT/kvag_roundtrip_selftest"
"$OUT/kvag_roundtrip_selftest"

"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$CPP/vag/include" \
  "$ROOT/tests/vag_encoder/vagp_encoder_selftest.cpp" \
  "$CPP/vag/src/vagp_encoder.cpp" -o "$OUT/vagp_encoder_selftest"
"$OUT/vagp_encoder_selftest"

echo "All KVAG music and VAGp navigation self-tests passed."
