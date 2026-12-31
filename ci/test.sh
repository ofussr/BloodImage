#!/bin/bash
set -euo pipefail
out=$(realpath "$1")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
{
    printf 'GIF89a\001\000\001\000\200\000\000\000\000\000\377\377\377'
    for pixel in 104 114; do
        printf '\041\371\004\000\012\000\000\000\054\000\000\000\000\001\000\001\000\000\002\002'
        printf "\\$pixel"
        printf '\001\000'
    done
    printf '\073'
} >"$tmp/sample.gif"
if [[ -f $out/bloodimage.dll || -f $out/bloodimage-v3.dll ]]; then
    x86_64-w64-mingw32-gcc -I"$out" ci/engine.c "$out"/bloodimage*.dll -o "$tmp/test.exe"
    if [[ -n ${WINE_TEST:-} ]]; then
        cp "$out"/*.dll "$tmp/"
        (cd "$tmp"; "$WINE_TEST" "$tmp/test.exe" sample.gif)
    fi
else
    clang -I"$out" ci/engine.c "$out"/libbloodimage*.so -o "$tmp/test"
    env -u DISPLAY -u BLOODVIEWER_ICC "$tmp/test" "$tmp/sample.gif"
fi
