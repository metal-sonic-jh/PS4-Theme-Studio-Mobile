#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CPP="${PKG_ENGINE_DIR:-$ROOT/app/src/main/cpp/pkg_engine}"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
: "${INNER_PFS:?Set INNER_PFS to GP4/Metal_sonic_theme_inner.pfs}"
: "${THEME_ROOT:?Set THEME_ROOT to the extracted project root}"
BIN="$HOME/ps4_theme_q13_inner_pfs_validator"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/"); fi
"$CXX" "${ARGS[@]}" -I"$CPP" \
  "$ROOT/tests/pfs_inner_theme_validator_test.cpp" \
  "$CPP/pfs_inner_theme_validator.cpp" \
  "$CPP/theme_semantic_validator.cpp" \
  -lc++_shared -o "$BIN"
chmod 700 "$BIN"
if [[ -n "$SYS" ]]; then export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"; fi
"$BIN" "$INNER_PFS" "$THEME_ROOT"
