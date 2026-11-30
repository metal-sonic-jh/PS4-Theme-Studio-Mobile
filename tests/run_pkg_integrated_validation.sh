#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-${ANDROID_HOME:-}/cotgx_ultimate_ndk/cotgx-ndk/bin/clang++}"
SYS="${SYS:-${ANDROID_HOME:-}/cotgx_ultimate_ndk/cotgx-ndk/sysroot}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_integrated_validation_4_2j}"

if [[ $# -lt 1 ]]; then
  echo "USAGE: $0 <primary-reference.pkg> [additional-reference.pkg ...]" >&2
  exit 2
fi
PRIMARY="$1"
shift
EXTRA_PKGS=("$@")
[[ -f "$PRIMARY" ]] || { echo "ERROR: primary PKG not found: $PRIMARY" >&2; exit 2; }
for pkg in "${EXTRA_PKGS[@]}"; do [[ -f "$pkg" ]] || { echo "ERROR: additional PKG not found: $pkg" >&2; exit 2; }; done
[[ -x "$CXX" ]] || { echo "ERROR: C++ compiler not executable: $CXX" >&2; exit 2; }
mkdir -p "$OUT_DIR"

COMMON=(--target="$TARGET" --sysroot="$SYS" -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie
  -I"$ROOT/app/src/main/cpp/pkg_engine")
SRC="$ROOT/app/src/main/cpp/pkg_engine"
TEST="$ROOT/tests"

build() {
  local name="$1"; shift
  echo "[BUILD] $name"
  "$CXX" "${COMMON[@]}" "$@" -lc++_shared -o "$OUT_DIR/$name"
  chmod 700 "$OUT_DIR/$name"
}

build pkg_container_format_stage4_2j \
  "$SRC/pkg_container_format.cpp" "$TEST/pkg_container_format_selftest.cpp"
build pkg_container_integrity_stage4_2j \
  "$SRC/pkg_container_writer.cpp" "$SRC/pkg_body_writer.cpp" "$SRC/pkg_digest_engine.cpp" \
  "$TEST/pkg_container_integrity_selftest.cpp"
build pkg_sfo_digest_stage4_2j \
  "$SRC/pkg_digest_engine.cpp" "$SRC/pkg_sfo_digest_input.cpp" "$TEST/pkg_sfo_digest_selftest.cpp"
build pkg_ciphertext_stage4_2j \
  "$SRC/pkg_entry_encryption.cpp" "$SRC/pkg_engine_crypto.cpp" "$TEST/pkg_reference_ciphertext_selftest.cpp"
build pkg_header_signature_stage4_2j \
  "$SRC/pkg_digest_engine.cpp" "$SRC/pkg_header_signature.cpp" "$TEST/pkg_header_signature_selftest.cpp"

export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
echo "========== PRIMARY REFERENCE: CONTAINER FORMAT =========="
"$OUT_DIR/pkg_container_format_stage4_2j" "$PRIMARY"
echo "========== PRIMARY REFERENCE: METADATA / BODY / DIGESTS =========="
"$OUT_DIR/pkg_container_integrity_stage4_2j" "$PRIMARY"
echo "========== PRIMARY REFERENCE: SFO / MAJOR-PARAM / CONTENT DIGEST =========="
"$OUT_DIR/pkg_sfo_digest_stage4_2j" "$PRIMARY"
echo "========== PRIMARY REFERENCE: ENCRYPTED ENTRY CIPHERTEXT =========="
"$OUT_DIR/pkg_ciphertext_stage4_2j" "$PRIMARY"
echo "========== PRIMARY REFERENCE: RSA FPKG HEADER REPRODUCTION =========="
"$OUT_DIR/pkg_header_signature_stage4_2j" "$PRIMARY"

for pkg in "${EXTRA_PKGS[@]}"; do
  echo "========== ADDITIONAL REFERENCE: RSA FPKG HEADER REPRODUCTION =========="
  "$OUT_DIR/pkg_header_signature_stage4_2j" "$pkg"
done

echo "INTEGRATED_VALIDATION=PASS"
echo "PRIMARY_REFERENCE=$PRIMARY"
echo "ADDITIONAL_REFERENCES=${#EXTRA_PKGS[@]}"
echo "NOTE: fPKG signature reproduction is not Sony authenticity verification."
echo "NOTE: This validator is read-only; it does not create, modify, or sign PKGs."
