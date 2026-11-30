#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# Accept an explicit NDK first, then standard Android SDK side-by-side NDKs,
# AndroidIDE's bundled NDK, and the older COTGX layout.
NDK="${NDK:-${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}}"
if [[ -z "$NDK" || ! -d "$NDK" ]]; then
  NDK=""
  for candidate in \
      "${ANDROID_HOME:-}"/ndk/* \
      "${ANDROID_SDK_ROOT:-}"/ndk/* \
      "${HOME:-}"/android-sdk/ndk/* \
      "${ANDROID_HOME:-}"/ndk-bundle \
      "${ANDROID_HOME:-}"/cotgx_ultimate_ndk/cotgx-ndk; do
    if [[ -d "$candidate" ]]; then NDK="$candidate"; fi
  done
fi
if [[ -z "$NDK" || ! -d "$NDK" ]]; then
  echo "ERROR: No se encontró el NDK. Define NDK=/ruta/al/NDK o ANDROID_NDK_HOME." >&2
  exit 2
fi

# COTGX exposes clang++ at NDK/bin; official NDKs keep it under toolchains/llvm.
CXX="${CXX:-}"
if [[ -z "$CXX" ]]; then
  if [[ -x "$NDK/bin/clang++" ]]; then
    CXX="$NDK/bin/clang++"
  else
    for candidate in \
        "$NDK/toolchains/llvm/prebuilt/linux-aarch64/bin/clang++" \
        "$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"; do
      if [[ -x "$candidate" ]]; then CXX="$candidate"; break; fi
    done
  fi
fi
if [[ -z "$CXX" || ! -x "$CXX" ]]; then
  echo "ERROR: no se encontró clang++ ejecutable dentro del NDK: $NDK" >&2
  exit 2
fi

SYS="${SYS:-}"
if [[ -z "$SYS" ]]; then
  if [[ -d "$NDK/sysroot" ]]; then
    SYS="$NDK/sysroot"
  else
    SYS="$(cd "$(dirname "$CXX")/../sysroot" 2>/dev/null && pwd)"
  fi
fi
if [[ ! -d "$SYS" ]]; then
  echo "ERROR: no se encontró el sysroot del NDK: $SYS" >&2
  exit 2
fi
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
if [[ ! -f "$SYS/usr/include/c++/v1/cstddef" ]]; then
  echo "ERROR: libc++ cstddef no se encontró en $SYS/usr/include/c++/v1." >&2
  exit 2
fi

# COTG's Clang driver requires its sibling NDK/lib directory at runtime.
COMPILER_LIB="$(dirname "$CXX")/../lib"
export LD_LIBRARY_PATH="$COMPILER_LIB:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"

SRC="$ROOT/app/src/main/cpp/pkg_engine"
OUT="$ROOT/app/src/main/jniLibs/arm64-v8a/libthemepkg.so"
mkdir -p "$(dirname "$OUT")"
"$CXX" --target="$TARGET" --sysroot="$SYS" \
  -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" \
  -stdlib=libc++ -isystem "$SYS/usr/include/c++/v1" \
  -I"$SRC" -std=c++17 -O2 -fPIC -shared -Wall -Wextra -Werror -fexceptions -frtti \
  "$SRC/pkg_engine_core.cpp" "$SRC/pkg_engine_jni.cpp" "$SRC/pkg_engine_crypto.cpp" \
  "$SRC/pfs_external_structs.cpp" "$SRC/pfs_external_tree.cpp" "$SRC/pfs_external_layout.cpp" \
  "$SRC/pfs_external_image.cpp" "$SRC/pfs_external_validate.cpp" "$SRC/pfs_external_file.cpp" \
  "$SRC/pfs_external_stream.cpp" "$SRC/pfs_external_source_stream.cpp" \
  "$SRC/pfs_external_crypto_plan.cpp" "$SRC/pfs_external_hmac.cpp" "$SRC/pfs_external_xts.cpp" \
  "$SRC/pfs_external_pipeline.cpp" \
  "$SRC/pkg_real_theme_project_pipeline.cpp" "$SRC/pkg_project_payloads.cpp" \
  "$SRC/pkg_project_source.cpp" "$SRC/theme_semantic_validator.cpp" \
  "$SRC/pkg_sfo_digest_input.cpp" "$SRC/pkg_special_candidate_pipeline.cpp" \
  "$SRC/pkg_special_candidate_integration.cpp" "$SRC/pkg_special_entries_assembler.cpp" \
  "$SRC/pkg_special_entry_generator.cpp" "$SRC/pkg_license_dat_generator.cpp" \
  "$SRC/pkg_license_info_generator.cpp" "$SRC/pkg_psreserved_dat_generator.cpp" \
  "$SRC/pkg_candidate_pipeline.cpp" "$SRC/pkg_candidate_builder.cpp" \
  "$SRC/pkg_candidate_digest_finalizer.cpp" "$SRC/pkg_header_signature.cpp" \
  "$SRC/pkg_container_writer.cpp" "$SRC/pkg_body_writer.cpp" \
  "$SRC/pkg_body_encryption_integration.cpp" "$SRC/pkg_entry_encryption.cpp" \
  "$SRC/pkg_digest_engine.cpp" -lc++_shared -o "$OUT"

echo "PASS: libthemepkg.so ABI 6 + Q27 SFO identity guard built: $OUT"
ls -lh "$OUT"
