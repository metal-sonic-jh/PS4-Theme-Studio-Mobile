#!/usr/bin/env bash
set -euo pipefail
# Backward-compatible entry point; always build the current Q27 package engine.
exec "$(cd "$(dirname "$0")" && pwd)/build_themepkg_q27_android.sh" "$@"
