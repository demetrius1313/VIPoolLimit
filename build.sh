#!/bin/sh
# Builds VIPoolLimit.dll and the three packages. Needs zig (pip install ziglang) and zip.
set -e
cd "$(dirname "$0")"
ZIG="${ZIG:-python3 -m ziglang}"; rm -rf dist; mkdir -p dist/bin
$ZIG cc -target x86_64-windows-gnu -O2 -s -Wall -Wno-misleading-indentation -shared src/VIPoolLimit.c -o dist/bin/VIPoolLimit.dll
rm -f dist/bin/*.lib dist/bin/*.pdb
for g in 6 8 12; do
  d=dist/tmp/mods; rm -rf dist/tmp; mkdir -p $d
  cp dist/bin/VIPoolLimit.dll $d/; cp config/VIPoolLimit-${g}GB.ini $d/VIPoolLimit.ini; cp README.md README.ru.md LICENSE dist/tmp/
  (cd dist/tmp && zip -q -X -r ../VIPoolLimit-1.6.1-${g}GB.zip .)
done
rm -rf dist/tmp; ls -l dist dist/bin
