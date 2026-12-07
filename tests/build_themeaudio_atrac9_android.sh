#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

# Locate the same Android NDK used by the existing native build scripts.
NDK="${NDK:-${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}}"
if [[ -z "$NDK" || ! -f "$NDK/build/cmake/android.toolchain.cmake" ]]; then
  NDK=""
  for candidate in \
      "${ANDROID_HOME:-}"/ndk/* \
      "${ANDROID_SDK_ROOT:-}"/ndk/* \
      "${HOME:-}"/android-sdk/ndk/* \
      "${ANDROID_HOME:-}"/ndk-bundle \
      "${ANDROID_HOME:-}"/cotgx_ultimate_ndk/cotgx-ndk; do
    if [[ -f "$candidate/build/cmake/android.toolchain.cmake" ]]; then
      NDK="$candidate"
    fi
  done
fi
if [[ -z "$NDK" || ! -f "$NDK/build/cmake/android.toolchain.cmake" ]]; then
  echo "ERROR: No se encontró el NDK de Android. Define ANDROID_NDK_HOME o NDK." >&2
  exit 2
fi

CMAKE="${CMAKE:-$(command -v cmake || true)}"
if [[ -z "$CMAKE" || ! -x "$CMAKE" ]]; then
  echo "ERROR: CMake no está disponible en PATH." >&2
  exit 2
fi

SRC="$ROOT/app/src/main/cpp"
BUILD="$ROOT/.native-build/themeaudio-arm64"
OUT_DIR="$BUILD/out"
DEST="$ROOT/app/src/main/jniLibs/arm64-v8a/libthemeaudio.so"

# Never reuse a CMake cache/object tree shipped by another build or copied
# between AndroidIDE sessions. A stale tree can report the target as built
# while omitting the current ATRAC9 JNI translation unit from the .so.
case "$BUILD" in
  "$ROOT"/.native-build/themeaudio-arm64) ;;
  *) echo "ERROR: ruta de compilación nativa inesperada: $BUILD" >&2; exit 2 ;;
esac
rm -rf "$BUILD"
mkdir -p "$OUT_DIR" "$(dirname "$DEST")"

"$CMAKE" -S "$SRC" -B "$BUILD" \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_NDK="$NDK" \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-30 \
  -DANDROID_STL=c++_shared \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_LIBRARY_OUTPUT_DIRECTORY="$OUT_DIR"

"$CMAKE" --build "$BUILD" --target themeaudio --parallel 1

BUILT="$OUT_DIR/libthemeaudio.so"
if [[ ! -s "$BUILT" ]]; then
  echo "ERROR: CMake terminó, pero no generó $BUILT" >&2
  exit 3
fi

SYMBOL='Java_com_ps4theme_studio_NativeAudioEngine_nativeDecodeAt9File'
NM="$(dirname "$NDK/toolchains/llvm/prebuilt/linux-arm64/bin/llvm-nm")/llvm-nm"
if [[ ! -x "$NM" ]]; then
  NM="$(dirname "$NDK/toolchains/llvm/prebuilt/linux-aarch64/bin/llvm-nm")/llvm-nm"
fi
if [[ -x "$NM" ]]; then
  if ! "$NM" -D --defined-only "$BUILT" | grep -q "$SYMBOL"; then
    echo "ERROR: libthemeaudio.so no exporta el JNI $SYMBOL" >&2
    exit 4
  fi
else
  if ! strings "$BUILT" | grep -q "$SYMBOL"; then
    echo "ERROR: no se pudo verificar el símbolo JNI $SYMBOL" >&2
    exit 4
  fi
fi

TMP="${DEST}.tmp.$$"
trap 'rm -f "$TMP"' EXIT
cp "$BUILT" "$TMP"
mv -f "$TMP" "$DEST"
trap - EXIT

echo "PASS: libthemeaudio.so ARM64 compilada con LibAtrac9 y JNI de decodificación."
echo "PASS: símbolo JNI verificado: $SYMBOL"
ls -lh "$DEST"
