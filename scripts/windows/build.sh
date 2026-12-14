#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
cd "$(dirname "$0")/../.."
base=e6d150e89ec5a069451604de5a699010dccc0b67
linux=f30fd5bf6d6c003e8d46836aa0747b22e27497e2
mkdir -p build dist
wd=$(mktemp -d "$PWD/build/windows.XXXXXX")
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
    git -C build/linux archive "$linux" > "$wd/kernel.tar"
    mkdir "$wd/linux"
    tar -xf "$wd/kernel.tar" -C "$wd/linux"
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
for rev in "$base" HEAD; do
    target="$wd/$rev"
    mkdir -p "$target/firmware/v05.00.00"
    git archive "$rev" src/h4cam scripts/build_h4cam.sh | tar -xf - -C "$target"
    cp "$wd/kernel.config" "$target/firmware/v05.00.00/"
    docker run --rm --network none -v "$wd/linux:/work/linux" -v "$target:/repo" \
        hero4-pinned /repo/scripts/build_h4cam.sh 2>&1 | tee "$wd/$rev.log"
    test -s "$target/build/modules/h4cam.ko"
    if grep -Eq '(^| )error:|\*\*\* .*Error [0-9]' "$wd/$rev.log"; then exit 1; fi
done
mkdir "$wd/check"
python3 scripts/windows/check.py "$orig" "$wd/$base/build/modules" "$wd/HEAD/build/modules" \
    "$wd/section_3" "$wd/check" | tee "$wd/check/Ergebnisse.txt"
readelf -h -A -p .modinfo -p .comment "$wd/HEAD/build/modules/h4cam.ko" > "$wd/check/ELF.txt"
python3 scripts/windows/package.py "$wd"
