#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-c++}"
OUT_DIR="${OUT_DIR:-${TMPDIR:-/tmp}/psreserved_dat_q7_test}"
read -r -a EXTRA_CXXFLAGS <<< "${CXXFLAGS:-}"
mkdir -p "$OUT_DIR"
"$CXX" "${EXTRA_CXXFLAGS[@]}" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$ROOT/app/src/main/cpp/pkg_engine" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_psreserved_dat_generator.cpp" \
  "$ROOT/tests/pkg_psreserved_dat_generator_selftest.cpp" \
  -o "$OUT_DIR/pkg_psreserved_dat_generator_selftest"
if [[ -n "${PS4_THEME_SPECIAL_DIR:-}" ]]; then
  "$OUT_DIR/pkg_psreserved_dat_generator_selftest" "$PS4_THEME_SPECIAL_DIR/PSRESERVED_DAT.plaintext.bin"
else
  "$OUT_DIR/pkg_psreserved_dat_generator_selftest"
fi
