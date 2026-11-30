#!/bin/sh
# Build and run the host-side unit tests. Run from anywhere; set CC to pick a compiler.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${TMPDIR:-/tmp}/taco_test_math.$$
trap 'rm -f "$out"' EXIT
cd "$root"
# script_types.h is generated per project, so engine/tests/host provides an empty stub.
# gba.h casts pointers to u32 (fine on the GBA, warns on 64-bit hosts); silence only that.
${CC:-cc} -std=c11 -Wall -Wextra \
    -Wno-pointer-to-int-cast -Wno-void-pointer-to-int-cast \
    -I engine/src -I engine/tests/host \
    -o "$out" engine/tests/host/test_math.c
"$out"
