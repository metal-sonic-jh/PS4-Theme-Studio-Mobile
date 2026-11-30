#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
NDK="${NDK:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT="${OUT:-$HOME/pkg_candidate_q19_audit}"
PKG="${1:-}"
OUTER_PFS="${2:-}"

if [[ -z "$PKG" ]]; then
  echo "Usage: $0 <Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg> [Metal_sonic_theme_outer.pfs]" >&2
  exit 2
fi

if [[ -n "$SYS" ]]; then
  "$CXX" --target="$TARGET" --sysroot="$SYS" \
    -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
    -I"$ROOT/app/src/main/cpp/pkg_engine" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_container_writer.cpp" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_writer.cpp" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp" \
    "$ROOT/tests/pkg_candidate_q19_audit.cpp" \
    -lc++_shared -o "$OUT"
  chmod 700 "$OUT"
  if [[ -n "$NDK" ]]; then
    export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
  else
    export LD_LIBRARY_PATH="$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
  fi
else
  "$CXX" -std=c++17 -O2 -Wall -Wextra -Werror \
    -I"$ROOT/app/src/main/cpp/pkg_engine" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_container_writer.cpp" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_writer.cpp" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp" \
    "$ROOT/tests/pkg_candidate_q19_audit.cpp" -o "$OUT"
  chmod 700 "$OUT"
fi

if [[ -n "$OUTER_PFS" ]]; then
  exec "$OUT" "$PKG" "$OUTER_PFS"
fi
exec "$OUT" "$PKG"
