#!/bin/bash
# Build and test the release. Only explicitly listed files enter the ZIP.
set -euo pipefail
cd -- "$(dirname -- "$0")"
bash build.sh
/usr/bin/python3 -B test_launcher.py
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
mkdir "$tmp/BO2-Horde"
cp START-HERE.md install.sh launcher.py horde_profile.py horde.svg horde.gsc \
    horde64.dll horde.dll horde224.dll horde384.dll "$tmp/BO2-Horde/"
(cd "$tmp"; zip -Xq bo2-horde-linux.zip BO2-Horde/*)
mv "$tmp/bo2-horde-linux.zip" .
sha256sum bo2-horde-linux.zip > bo2-horde-linux.zip.sha256
