#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
cd "$(dirname "$0")/../.."
git diff --exit-code ef6bdec135fc5dddcb004f822b5cff6084f8be1c HEAD -- src/h4cam src/ambarella_udc src/h4_udc_dev src/h4csi sdcard
mkdir -p build dist
wd=$(mktemp -d "$PWD/build/live.XXXXXX")
echo "Build directory $wd"
git archive HEAD LICENSE experiments/live src/h4uvc | tar -xf - -C "$wd"
fetch() {
    if [[ -f build/$1 ]]; then
        cp "build/$1" "$wd/$1"
    else
        curl -fsSL --retry 3 "$2" -o "$wd/$1"
    fi
    echo "$3  $wd/$1" | sha256sum -c -
}
fetch ffmpeg-6.1.7.tar.xz https://ffmpeg.org/releases/ffmpeg-6.1.7.tar.xz bda602e66efa78163a8c6d3280b984f75e680d6fe4d521761fa8d72c816e2e08
fetch libjpeg-turbo-2.1.5.1.tar.gz https://codeload.github.com/libjpeg-turbo/libjpeg-turbo/tar.gz/refs/tags/2.1.5.1 61846251941e5791005fb7face196eec24541fce04f12570c308557529e92c75
fetch bars.zip https://github.com/sgmaethor-hub/hero4-webcam-silver/releases/download/windows-mjpeg-test-v0.7/HERO4-Windows-MJPEG-Test-v0.7.zip 0189a3df342450264e1a65c5e44e7715529c8a02518ea5cc06202f1a6d41232f
tar xf "$wd/ffmpeg-6.1.7.tar.xz" -C "$wd"
tar xf "$wd/libjpeg-turbo-2.1.5.1.tar.gz" -C "$wd"
docker build -t hero4-live "$wd/experiments/live"
docker run --rm --network none -v "$wd:/repo" hero4-live bash -ec '
    cd /repo
    arm-linux-gnueabi-gcc --version | tee gcc.txt
    grep -F 4.7.3 gcc.txt
    experiments/live/codecs.sh
    experiments/live/link.sh
    mkdir sysroot
    cp -a /usr/arm-linux-gnueabi/lib sysroot/
'
(
    cd "$wd"
    experiments/live/samples.sh .
    qemu-arm -cpu cortex-a9 -L "$wd/sysroot" -E LD_BIND_NOW=1 ./codec-test testsrc2.264 blue.264 red.264 2>&1 | tee test.log
    python3 experiments/live/check.py "$wd/sysroot" | tee -a test.log
    experiments/live/motion.sh 2>&1 | tee -a test.log
    readelf -hAlWdV h4uvc > elf.txt
    sha256sum h4uvc
)
python3 "$wd/experiments/live/package.py" "$wd"
