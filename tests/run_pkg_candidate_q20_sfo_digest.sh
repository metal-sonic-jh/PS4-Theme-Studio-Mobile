#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-clang++}"; SYS="${SYS:-}"; NDK="${NDK:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT="${OUT:-$HOME/pkg_candidate_q20_sfo_digest}"
PKG="${1:-}"; SFO="${2:-}"
if [[ -z "$PKG" || -z "$SFO" ]]; then echo "Usage: $0 <candidate.pkg> <project sce_sys/param.sfo>" >&2; exit 2; fi
if [[ -n "$SYS" ]]; then
  "$CXX" --target="$TARGET" --sysroot="$SYS" -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
    -I"$ROOT/app/src/main/cpp/pkg_engine" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.cpp" \
    "$ROOT/tests/pkg_candidate_q20_sfo_digest.cpp" -lc++_shared -o "$OUT"
  chmod 700 "$OUT"
  export LD_LIBRARY_PATH="${NDK:+$NDK/lib:}$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
else
  "$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -I"$ROOT/app/src/main/cpp/pkg_engine" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp" \
    "$ROOT/app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.cpp" \
    "$ROOT/tests/pkg_candidate_q20_sfo_digest.cpp" -o "$OUT"
  chmod 700 "$OUT"
fi
exec "$OUT" "$PKG" "$SFO"
