#!/bin/bash
# Exercise the arm64 decoder against Portal 2's retail valve.bik intro (with audio).
set -eu
movie=${1:-"$HOME/Library/Application Support/Steam/steamapps/common/Portal 2/portal2/media/valve.bik"}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
clang++ -arch arm64 -std=c++11 -O2 $(pkg-config --cflags sdl2 libavformat libavcodec libavutil libswresample) \
	devtools/port_smoke/movie.cpp avi/ffmpeg_movie.cpp \
	$(pkg-config --libs sdl2 libavformat libavcodec libavutil libswresample) -o "$out/movie"
SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE="$out/audio.raw" SDL_AUDIO_DISK_OUTPUT_FILE="$out/audio.raw" "$out/movie" "$movie" "$out/decoded"
python3 - "$out/audio.raw" <<'PYTHON'
from pathlib import Path
import sys
pcm = Path(sys.argv[1]).read_bytes()
if not any(pcm):
    sys.exit("SDL did not receive non-silent PCM")
print(f"SDL captured {len(pcm)} bytes of PCM with non-silent audio.")
PYTHON
for frame in 0 99; do
	ffmpeg -nostdin -v error -i "$movie" -vf "select=eq(n\,$frame)" -frames:v 1 -pix_fmt yuv420p -f rawvideo "$out/$frame"
done
cat "$out/0" "$out/99" "$out/0" "$out/0" "$out/99" "$out/0" | cmp - "$out/decoded"
echo "Streamed and cached frames match FFmpeg. Pause, seek, end and loop checks passed."
