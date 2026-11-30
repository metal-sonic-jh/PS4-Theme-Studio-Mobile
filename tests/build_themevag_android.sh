#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

# Accept an explicit NDK first, then the standard Android environment variables.
NDK="${NDK:-${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}}"
if [[ -z "$NDK" || ! -d "$NDK" ]]; then
  NDK=""
  for candidate in \
      "${ANDROID_HOME:-}/ndk"/* \
      "${ANDROID_SDK_ROOT:-}/ndk"/* \
      "${HOME:-}/android-sdk/ndk"/* \
      "${ANDROID_HOME:-}/ndk-bundle" \
      "${ANDROID_HOME:-}/cotgx_ultimate_ndk/cotgx-ndk"; do
    if [[ -d "$candidate" ]]; then
      NDK="$candidate"
    fi
  done
fi
if [[ -z "$NDK" || ! -d "$NDK" ]]; then
  echo "ERROR: No se encontró el NDK. Define NDK=/ruta/al/NDK o ANDROID_NDK_HOME." >&2
  exit 2
fi

# CoGo may expose a wrapper at NDK/bin; standard NDKs use the LLVM prebuilt tree.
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
  echo "ERROR: No se encontró clang++ ejecutable dentro del NDK: $NDK" >&2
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
if [[ ! -d "$SYS" || ! -f "$SYS/usr/include/jni.h" ]]; then
  echo "ERROR: El sysroot no contiene jni.h: $SYS" >&2
  exit 2
fi
if [[ ! -f "$SYS/usr/include/c++/v1/cstddef" ]]; then
  echo "ERROR: libc++ cstddef no se encontró en $SYS/usr/include/c++/v1." >&2
  exit 2
fi

TARGET="${TARGET:-aarch64-linux-android24}"
COMPILER_LIB="$(dirname "$CXX")/../lib"
export LD_LIBRARY_PATH="$COMPILER_LIB:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"

SRC="$ROOT/app/src/main/cpp/vag"
OUT="$ROOT/app/src/main/jniLibs/arm64-v8a/libthemevag.so"
TMP="${OUT}.tmp.$$"
mkdir -p "$(dirname "$OUT")"
trap 'rm -f "$TMP"' EXIT

"$CXX" --target="$TARGET" --sysroot="$SYS" \
  -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" \
  -stdlib=libc++ -isystem "$SYS/usr/include/c++/v1" \
  -I"$SRC/include" -std=c++17 -O2 -fPIC -shared \
  -Wall -Wextra -Werror -fexceptions -frtti \
  "$SRC/src/themevag_jni.cpp" \
  "$SRC/src/kvag_encoder.cpp" \
  "$SRC/src/vagp_encoder.cpp" \
  -llog -lc++_shared -o "$TMP"

mv -f "$TMP" "$OUT"
trap - EXIT

echo "PASS: libthemevag.so ARM64 compilada con KVAG (música) y VAGp (navegación): $OUT"
ls -lh "$OUT"
