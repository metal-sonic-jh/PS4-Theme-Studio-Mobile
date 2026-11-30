#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CPP="${PKG_ENGINE_DIR:-$ROOT/app/src/main/cpp/pkg_engine}"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
: "${OUTER_PFS:?Set OUTER_PFS to GP4/Metal_sonic_theme_outer.pfs}"
: "${PFSC:?Set PFSC to GP4/Metal_sonic_theme_inner.pfsc}"
: "${INNER_PFS:?Set INNER_PFS to GP4/Metal_sonic_theme_inner.pfs}"
BIN="${TMPDIR:-$HOME}/ps4_theme_q12_pfs_validator"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
"$CXX" "${ARGS[@]}" -I"$CPP" \
  "$ROOT/tests/pfs_real_project_validator_test.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pfs_real_project_validator.cpp" \
  "$CPP/pfs_external_layout.cpp" \
  "$CPP/pfs_external_structs.cpp" \
  "$CPP/pfs_external_crypto_plan.cpp" \
  "$CPP/pfs_external_validate.cpp" \
  "$CPP/pkg_engine_crypto.cpp" \
  -o "$BIN"
chmod 700 "$BIN"
if [[ -n "$SYS" ]]; then
  export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
fi
"$BIN" "$OUTER_PFS" "$PFSC" "$INNER_PFS"
