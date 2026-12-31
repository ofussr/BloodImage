#!/bin/bash
# Compile the same public API consumer against this package or another source tree.
set -euo pipefail
src=$(dirname "$(realpath "$0")")
package=$(realpath "${BLOODIMAGE_SOURCE:-$src}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
BLOODIMAGE_SOURCE="$package" bash "$src/prepare-linux.sh" "$tmp"
export BLOOD_CC="$tmp/cc"
cd "$tmp/probe"
cat >main.blood <<'SRC'
namespace probe
pub fn main() -> u8 fails {std.sys.IoError} {
    provide {std.sys.Host,bloodimage.Native} {
        let args=std.os.args()
        if args.len()==0 {return 2}
        for path in args {
            let pic=bloodimage.load(path,bloodimage.Request {})
            let w=pic.w
            let h=pic.h
            if !bloodimage.valid(w,h) || pic.data.len()!=w*h*4 {return 1}
            let pair=bloodimage.fit_pair(move pic.data,w,h,160.0,120.0,0)
            if pair.full.len()!=w*h*4 || pair.small.len()!=pair.sw*pair.sh*4 {return 3}
            std.sys.Stdio.write_out("$w x $h  $path\n")?
        }
        0
    }
}
SRC
blood pkg lock --offline
if [[ ${1:-} == --check-only ]];then blood check;exit;fi
blood build --release -o "$tmp/read"
cd "$OLDPWD"
env -u DISPLAY -u BLOODVIEWER_ICC "$tmp/read" "$@"
