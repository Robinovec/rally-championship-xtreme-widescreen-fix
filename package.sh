#!/bin/sh
# Creates dist/RallyXtremeWidescreenFix-{EN,CZ}.zip and dist/SHA256SUMS.txt
set -e
cd "$(dirname "$0")"
export TZ=UTC
rm -rf dist
mkdir -p dist
pack() { # language folder, zip suffix, instructions file
  d="dist/tmp-$2"
  mkdir "$d"
  cp bin/RallyXtremeFixCZ.asi "package/$1/RallyXtremeFixCZ.ini" "package/$1/$3" "$d/"
  cp LICENSE "$d/LICENSE.txt"
  chmod 644 "$d"/*
  touch -t 202612201922.00 "$d"/*
  (cd "$d" && zip -q -X "../RallyXtremeWidescreenFix-$2.zip" RallyXtremeFixCZ.asi RallyXtremeFixCZ.ini "$3" LICENSE.txt)
  rm -r "$d"
}
pack en EN README.txt
pack cs CZ NAVOD.txt
cd dist
if command -v sha256sum >/dev/null; then sha256sum ./*.zip; else shasum -a 256 ./*.zip; fi | sed 's| \./| |' > SHA256SUMS.txt
cat SHA256SUMS.txt
