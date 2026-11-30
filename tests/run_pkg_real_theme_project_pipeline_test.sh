#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-g++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT_DIR="${OUT_DIR:-${TMPDIR:-${HOME:-/data/local/tmp}}/pkg_real_theme_project_q27}"
THEME_ROOT="${THEME_ROOT:-}"
OUTER_PFS="${OUTER_PFS:-}"
OUTPUT_PKG="${OUTPUT_PKG:-$THEME_ROOT/GP4/REAL_PROJECT_DEBUG_CANDIDATE.pkg}"
if [[ -z "$THEME_ROOT" || -z "$OUTER_PFS" ]]; then
  echo "Set THEME_ROOT and OUTER_PFS to the real project and outer PFS paths." >&2
  exit 2
fi

ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
LIBS=()
if [[ -n "$SYS" ]]; then
  if [[ ! -f "$SYS/usr/include/c++/v1/cstddef" ]]; then
    echo "ERROR: libc++ cstddef not found at $SYS/usr/include/c++/v1/cstddef" >&2
    exit 2
  fi
  COMPILER_LIB="$(dirname "$CXX")/../lib"
  export LD_LIBRARY_PATH="$COMPILER_LIB:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
  ARGS+=(--target="$TARGET" --sysroot="$SYS" -stdlib=libc++
         -isystem "$SYS/usr/include/c++/v1")
  LIBS+=(-lc++_shared)
fi

mkdir -p "$OUT_DIR"
SRC="$ROOT/app/src/main/cpp/pkg_engine"
"$CXX" "${ARGS[@]}" -I"$SRC" \
  "$ROOT/tests/pkg_real_theme_project_pipeline_test.cpp" \
  "$SRC/pkg_real_theme_project_pipeline.cpp" \
  "$SRC/pkg_project_payloads.cpp" "$SRC/pkg_project_source.cpp" "$SRC/theme_semantic_validator.cpp" "$SRC/pkg_sfo_digest_input.cpp" \
  "$SRC/pkg_special_candidate_pipeline.cpp" "$SRC/pkg_special_candidate_integration.cpp" \
  "$SRC/pkg_special_entries_assembler.cpp" "$SRC/pkg_special_entry_generator.cpp" \
  "$SRC/pkg_license_dat_generator.cpp" "$SRC/pkg_license_info_generator.cpp" \
  "$SRC/pkg_psreserved_dat_generator.cpp" "$SRC/pkg_candidate_pipeline.cpp" \
  "$SRC/pkg_candidate_builder.cpp" "$SRC/pkg_candidate_digest_finalizer.cpp" \
  "$SRC/pkg_header_signature.cpp" "$SRC/pkg_container_writer.cpp" "$SRC/pkg_body_writer.cpp" \
  "$SRC/pkg_body_encryption_integration.cpp" "$SRC/pkg_entry_encryption.cpp" \
  "$SRC/pkg_engine_crypto.cpp" "$SRC/pkg_digest_engine.cpp" \
  "${LIBS[@]}" -o "$OUT_DIR/pkg_real_theme_project_pipeline_test"
chmod 700 "$OUT_DIR/pkg_real_theme_project_pipeline_test"
"$OUT_DIR/pkg_real_theme_project_pipeline_test" "$THEME_ROOT" "$OUTER_PFS" "$OUTPUT_PKG"
