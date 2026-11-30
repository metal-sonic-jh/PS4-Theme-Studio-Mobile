#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"

OUT="${TMPDIR:-/tmp}/pkg_body_encryption_integration_stage4_2e_test"

ARGS=(
  -std=c++17
  -O2
  -Wall
  -Wextra
  -Werror
  -fPIE
  -pie
)

if [[ -n "$SYS" ]]; then
  ARGS+=(--target="$TARGET" --sysroot="$SYS")
fi

SRC="$ROOT/app/src/main/cpp/pkg_engine"

ARGS+=(
  -I"$SRC"
  "$SRC/pkg_engine_crypto.cpp"
  "$SRC/pkg_container_writer.cpp"
  "$SRC/pkg_body_writer.cpp"
  "$SRC/pkg_entry_encryption.cpp"
  "$SRC/pkg_body_encryption_integration.cpp"
  "$ROOT/tests/pkg_body_encryption_integration_selftest.cpp"
  -o "$OUT"
)

echo "[BUILD] pkg_body_encryption_integration"
"$CXX" "${ARGS[@]}"

echo "[RUN] pkg_body_encryption_integration"
"$OUT"
