#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
target=$1
gcc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -ffunction-sections -fdata-sections \
  -Wl,--gc-sections -Wl,--wrap=ioctl -Wl,--wrap=mmap -Wl,--wrap=munmap \
  -fsanitize=undefined,address -fno-sanitize-recover=all -no-pie \
  -I"$target/src/h4uvc" -I"$target/vendor/faad2/include" experiments/mjpeg/test.c -lm -o "$target/test"
"$target/test"
