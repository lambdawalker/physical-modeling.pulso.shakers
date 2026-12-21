#!/usr/bin/env bash
# Assemble an archive in the project. No plugin directory is changed.
set -eu
cd "$(dirname "$0")/.."
version=$(cat VERSION)
name="Semilla-$version-linux-x86_64"
mkdir -p dist
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
dir="$tmp/$name"
mkdir -p "$dir"/{VST3,Notices}
cp -r bin/{Semilla,SemillaMulti}-"$version".vst3 "$dir/VST3/"
cp -r README.md LICENSE Demos Screenshots docs "$dir/"
cp Source/DPF/LICENSE "$dir/Notices/DPF"
cp Source/DPF/dgl/src/pugl-upstream/COPYING "$dir/Notices/Pugl"
cp Source/vendor/pulso/common/LICENSE "$dir/Notices/Common"
cp Source/vendor/pulso/art/LICENSE "$dir/Notices/Art"
if [[ -x Source/standalone/out/Semilla ]]; then
    mkdir "$dir/Linux"
    cp Source/standalone/out/Semilla "$dir/Linux/"
    if [[ -f Source/standalone/out/Semilla.app/Contents/Resources/Notices.txt ]]; then
        cp Source/standalone/out/Semilla.app/Contents/Resources/Notices.txt "$dir/Notices/Portable.txt"
    fi
    for file in Source/standalone/out/{libSDL2-2.0.so.0,SDL-LICENSE.txt}; do
        if [[ -f "$file" ]]; then cp "$file" "$dir/Linux/"; fi
    done
fi
tar -C "$tmp" -czf "dist/$name.tar.gz" "$name"
echo "dist/$name.tar.gz"
