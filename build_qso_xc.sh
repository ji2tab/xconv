#!/bin/sh
# Builds only the transcoder: libqso_xc.a and qso_xcframe (needs only g++/gcc and the sources in this tree).
# usage: ./build_qso_xc.sh [outdir]
set -e
cd "$(dirname "$0")"; OUT=${1:-build-xc}; mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd)
D=third_party/dv_codecs/DroidStar; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
CXX=${CXX:-g++}; CC=${CC:-gcc}; I="-I$D -I$D/mbe -I$D/imbe_vocoder -Isrc"
for f in $D/imbe_vocoder/*.cc $D/mbe/mbevocoder.cpp; do $CXX -O2 -std=c++17 -w $I -c $f -o "$T/$(basename $f).o"; done
$CXX -O2 -std=c++17 -Wall -Wextra $I -c src/qso_xc.cpp -o "$T/qso_xc.o"
for f in ambe3600x2400 ambe3600x2450 ecc mbelib; do $CC -O2 -w -I$D/mbe -c $D/mbe/$f.c -o "$T/$f.o"; done
rm -f "$OUT/libqso_xc.a"; ar rcs "$OUT/libqso_xc.a" "$T"/*.o
$CXX -O2 -std=c++17 -Isrc src/qso_xcframe.cpp "$OUT/libqso_xc.a" -o "$OUT/qso_xcframe" -lm
echo "built $OUT/qso_xcframe"
