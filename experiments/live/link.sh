#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
cd /repo
ff=ffmpeg-6.1.7
for app in h4uvc codec-test motion-test; do
    src=src/h4uvc/h4uvc.c
    opts=(-DH4_CAMERA_BUILD)
    if [[ $app == codec-test ]]; then
        src=experiments/live/test.c
        opts=(-Wl,--wrap=ioctl)
    elif [[ $app == motion-test ]]; then
        src=experiments/live/motion.c
        opts=(-Wl,--wrap=ioctl)
    fi
    arm-linux-gnueabi-gcc -std=gnu99 -O2 -Wall -Werror -Wno-unused-parameter -DH4_MJPEG_LIVE \
        -march=armv7-a -mfpu=neon -mfloat-abi=softfp -Wl,--gc-sections -ffunction-sections -fdata-sections \
        -I src/h4uvc -isystem "$ff" -isystem jpeg -isystem libjpeg-turbo-2.1.5.1 "${opts[@]}" \
        -o "$app" "$src" src/h4uvc/sps.c src/h4uvc/ts-demux.c "$ff/libavcodec/libavcodec.a" \
        "$ff/libavutil/libavutil.a" jpeg/libjpeg.a -lm -lpthread
    arm-linux-gnueabi-strip "$app"
    file "$app"
done
