#!/bin/bash
set -euo pipefail
cd "$(dirname "$(realpath "$0")")"
version=$(awk -F'"' '/^    version:/{print $2}' package.blood)
mkdir -p build/releases
archive="build/releases/BloodImage-$version-source.zip"
[[ ! -e $archive ]] || { echo "$archive already exists" >&2; exit 1; }
zip -q "$archive" .github/workflows/build.yml .gitattributes .gitignore *.md *.sh *.blood package.lock measurements.tsv native/*.{s,c,h,in,sh} native/windows/*.h assets/bloodimage.{svg,png} ci/{*.sh,*.c,COPYING.*,packages.sha256}
unzip -tq "$archive"
