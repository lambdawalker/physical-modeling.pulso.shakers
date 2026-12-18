#!/usr/bin/env bash
# Build a redistributable, SDK-inclusive source bundle from pinned Git objects.
# The software renderer needs only stb from the graphics SDK.
set -euo pipefail
cd "$(dirname "$0")/.."
name="Semilla-$(cat VERSION)-source"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p dist "$stage/$name"
git archive HEAD | tar -xf - -C "$stage/$name"
for sub in Source/DPF Source/DPF/dgl/src/pugl-upstream Source/vendor/{pulso/common,pulso/art,bgfx,bimg,bx}; do
    repo=.
    path=$sub
    if [[ $sub == Source/DPF/* ]]; then repo=Source/DPF; path=${sub#Source/DPF/}; fi
    pin=$(git -C "$repo" rev-parse "HEAD:$path")
    test "$(git -C "$sub" rev-parse HEAD)" = "$pin"
    printf '%s  %s\n' "$pin" "$sub" >> "$stage/$name/Dependencies.txt"
    files=()
    case "$sub" in
        */bgfx) files=(LICENSE 3rdparty/stb);;
        */bx|*/bimg) files=(LICENSE);;
    esac
    mkdir -p "$stage/$name/$sub"
    git -C "$sub" archive "$pin" "${files[@]}" | tar -xf - -C "$stage/$name/$sub"
done
tar -C "$stage" -czf "dist/$name.tar.gz" "$name"
echo "dist/$name.tar.gz"
