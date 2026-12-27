#!/bin/sh
# Creates RallyXtremeWidescreenFix-{EN,CZ}.zip and SHA256SUMS.txt in a new dist/v<version> folder
set -e
cd "$(dirname "$0")"
export TZ=UTC
out="$PWD/dist/v1.4"
if [ -e "$out" ]; then echo "$out already exists, move it away first"; exit 1; fi
mkdir -p "$out"
tmp=$(mktemp -d)
pack() { # language folder, zip suffix, instructions file
  mkdir "$tmp/$2"
  cp bin/RallyXtremeWidescreenFix.asi "package/$1/RallyXtremeWidescreenFix.ini" "package/$1/$3" "$tmp/$2/"
  cp LICENSE "$tmp/$2/LICENSE.txt"
  chmod 644 "$tmp/$2"/*
  touch -t 202612270000.00 "$tmp/$2"/*
  (cd "$tmp/$2" && zip -q -X "$out/RallyXtremeWidescreenFix-$2.zip" RallyXtremeWidescreenFix.asi RallyXtremeWidescreenFix.ini "$3" LICENSE.txt)
}
pack en EN README.txt
pack cs CZ NAVOD.txt
cd "$out"
if command -v sha256sum >/dev/null; then sha256sum ./*.zip; else shasum -a 256 ./*.zip; fi | sed 's| \./| |' > SHA256SUMS.txt
cat SHA256SUMS.txt
