#!/bin/bash
# Prepare a standalone Blood 0.0.28 workspace in a fresh directory.
set -euo pipefail
out=$(realpath -m "${1:?output directory}")
headers=""
if [[ -n ${2:-} ]];then headers=$(realpath "$2");fi
cd "${BLOODIMAGE_SOURCE:-$(dirname "$(realpath "$0")")}"
mkdir -p "$out"
[[ -z $(ls -A "$out") ]] || { echo "Choose an empty output directory" >&2; exit 1; }
mkdir "$out"/{probe,bloodimage,lib}
cp *.blood "$out/bloodimage/"
if [[ -n $headers ]];then
    ln -s "$headers/usr" "$out/usr"
    ln -s "$headers/codecs" "$out/codecs"
fi
sh native/linux.sh "$out"
cat >"$out/cc" <<'CC'
#!/bin/bash
case " $* " in *" -v "*) if [[ $# -le 3 ]]; then exec clang "$@"; fi;; esac
lib="$(dirname "$(realpath "$0")")/lib"
exec clang -L"$lib" -Wl,-rpath,"$lib" "$@"
CC
chmod +x "$out/cc"
echo 'Workspace { members: ["probe","bloodimage"] }' > "$out/workspace.blood"
cat >"$out/probe/package.blood" <<'PKG'
Package {
    name:"probe"
    entry:"probe.main"
    deps:[Dep {name:"bloodimage",allow_ffi:true}]
}
PKG
