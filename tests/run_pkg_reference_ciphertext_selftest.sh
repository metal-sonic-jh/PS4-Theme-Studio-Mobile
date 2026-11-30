#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-c++}"
PKG="${1:-}"
if [[ -z "$PKG" ]]; then
  echo "Usage: $0 <Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg>" >&2
  exit 2
fi
OUT="${TMPDIR:-/tmp}/pkg_reference_ciphertext_selftest"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$ROOT/app/src/main/cpp/pkg_engine" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_entry_encryption.cpp" \
  "$ROOT/tests/pkg_reference_ciphertext_selftest.cpp" \
  -o "$OUT"
"$OUT" "$PKG"
