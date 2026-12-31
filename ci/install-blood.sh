#!/bin/bash
set -euo pipefail
version=0.0.28
root="$HOME/.blood"
dest="$root/toolchains/v$version"
archive=$(mktemp)
trap 'rm -f "$archive"' EXIT
curl --fail --location --silent --show-error --retry 3 \
  "https://github.com/anomalyco/blood/releases/download/v$version/blood-$version-linux-x86_64.tar.gz" -o "$archive"
echo "6722f48ec0407017595c0539682077132385607710f1657e3766884a6483365b  $archive" | sha256sum -c -
mkdir -p "$dest" "$root/bin"
tar xzf "$archive" -C "$dest"
ln -s "$dest/blood" "$root/bin/blood"
"$root/bin/blood" --version
echo "$root/bin" >>"$GITHUB_PATH"
