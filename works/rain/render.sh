#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
seed="${2:-89542}"
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-6}"
g++ -std=c++17 -O3 -march=native -ffast-math -fopenmp rain.cpp -o rain
case "${1:-still}" in
still)
 ./rain 5760 1 3.5 24 "$seed" | ffmpeg -loglevel error -f rawvideo -pixel_format rgb24 -video_size 5760x3240 -i - -vf 'scale=3840:2160:flags=lanczos' -frames:v 1 -y AfterRain.png
 ;;
movie)
 python3 sound.py
 ./rain 2880 240 0 24 "$seed" | ffmpeg -loglevel error -f rawvideo -pixel_format rgb24 -video_size 2880x1620 -framerate 24 -i - -i rain.wav -vf 'scale=1920:1080:flags=lanczos:out_color_matrix=bt709,format=yuv420p' -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -crf 15 -preset fast -threads 5 -c:a aac -b:a 192k -movflags +faststart -y AfterRain.mp4
 ;;
*)
 echo "Usage: bash render.sh {still|movie} [seed]" >&2
 exit 1
 ;;
esac
