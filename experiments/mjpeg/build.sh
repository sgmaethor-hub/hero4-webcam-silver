#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
cd "$(dirname "$0")/../.."
base=7e71dc291bb186f6a5eacb19b3c05f0684c10f8f
linux=f30fd5bf6d6c003e8d46836aa0747b22e27497e2
mkdir -p build dist
wd=$(mktemp -d "$PWD/build/mjpeg.XXXXXX")
echo "Work directory $wd"
download() {
    if [[ -f "$PWD/build/$1" ]]; then
        cp "build/$1" "$wd/$1"
    else
        curl --fail --location --retry 3 "$2" -o "$wd/$1"
    fi
}
download UPDATE.zip https://device-firmware.gp-static.com/13/HD4.02/camera_fw/05.00.00/UPDATE.zip
download orig.zip https://github.com/victor-torres/hero4-webcam/releases/download/v1.3.0/hero4-webcam-v1.3.0.zip
echo "e07c05fb3f892ac17ed03279039155db855449a512cff6878f467ba4594d6674  $wd/orig.zip" | sha256sum -c -
unzip -q "$wd/orig.zip" '*/h4/*.ko' -d "$wd"
orig="$wd/hero4-webcam-v1.3.0/h4"
python3 scripts/windows/prepare.py "$wd/UPDATE.zip" "$wd"
if [[ -d build/linux/.git ]]; then
    mkdir "$wd/linux"
    git -C build/linux archive "$linux" | tar -xf - -C "$wd/linux"
else
    git init -q "$wd/linux"
    git -C "$wd/linux" fetch --depth 1 https://github.com/evilwombat/linux-hero4.git "$linux"
    git -C "$wd/linux" checkout --detach "$linux"
fi

# Retain the upstream recipe, omit unavailable Trusty ESM feeds in this image.
mkdir "$wd/docker"
sed -e 's/ubuntu:14.04$/ubuntu:14.04@sha256:64483f3496c1373bfd55348e88694d1c4d0c9b660dee6bfef5e12f43b9933b30/' \
    -e 's@^RUN apt-get update@RUN rm -f /etc/apt/sources.list.d/*esm* \&\& apt-get update@' \
    docker/Dockerfile > "$wd/docker/Dockerfile"
docker build -t hero4-pinned "$wd/docker"
faad=faad2-2.11.4.tar.gz
download "$faad" "https://github.com/victor-torres/hero4-webcam/releases/download/v1.3.0/$faad"
echo "5c95996fadf14120527f0bf5037e466f24feb91e6b441a747bf293d5a478f5d5  $wd/$faad" | sha256sum -c -
git diff --exit-code "$base" HEAD -- src/ambarella_udc src/h4_udc_dev sdcard scripts/build_h4uvc.sh scripts/build_h4cam.sh
for rev in "$base" HEAD; do
    target="$wd/$rev"
    mkdir -p "$target/firmware/v05.00.00" "$target/vendor"
    git archive "$rev" src/h4cam src/h4uvc scripts/build_h4cam.sh scripts/build_h4uvc.sh | tar -xf - -C "$target"
    cp "$wd/kernel.config" "$target/firmware/v05.00.00/"
    tar --warning=no-unknown-keyword --exclude='._*' -xf "$wd/$faad" -C "$target/vendor"
    if [[ $rev == HEAD ]]; then
        echo 'ccflags-y += -DH4_MJPEG_PATTERN' >> "$target/src/h4cam/Makefile"
        sed -i '1i#define H4_MJPEG_PATTERN 1' "$target/src/h4uvc/h4uvc.c"
        python3 experiments/mjpeg/fixture.py > "$target/src/h4uvc/pattern.h"
    fi
    docker run --rm --network none -v "$wd/linux:/work/linux" -v "$target:/repo" hero4-pinned \
        bash -ec '/repo/scripts/build_h4cam.sh && /repo/scripts/build_h4uvc.sh' 2>&1 | tee "$wd/$rev.log"
    if grep -Eq '(^| )error:|/repo/src/.*warning:|\*\*\* .*Error [0-9]' "$wd/$rev.log"; then exit 1; fi
done
mkdir "$wd/check"
old="$wd/$base/build"
new="$wd/HEAD/build"
before="$old/tools/h4uvc"
after="$new/tools/h4uvc"
diff <(readelf -A "$before") <(readelf -A "$after")
diff <(readelf -d "$before" | grep NEEDED) <(readelf -d "$after" | grep NEEDED)
diff <(nm -D --undefined-only "$before") <(nm -D --undefined-only "$after")
readelf -l "$after" | grep 'interpreter: /lib/ld-linux.so.3'
readelf -h "$after" | grep 'Version5 EABI, soft-float ABI'
bash experiments/mjpeg/test.sh "$wd/HEAD" | tee "$wd/check/Test.txt"
python3 experiments/mjpeg/check.py "$old" "$new" "$orig" "$wd/check" | tee "$wd/check/Ergebnisse.txt"
readelf -h -A -p .modinfo -p .comment "$new/modules/h4cam.ko" > "$wd/check/Modul.txt"
readelf -h -A -d "$after" > "$wd/check/Programm.txt"
python3 experiments/mjpeg/package.py "$wd" "$base"
