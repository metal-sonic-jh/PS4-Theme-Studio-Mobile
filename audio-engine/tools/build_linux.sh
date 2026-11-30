#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/build-host"
g++ -O2 -std=c++17 -pthread \
  -I"$ROOT/include" -I"$ROOT/at9" \
  "$ROOT/tools/kvag_to_at9.cpp" "$ROOT/src/kvag_decoder.cpp" \
  "$ROOT/at9/at9_encoder.cpp" "$ROOT/at9/at9_snd0.cpp" "$ROOT/at9/at9_tables.cpp" \
  -o "$ROOT/build-host/kvag_to_at9"
echo "Built: $ROOT/build-host/kvag_to_at9"
