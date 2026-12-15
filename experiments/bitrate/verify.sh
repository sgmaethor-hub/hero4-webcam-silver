#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
# Test only the settings block from the original supervisor in a temporary SD tree.
set -euo pipefail
cd "$(dirname "$0")/../.."
echo '1772ad4772a187c1f5d7d7b603707d999ccb3a8af5d29965e1b6241ac55d8cb8  sdcard/h4/uvc_run.sh' | sha256sum -c -
git diff --exit-code b48286dee2f26dda4616ad3114c2d4c4bb0bb2d9 HEAD -- src sdcard
mkdir -p build
wd=$(mktemp -d "$PWD/build/bitrate.XXXXXX")
sed -n '/^[[:space:]]*unset H4UVC_BITRATE H4UVC_RES/,/export H4UVC_RES=/p' sdcard/h4/uvc_run.sh > "$wd/options.sh"
test "$(wc -l < "$wd/options.sh")" = 3
if [[ $# == 1 ]]; then
    echo "e0f90e4c1dfea657f3b02e0007c0989d2c0248d2b970d3d52041d487909f98bb  $1" | sha256sum -c -
    : "${H4_SYSROOT:?}" "${H4_MOCK:?}"
    test -s "$H4_MOCK"
fi
for profile in bitrate standard default; do
    SD=$wd/$profile
    mkdir -p "$SD/h4"
    printf '8\n' > "$SD/h4/res"
    expected=8000000
    if [[ $profile != default ]]; then
        [[ $profile != bitrate ]] || expected=2400000
        cp "experiments/bitrate/$profile" "$SD/h4/bitrate"
        printf '%s\n' "$expected" | cmp - "$SD/h4/bitrate"
    fi
    export H4UVC_BITRATE=999 H4UVC_RES=999
    source "$wd/options.sh"
    test "${H4UVC_BITRATE:-8000000}" = "$expected"
    test "$H4UVC_RES" = 8
    if [[ $# == 1 ]]; then
        rc=0
        qemu-arm -cpu cortex-a9 -L "$H4_SYSROOT" -E LD_PRELOAD="$H4_MOCK" "$1" -p "$SD/missing-device" 2>"$SD/test.log" || rc=$?
        test "$rc" = 1
        grep -F "preset /setting/2/8 30 fps, /setting/64/7, /setting/62/$expected" "$SD/test.log"
        grep -F "open $SD/missing-device: No such file" "$SD/test.log"
    fi
    echo "PASS $profile setting 62 = $expected, res = $H4UVC_RES"
done
