#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
# Run in the directory containing the ARM test programs.
set -euo pipefail
ffmpeg -v error -f lavfi -i testsrc2=s=1280x720:r=30000/1001 -frames:v 120 \
    -vcodec libx264 -b:v 8M -threads 2 -profile:v main -bf 0 -g 8 -pix_fmt yuv420p -f mpegts -y motion.ts
qemu-arm -cpu cortex-a9 -L "${1:-$PWD/sysroot}" ./motion-test
for p in 720.mjpg 1080.mjpg; do
    ffmpeg -threads 2 -v error -xerror -f mjpeg -i "$p" -f framemd5 - |
        awk -F , -v file="$p" '!/^#/ {a[$6]++; n++} END {
            print file, n, "decoded JPEG frames,", length(a), "distinct"
            if (length(a)<5) exit 1
        }'
done
