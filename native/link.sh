#!/bin/bash
set -eu
if [[ $1 == @* && $platform == windows ]];then
 objects=()
 while IFS= read -r f || [[ -n $f ]]; do
  f=${f%$'\r'}
  f=${f//\"/}
  case "$f" in
   *.res) ;;
   *.o|*.obj) objects+=("$f");;
   *) echo "Unexpected link input $f" >&2;exit 1;;
  esac
 done < "${1#@}"
 x86_64-w64-mingw32-gcc -shared -s "${objects[@]}" "$native/abi.s" "$obj" "$def" -o "$3" -L"$sdk/ucrt64/lib" -lexif -ljpeg -lpng16 -ltiff -lheif -lgif -lraw -llcms2 -lgdi32 -lshell32 -lole32 -luuid -lwinpthread -lucrt -lsynchronization -lbcrypt -lws2_32 -luserenv
 exit
fi
if [[ $platform == windows ]];then
 case " $* " in *".ll "*) exec clang "$@";; esac
 exec clang "${@/--target=x86_64-pc-windows-msvc/--target=x86_64-w64-windows-gnu}"
fi
case " $* " in
 *" -lbloodimage "*) exec clang "${@/-lbloodimage/$obj}" -Wl,-Bsymbolic -l:libexif.so.12 -l:libjpeg.so.62 -l:libpng16.so.16 -l:libtiff.so.6 -l:libheif.so.1 -l:libgif.so.7 -l:libraw.so.23 -l:liblcms2.so.2 -l:libxcb.so.1 -l:libxcb-randr.so.0;;
esac
exec clang "$@"
