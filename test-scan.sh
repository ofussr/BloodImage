#!/bin/bash
# Compile a minimal consumer. Arguments: scan, optional header prefix.
set -euo pipefail
file=$(realpath "$1")
sdk=""
if [[ -n ${2:-} ]];then sdk=$(realpath "$2");fi
cd "$(dirname "$(realpath "$0")")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
bash prepare-linux.sh "$tmp" "$sdk"
export BLOOD_CC="$tmp/cc"
cd "$tmp/probe"
cat >main.blood <<'SRC'
namespace probe
pub fn main() -> u8 fails {std.sys.IoError} {
    provide {std.sys.Host,bloodimage.Native} {
        let args=std.os.args()
        let w=0u64
        let h=0u64
        for mode in [1u64,2u64] {
            let pic=bloodimage.load(args[0],bloodimage.Request {mode:mode})
            if !bloodimage.valid(pic.w,pic.h) || pic.data.len()!=pic.w*pic.h*4 {return 1}
            if mode==1 {w=pic.w;h=pic.h}
            else {
                if w!=pic.w || h!=pic.h {return 2}
                let varied=false
                for i in 0u64..w*h {
                    let k=4*i
                    if pic.data[k]!=pic.data[k+1] || pic.data[k]!=pic.data[k+2] || pic.data[k+3]!=255 {return 3}
                    if pic.data[k]!=pic.data[0] {varied=true}
                }
                if !varied {return 4}
            }
            std.sys.Stdio.write_out("mode=$mode $w x $h\n")?
        }
        0
    }
}
SRC
blood pkg lock --offline
blood build --release -o "$tmp/check"
env -u DISPLAY -u BLOODVIEWER_ICC "$tmp/check" "$file"
