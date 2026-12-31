#!/bin/bash
set -euo pipefail
cd "$(dirname "$(realpath "$0")")"
platform=${1:?linux or windows}
cpu=${2:?x86-64 or x86-64-v3}
case "$platform" in linux|windows) ;; *) exit 2;; esac
case "$cpu" in x86-64) suffix="";; x86-64-v3) suffix=-v3;; *) exit 2;; esac
[[ $(blood --version) == "blood 0.0.28 "* ]] || { echo "Blood 0.0.28 required" >&2; exit 1; }
blood pkg fetch
hash=$(awk -F'"' '/hash: "blake3:/{print substr($2,8);exit}' package.lock)
[[ $hash =~ ^[a-f0-9]{64}$ ]]
sdk=$(mktemp -d)
trap 'rm -rf -- "$sdk"' EXIT
mkdir -p "$sdk/ws" "$sdk/lib" build
cp -R "${XDG_CACHE_HOME:-$HOME/.cache}/blood/v1/pkgs/$hash" "$sdk/ws/image"
# Exclude the upstream test-only workspace dependency from the private build copy.
sed -i '/test_deps:.*"verify"/d' "$sdk/ws/image/package.blood"
out="$PWD/build/$platform-$cpu"
mkdir -p "$out"
if [[ $platform == windows ]]; then
    mkdir "$sdk/windows"
    while read -r sum file; do
        if [[ -n ${MSYS2_CACHE:-} && -f $MSYS2_CACHE/$file ]]; then
            cp "$MSYS2_CACHE/$file" "$sdk/package"
        else
            curl -fsSL --retry 3 "https://repo.msys2.org/mingw/ucrt64/$file" -o "$sdk/package"
        fi
        echo "$sum  $sdk/package" | sha256sum -c -
        tar -C "$sdk/windows" -xf "$sdk/package"
    done <ci/packages.sha256
fi
bash native/engine.sh "$platform" "$sdk" "$cpu"
cp "$sdk/engine-$platform-$cpu/src/api.h" "$out/bloodimage.h"
if [[ $platform == linux ]]; then
    cp "$sdk/lib/libbloodimage$suffix.so" "$out/"
else
    cp "$sdk/windows/bloodimage$suffix.dll" "$out/"
    cp -R "$sdk/windows/ucrt64/share/licenses" "$out/"
    cp ci/COPYING.* "$out/licenses/"
    cp ci/packages.sha256 "$out/"
    queue=("bloodimage$suffix.dll")
    for ((i=0;i<${#queue[@]};i++));do
        imports=$(x86_64-w64-mingw32-objdump -p "$out/${queue[i]}" | awk '/DLL Name: /{print $3}')
        for dep in $imports; do
            case ${dep,,} in
                api-ms-win-*|advapi32.dll|dwrite.dll|gdi32.dll|imm32.dll|kernel32.dll|oleaut32.dll|shell32.dll|user32.dll|ws2_32.dll|comdlg32.dll|d3d12.dll|dcomp.dll|dwmapi.dll|dxgi.dll|msvcrt.dll|ntdll.dll|ole32.dll) continue;;
            esac
            [[ -s $out/$dep ]] && continue
            cp "$sdk/windows/ucrt64/bin/$dep" "$out/"
            queue+=("$dep")
        done
    done
fi
