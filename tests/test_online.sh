#!/bin/sh
# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
set -eu
cd "$(dirname "$0")"
ulimit -c 0
game=${MKG_ROOT:-..}
kr=${KR_RUNTIME:-$game/katana-recomp/runtime}
exe=$(mktemp "${TMPDIR:-/tmp}/mkg-online-test.XXXXXXXX")
trap 'rm -f "$exe"' EXIT
timeout 15s "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -ffunction-sections -Wl,--gc-sections \
    -I"$game/native" -I"$game/katana-recomp/runtime/include" -I"$kr/include" -I"$kr/src" -I"$kr/play" \
    test_online.c "$kr/src/kr_state.c" -lm -o "$exe"
timeout 3s "$exe"
