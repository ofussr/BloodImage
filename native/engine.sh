#!/bin/bash
set -euo pipefail
export platform=$1 sdk=$(realpath "$2") native=$(dirname "$(realpath "$0")")
export BLOOD_CC=$native/link.sh BLOOD_CPU=${3:-x86-64}
case "$BLOOD_CPU" in x86-64) suffix="";; x86-64-v3) suffix=-v3;; *) exit 2;; esac
work="$sdk/engine-$platform-$BLOOD_CPU"
mkdir -p "$work/src"
rm -f "$work/src/"*.blood
cd "$work"
cp "$native"/../*.blood src/
cp "$native/exports.in" src/exports.blood
sed -i 's/, source: .Blood//g' src/package.blood
if ! diff -qr "$sdk/ws/image" image >/dev/null 2>&1; then
 rm -rf image
 cp -R "$sdk/ws/image" image
fi
echo 'Workspace { members: ["src","image"] }' > workspace.blood
export obj=$work/native.o def=$work/engine.def
cd src
blood pkg lock --offline
args=()
if [[ $platform == windows ]]; then
 export sdk=$sdk/windows
 args+=(--target x86_64-pc-windows-msvc)
 x86_64-w64-mingw32-gcc -D_UCRT -std=gnu17 -O3 -march="$BLOOD_CPU" -c -I"$sdk/ucrt64/include" "$native/codecs.c" -o "$obj"
 { echo EXPORTS; awk -F'"' '/^@export/{print $2}' exports.blood; echo blood_thread_enter; echo blood_thread_leave; } > "$def"
 out="$sdk/bloodimage$suffix.dll"
else
 inc=$sdk/codecs/usr/include
 clang -std=gnu17 -O3 -march="$BLOOD_CPU" -fPIC -c -I"$sdk/usr/include" -I"$inc" -I"$inc/x86_64-linux-gnu" "$native/codecs.c" -o "$obj"
 out="$sdk/lib/libbloodimage$suffix.so"
fi
blood build bloodimage --release --emit cdylib --emit-header api.h "${args[@]}" -o "$out"
