#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/pkg_body_writer_stage4_2c_test"
CXX="${CXX:-g++}"

"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$ROOT/app/src/main/cpp/pkg_engine" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_container_writer.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_writer.cpp" \
  "$ROOT/tests/pkg_body_writer_selftest.cpp" \
  -o "$OUT"

if [[ $# -gt 0 ]]; then
  exec "$OUT" "$1"
fi
exec "$OUT"
