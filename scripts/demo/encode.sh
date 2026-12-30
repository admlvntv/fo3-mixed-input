#!/usr/bin/env bash
# Turns build/demo/NAME-overlay.mp4 into the README's GIF and a full-quality video.
# usage: encode.sh NAME
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
dir="${DEMO_DIR:-$root/build/demo}"
in="$dir/$1-overlay.mp4"
frames="$(mktemp -d)"
trap 'rm -r "$frames"' EXIT
ffmpeg -v error -ss 0.2 -t 11.8 -i "$in" -vf "fps=20,scale=800:-1:flags=lanczos" "$frames/%04d.png"
gifski -q --fps 20 --quality 40 --motion-quality 40 --lossy-quality 40 -o "$dir/demo.gif" "$frames"/*.png
ffmpeg -v error -y -ss 0.2 -t 11.8 -i "$in" -an -c:v libx264 -crf 21 -preset medium \
  -pix_fmt yuv420p -movflags +faststart "$dir/demo-1080p60.mp4"
ls -l "$dir/demo.gif" "$dir/demo-1080p60.mp4"
