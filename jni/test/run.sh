#!/bin/bash
# Tests of the native code on a computer, with AddressSanitizer: any access
# out of bounds, use after free or leak makes them fail. Needs gcc and g++.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
O=../opus
INC="-Itest/stub -I. -I$O/include -I$O/src -I$O/celt -I$O/silk -I$O/silk/float"
SAN="-g -fsanitize=address"

# The same sources as CMakeLists.txt
ls $O/celt/*.c $O/silk/*.c $O/silk/float/*.c $O/src/*.c \
    | grep -vE 'dump_|_demo\.c|mini_kfft\.c|compare\.c' \
    | xargs -P "$(nproc)" -I{} sh -c \
        "gcc -O2 -w $SAN -DOPUS_BUILD -DHAVE_CONFIG_H $INC -c {} -o $OUT/\$(basename {}).o"
g++ -std=c++11 -O1 -Wall $SAN $INC \
    CodecOpus.cpp SamplesConverter.cpp test/codec_test.cpp "$OUT"/*.o -lm -o "$OUT/codec_test"
"$OUT/codec_test"
