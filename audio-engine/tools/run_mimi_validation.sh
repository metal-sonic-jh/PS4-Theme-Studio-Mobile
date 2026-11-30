#!/usr/bin/env bash
# Host-only regression test. FFmpeg is used as the reference decoder, not by the app.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SOUND_DIR="${1:-}"
if [[ -z "$SOUND_DIR" || ! -d "$SOUND_DIR" ]]; then
  echo "Usage: $0 /path/to/extracted/MIMI/sound" >&2
  exit 2
fi
for cmd in g++ ffmpeg ffprobe cmp; do command -v "$cmd" >/dev/null || { echo "Missing command: $cmd" >&2; exit 2; }; done
"$ROOT/tools/build_linux.sh"
g++ -O2 -std=c++17 -I"$ROOT/include" -I"$ROOT/at9" \
  "$ROOT/tools/kvag_pcm_dump.cpp" "$ROOT/src/kvag_decoder.cpp" \
  -o "$ROOT/build-host/kvag_pcm_dump"
OUT="$ROOT/validation/results"
mkdir -p "$OUT"
for name in se_cancel se_cursor se_decide; do
  source="$SOUND_DIR/$name.vag"
  [[ -f "$source" ]] || { echo "Missing $source" >&2; exit 1; }
  "$ROOT/build-host/kvag_pcm_dump" "$source" "$OUT/$name-native.pcm"
  ffmpeg -v error -y -i "$source" -f s16le -acodec pcm_s16le "$OUT/$name-ffmpeg.pcm"
  cmp "$OUT/$name-native.pcm" "$OUT/$name-ffmpeg.pcm"
  "$ROOT/build-host/kvag_to_at9" "$source" "$OUT/$name.at9" 144 1
  ffprobe -v error -select_streams a:0 -show_entries stream=codec_name,sample_rate,channels,bit_rate -of default=noprint_wrappers=1 "$OUT/$name.at9"
  ffmpeg -v error -i "$OUT/$name.at9" -f null -
  echo "PASS: $name — PCM exact match and ATRAC9 decode"
done
