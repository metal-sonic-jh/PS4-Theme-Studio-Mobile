#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
THEME_ROOT="${THEME_ROOT:-}"
if [[ -z "$THEME_ROOT" || ! -d "$THEME_ROOT" ]]; then
  echo "ERROR: THEME_ROOT must point to an existing static-theme project." >&2
  exit 2
fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie -I"$SRC")
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
BIN="$HOME/pkg_candidate_real_project_pipeline_test"
"$CXX" "${ARGS[@]}" \
  "$ROOT/tests/pkg_candidate_q22_real_project_sfo_gate_selftest.cpp" \
  "$SRC/pkg_candidate_pipeline.cpp" \
  "$SRC/pkg_project_payloads.cpp" \
  "$SRC/pkg_candidate_builder.cpp" \
  "$SRC/pkg_candidate_digest_finalizer.cpp" \
  "$SRC/pkg_header_signature.cpp" \
  "$SRC/pkg_container_writer.cpp" \
  "$SRC/pkg_body_writer.cpp" \
  "$SRC/pkg_body_encryption_integration.cpp" \
  "$SRC/pkg_entry_encryption.cpp" \
  "$SRC/pkg_engine_crypto.cpp" \
  "$SRC/pkg_digest_engine.cpp" \
  "$SRC/pkg_sfo_digest_input.cpp" \
  "$SRC/pkg_project_source.cpp" \
  "$SRC/theme_semantic_validator.cpp" \
  -o "$BIN"
chmod 700 "$BIN"
if [[ -n "$SYS" ]]; then
  export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
fi
"$BIN" "$THEME_ROOT"
