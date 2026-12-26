#!/bin/sh
# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
set -eu
cd "$(dirname "$0")"
ulimit -c 0
kr=${KR_RUNTIME:-../katana-recomp/runtime}
exe=$(mktemp "${TMPDIR:-/tmp}/mkg-roster-test.XXXXXXXX")
trap 'rm -f "$exe"' EXIT
for mode in -UMKG_EXTRA_FIGHTER -DMKG_EXTRA_FIGHTER; do
    timeout 90s "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -ffunction-sections -Wl,--gc-sections \
        "$mode" -I../native -I../katana-recomp/runtime/include -I"$kr/include" -I"$kr/src" -I"$kr/play" \
        test_roster.c "$kr/src/kr_state.c" -lm -o "$exe"
    timeout 10s "$exe"
done
