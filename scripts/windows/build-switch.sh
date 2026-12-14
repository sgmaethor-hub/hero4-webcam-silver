#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
base=874c0479a84a7d33397ac9988a34cbb8cdd24f5f
mkdir -p build dist
wd=$(mktemp -d "$PWD/build/switch.XXXXXX")
echo "Work directory $wd"
faad=faad2-2.11.4.tar.gz
if [[ -f build/$faad ]]; then
    cp "build/$faad" "$wd/"
else
    curl -fsSL --retry 3 "https://github.com/victor-torres/hero4-webcam/releases/download/v1.3.0/$faad" -o "$wd/$faad"
fi
echo "5c95996fadf14120527f0bf5037e466f24feb91e6b441a747bf293d5a478f5d5  $wd/$faad" | sha256sum -c -
git diff --exit-code "$base" HEAD -- src/h4cam src/ambarella_udc src/h4_udc_dev sdcard scripts/build_h4uvc.sh
gcc -std=gnu99 -Wall -Wextra -Werror -fsanitize=undefined -Isrc/h4uvc scripts/windows/test-preview.c -o "$wd/test"
"$wd/test"
mkdir "$wd/docker"
sed -e 's/ubuntu:14.04$/ubuntu:14.04@sha256:64483f3496c1373bfd55348e88694d1c4d0c9b660dee6bfef5e12f43b9933b30/' \
    -e 's@^RUN apt-get update@RUN rm -f /etc/apt/sources.list.d/*esm* \&\& apt-get update@' \
    docker/Dockerfile > "$wd/docker/Dockerfile"
docker build -t hero4-pinned "$wd/docker"
for rev in "$base" HEAD; do
    target="$wd/$rev"
    mkdir -p "$target/vendor"
    git archive "$rev" src/h4uvc scripts/build_h4uvc.sh | tar -xf - -C "$target"
    tar --warning=no-unknown-keyword --exclude='._*' -xf "$wd/$faad" -C "$target/vendor"
    docker run --rm --network none -v "$target:/repo" hero4-pinned /repo/scripts/build_h4uvc.sh 2>&1 | tee "$wd/$rev.log"
    test -s "$target/build/tools/h4uvc"
    if grep -Eq 'error:|/repo/src/.*warning:' "$wd/$rev.log"; then exit 1; fi
done
original="$wd/$base/build/tools/h4uvc"
candidate="$wd/HEAD/build/tools/h4uvc"
echo "50c452d2c0edf320462c2444ab9bd54c6ca17013bfa7330007c62e0bf2d57c72  $original" | sha256sum -c -
echo "c665281a6d6feecd5cb0ab6d4d15dd23b9539066bb098dc3aed7f258fe510549  $candidate" | sha256sum -c -
diff <(readelf -A "$original") <(readelf -A "$candidate")
diff <(readelf -d "$original" | grep NEEDED) <(readelf -d "$candidate" | grep NEEDED)
readelf -l "$candidate" | grep 'interpreter: /lib/ld-linux.so.3'
readelf -h "$candidate" | grep 'Version5 EABI, soft-float ABI'
imports() { nm -D --undefined-only "$1" | awk '{print $NF}' | sort; }
diff <(imports "$original") <(imports "$candidate")
gcc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -ffunction-sections -fdata-sections \
    -Wl,--gc-sections -Wl,--wrap=ioctl -fsanitize=undefined,address -fno-sanitize-recover=all -no-pie \
    -Isrc/h4uvc -I"$wd/HEAD/vendor/faad2/include" scripts/windows/test-switch.c src/h4uvc/sps.c -lm -o "$wd/switch"
"$wd/switch"
python3 scripts/windows/package-switch.py "$wd"
