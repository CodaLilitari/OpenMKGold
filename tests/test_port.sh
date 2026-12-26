#!/bin/sh
# The port's C on made-up memory (test_port.c). Each PORT line falls back on the recompiled routine, which is only made
# on a player's computer, so a routine that must not be reached stands in for it.
# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
set -eu
cd "$(dirname "$0")"
ulimit -c 0
work=$(mktemp -d "${TMPDIR:-/tmp}/mkg-port-test.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
limit() { if command -v timeout >/dev/null; then timeout "$@"; else shift; "$@"; fi; }             # macOS has none
{
    printf '#include "kr/kr.h"\n#include <stdlib.h>\n'
    sed -n 's/^PORT(\([0-9a-f]*\),.*/void f_\1(kr_ctx *c); void f_\1(kr_ctx *c) { (void)c; abort(); }/p' ../port/*.c
} > "$work/recompiled.c"
limit 180s "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -fno-strict-aliasing \
    -I../katana-recomp/runtime/include test_port.c ../engine/rotation.c ../port/*.c "$work/recompiled.c" -lm -o "$work/test_port"
limit 10s "$work/test_port"
