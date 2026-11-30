#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_header_signature_finalize_4_2m}"
if [[ $# -ne 1 ]]; then
  echo "USAGE: $0 <reference.pkg>" >&2
  exit 2
fi
[[ -f "$1" ]] || { echo "ERROR: reference PKG not found: $1" >&2; exit 2; }
mkdir -p "$OUT_DIR"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target=aarch64-unknown-linux-android24 --sysroot="$SYS"); fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
"$CXX" "${ARGS[@]}" -I"$SRC" \
  "$SRC/pkg_digest_engine.cpp" "$SRC/pkg_header_signature.cpp" \
  "$ROOT/tests/pkg_header_signature_finalize_selftest.cpp" \
  -o "$OUT_DIR/pkg_header_signature_finalize_stage4_2m_test"
chmod 700 "$OUT_DIR/pkg_header_signature_finalize_stage4_2m_test"
"$OUT_DIR/pkg_header_signature_finalize_stage4_2m_test" "$1"
