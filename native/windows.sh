#!/bin/bash
set -eu
sdk=${1:?SDK directory}
x86_64-w64-mingw32-gcc -D_UCRT -std=gnu17 -O3 -shared -I"$sdk/ucrt64/include" "$(dirname "$0")/codecs.c" \
 -o "$sdk/bloodimage.dll" -L"$sdk/ucrt64/lib" -Wl,--out-implib,"$sdk/libbloodimage.dll.a" \
 -lexif -ljpeg -lpng16 -ltiff -lheif -lgif -lraw -llcms2 -lgdi32 -lshell32 -lole32 -luuid -lwinpthread -lucrt
