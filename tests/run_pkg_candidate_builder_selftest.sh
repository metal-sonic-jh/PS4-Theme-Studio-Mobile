#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_candidate_builder_4_2k}"
mkdir -p "$OUT_DIR"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then
  ARGS+=(--target=aarch64-unknown-linux-android24 --sysroot="$SYS")
fi
ARGS+=(
  -I"$ROOT/app/src/main/cpp/pkg_engine"
  "$ROOT/tests/pkg_candidate_builder_selftest.cpp"
  "$ROOT/tests/../app/src/main/cpp/pkg_engine/pkg_candidate_builder.cpp"
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_container_writer.cpp"
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_writer.cpp"
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_encryption_integration.cpp"
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_entry_encryption.cpp"
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp"
  -o "$OUT_DIR/pkg_candidate_builder_stage4_2k_test"
)
echo "[BUILD] pkg_candidate_builder_stage4_2k"
"$CXX" "${ARGS[@]}"
echo "[RUN] pkg_candidate_builder_stage4_2k"
"$OUT_DIR/pkg_candidate_builder_stage4_2k_test"
