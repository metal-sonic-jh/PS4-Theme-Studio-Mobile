#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_candidate_pipeline_4_2n}"
mkdir -p "$OUT_DIR"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
"$CXX" "${ARGS[@]}" -I"$SRC" \
  "$ROOT/tests/pkg_candidate_pipeline_selftest.cpp" \
  "$SRC/pkg_candidate_pipeline.cpp" \
  "$SRC/pkg_project_source.cpp" \
  "$SRC/theme_semantic_validator.cpp" \
  "$SRC/pkg_project_payloads.cpp" \
  "$SRC/pkg_sfo_digest_input.cpp" \
  "$SRC/pkg_candidate_builder.cpp" \
  "$SRC/pkg_candidate_digest_finalizer.cpp" \
  "$SRC/pkg_header_signature.cpp" \
  "$SRC/pkg_container_writer.cpp" \
  "$SRC/pkg_body_writer.cpp" \
  "$SRC/pkg_body_encryption_integration.cpp" \
  "$SRC/pkg_entry_encryption.cpp" \
  "$SRC/pkg_engine_crypto.cpp" \
  "$SRC/pkg_digest_engine.cpp" \
  -o "$OUT_DIR/pkg_candidate_pipeline_stage4_2n_test"
chmod 700 "$OUT_DIR/pkg_candidate_pipeline_stage4_2n_test"
export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:${SYS:+$SYS/usr/lib:}${LD_LIBRARY_PATH:-}"
"$OUT_DIR/pkg_candidate_pipeline_stage4_2n_test"
