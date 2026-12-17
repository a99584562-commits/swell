#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
clang++ -O3 -std=c++17 -fobjc-arc -framework Cocoa -framework Metal -framework MetalKit -framework AVFoundation -framework QuartzCore replay.mm -o /tmp/swellreplay
/tmp/swellreplay | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s 1280x720 -r 30 -i pipe:0 -c:v libx264 -preset veryfast -crf 19 -pix_fmt yuv420p /tmp/swell-live.mp4
ffmpeg -loglevel error -y -i /tmp/swell-live.mp4 -f f32le -ar 48000 -ac 2 -i /tmp/swell-surf.f32 -c:v copy -c:a aac -b:a 192k -movflags +faststart Swell.mp4
