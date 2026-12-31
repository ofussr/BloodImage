#!/bin/sh
set -eu
sdk=${1:?SDK directory}
inc=$sdk/codecs/usr/include
clang -std=gnu17 -Wall -O3 -fPIC -shared -I"$sdk/usr/include" -I"$inc" -I"$inc/x86_64-linux-gnu" "$(dirname "$0")/codecs.c" -o "$sdk/lib/libbloodimage.new" -Wl,-z,defs -l:libexif.so.12 -l:libjpeg.so.62 -l:libpng16.so.16 -l:libtiff.so.6 -l:libheif.so.1 -l:libgif.so.7 -l:libraw.so.23 -l:liblcms2.so.2 -l:libxcb.so.1 -l:libxcb-randr.so.0
mv "$sdk/lib/libbloodimage.new" "$sdk/lib/libbloodimage.so"
