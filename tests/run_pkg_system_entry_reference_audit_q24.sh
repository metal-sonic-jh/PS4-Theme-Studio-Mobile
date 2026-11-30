#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX_BIN="${CXX:-c++}"
OUT="${TMPDIR:-$HOME}/pkg_system_entry_reference_audit_q24"

if ! command -v "$CXX_BIN" >/dev/null 2>&1 && [[ ! -x "$CXX_BIN" ]]; then
  echo "ERROR: CXX no apunta a un compilador ejecutable: $CXX_BIN" >&2
  exit 2
fi

COMMON_FLAGS=(-std=c++17 -Wall -Wextra -Werror -pedantic
  -I"$ROOT/app/src/main/cpp/pkg_engine")

if [[ -n "${SYS:-}" ]]; then
  if [[ ! -d "$SYS" ]]; then
    echo "ERROR: SYS no es un directorio válido: $SYS" >&2
    exit 2
  fi
  CXX_INCLUDE="$SYS/usr/include/c++/v1"
  if [[ ! -d "$CXX_INCLUDE" ]]; then
    echo "ERROR: no se encontró libc++ en $CXX_INCLUDE" >&2
    echo "Comprueba que SYS apunte al sysroot del NDK activo." >&2
    exit 2
  fi
  ANDROID_TARGET="${ANDROID_TARGET:-aarch64-linux-android24}"
  COMMON_FLAGS+=(--target="$ANDROID_TARGET" --sysroot="$SYS"
    -stdlib=libc++ -isystem "$CXX_INCLUDE")
fi

"$CXX_BIN" "${COMMON_FLAGS[@]}" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_system_entry_reference_audit.cpp" \
  "$ROOT/tests/pkg_system_entry_reference_audit_q24.cpp" -o "$OUT"
"$OUT" "$@"
