#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-g++}"
OUT="${TMPDIR:-/tmp}/pkg_container_integrity_stage4_2g_test"
PKG="${1:-}"

"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$ROOT/app/src/main/cpp/pkg_engine" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_container_writer.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_writer.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp" \
  "$ROOT/tests/pkg_container_integrity_selftest.cpp" \
  -o "$OUT"

if [[ -n "$PKG" ]]; then
  exec "$OUT" "$PKG"
fi
printf 'Usage: %s <Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg>\n' "$OUT" >&2
exit 2
