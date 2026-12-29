#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
bash ./build-mac.sh build
case "$(uname -m)" in arm64) arch=arm64;; x86_64) arch=x64;; *) exit 1;; esac
slug="$(jq -r .slug plugin.json)"
version="$(jq -r .version plugin.json)"
file="$slug-$version-mac-$arch.vcvplugin"
test -s "dist/$file"
zstd -t "dist/$file"
name="ANN-$version-mac-$arch"
mkdir "dist/$name"
cp "dist/$file" ANN-Guide.html README.md LICENSE "dist/$name/"
(cd dist && /usr/bin/zip -qr "$name.zip" "$name" && /usr/bin/unzip -tq "$name.zip")
printf '\nShare this file with testers using the same Rack architecture\n%s/dist/%s.zip\n' "$PWD" "$name"
