#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-g++}"
ENGINE="$ROOT/app/src/main/cpp/pkg_engine"
PKG="${1:-${PKG_REFERENCE:-}}"
if [[ ! -f "$ENGINE/pkg_digest_engine.cpp" || ! -f "$ENGINE/pkg_sfo_digest_input.cpp" ]]; then
  echo "ERROR: apply the PKG digest-engine and Stage 4.2H source files first." >&2
  exit 2
fi
if [[ -z "$PKG" || ! -f "$PKG" ]]; then
  echo "Usage: $0 <Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg>" >&2
  exit 2
fi
OUT="${OUT:-$ROOT/pkg_sfo_digest_selftest}"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$ENGINE" \
  "$ENGINE/pkg_digest_engine.cpp" \
  "$ENGINE/pkg_sfo_digest_input.cpp" \
  "$ROOT/tests/pkg_sfo_digest_selftest.cpp" \
  -o "$OUT"
"$OUT" "$PKG"
