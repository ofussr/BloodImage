#!/bin/bash
set -euo pipefail
platform=$1
cpu=$2
version=$(awk -F'"' '/^    version:/{print $2}' package.blood)
name="BloodImage-$version-$platform-$cpu"
out="build/$platform-$cpu"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cp -R "$out" "$work/$name"
mkdir -p "$work/$name/licenses/Blood" build/releases
root=$(dirname "$(realpath "$(command -v blood)")")
cp "$root"/{LICENSE,UNICODE-LICENSE.txt,THIRD-PARTY-NOTICES.md} "$work/$name/licenses/Blood/"
cp API.md RELEASE.md THIRD_PARTY_NOTICES.md assets/bloodimage.png "$work/$name/"
if [[ $platform == windows ]]; then
    archive="$name.zip"
    (cd "$work"; zip -qr "$archive" "$name"; unzip -q "$archive" -d verify)
else
    archive="$name.tar.gz"
    (cd "$work"; tar czf "$archive" "$name"; mkdir verify; tar -C verify -xzf "$archive")
fi
diff -qr "$work/$name" "$work/verify/$name"
bash ci/test.sh "$work/verify/$name"
mv "$work/$archive" build/releases/
(cd build/releases; sha256sum "$archive" > "$archive.sha256"; sha256sum -c "$archive.sha256")
if [[ -n ${GITHUB_OUTPUT:-} ]]; then
    echo "archive=build/releases/$archive" >>"$GITHUB_OUTPUT"
    printf '### %s\n\nSource commit `%s`\n\nSHA-256 `%s`\n' "$name" "$(git rev-parse HEAD)" "$(cut -d' ' -f1 "build/releases/$archive.sha256")" >>"$GITHUB_STEP_SUMMARY"
fi
