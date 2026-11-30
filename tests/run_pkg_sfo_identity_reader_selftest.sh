#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE="$ROOT/app/src/main/cpp/pkg_engine"
CXX="${CXX:-g++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
DEFAULT_TMP="${TMPDIR:-${HOME:-/data/local/tmp}}"
OUT="${OUT:-$DEFAULT_TMP/pkg_sfo_identity_reader_selftest}"

if ! command -v "$CXX" >/dev/null 2>&1 && [[ ! -x "$CXX" ]]; then
  echo "ERROR: compiler not found: $CXX" >&2
  exit 2
fi

ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -I"$ENGINE")
LIBS=()
if [[ -n "$SYS" ]]; then
  if [[ ! -d "$SYS/usr/include/c++/v1" || ! -f "$SYS/usr/include/c++/v1/cstddef" ]]; then
    echo "ERROR: libc++ headers not found at $SYS/usr/include/c++/v1" >&2
    exit 2
  fi
  # The AndroidIDE COTG Clang distribution keeps its driver libraries in NDK/lib
  # and its libc++ headers in sysroot/usr/include/c++/v1. Set both explicitly.
  COMPILER_LIB="$(dirname "$CXX")/../lib"
  export LD_LIBRARY_PATH="$COMPILER_LIB:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
  ARGS+=(--target="$TARGET" --sysroot="$SYS" -stdlib=libc++
         -isystem "$SYS/usr/include/c++/v1" -fPIE -pie)
  LIBS+=(-lc++_shared)
fi

mkdir -p "$(dirname "$OUT")"
"$CXX" "${ARGS[@]}" \
  "$ENGINE/pkg_sfo_digest_input.cpp" \
  "$ENGINE/pkg_digest_engine.cpp" \
  "$ROOT/tests/pkg_sfo_identity_reader_selftest.cpp" \
  "${LIBS[@]}" -o "$OUT"
chmod 700 "$OUT"
"$OUT"
