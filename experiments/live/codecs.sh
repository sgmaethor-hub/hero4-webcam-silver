#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
cd /repo
flags='-march=armv7-a -mfpu=neon -mfloat-abi=softfp -O3 -ffunction-sections -fdata-sections'
if [[ ${1:-all} != jpeg ]]; then
    cd /repo/ffmpeg-6.1.7
    ./configure --arch=arm --cpu=cortex-a9 --enable-cross-compile --target-os=linux \
        --cross-prefix=arm-linux-gnueabi- --extra-cflags="$flags" --extra-ldflags="-Wl,--gc-sections" \
        --disable-autodetect --disable-network --disable-everything --disable-programs --disable-doc \
        --disable-debug --disable-avformat --disable-avfilter --disable-swscale --disable-swresample \
        --disable-avdevice --disable-pthreads --enable-neon --enable-static --disable-shared --enable-decoder=h264
    make -j2 libavcodec/libavcodec.a libavutil/libavutil.a
fi
if [[ ${1:-all} != ffmpeg ]]; then
    mkdir -p /repo/jpeg
    cd /repo/jpeg
    cmake -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=arm -DCMAKE_C_COMPILER=/usr/bin/arm-linux-gnueabi-gcc \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$flags" -DENABLE_SHARED=OFF -DENABLE_STATIC=ON -DWITH_TURBOJPEG=OFF -DWITH_SIMD=ON \
        ../libjpeg-turbo-2.1.5.1
    make -j2 jpeg-static
fi
