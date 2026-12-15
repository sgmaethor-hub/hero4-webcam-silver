#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
for s in testsrc2 color=blue color=red; do
    filter="$s:s=1280x720:r=30000/1001"
    if [[ $s == testsrc2 ]]; then filter="testsrc2=s=1280x720:r=30000/1001"; fi
    ffmpeg -v error -f lavfi -i "$filter" -frames:v 1 -vcodec libx264 -threads 1 -profile:v main \
        -bf 0 -g 8 -pix_fmt yuv420p -f h264 -y "$1/${s#color=}.264"
done
ffmpeg -v error -f lavfi -i color=green:s=1920x1080 -frames:v 1 -vcodec libx264 -threads 1 \
    -profile:v main -bf 0 -g 8 -pix_fmt yuv420p -f h264 -y "$1/wrong.264"
