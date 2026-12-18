#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
target=${1:-linux}
if [[ $target == linux && -z "${DEPS:-}" ]]; then
    # Keep the quick native build with system SDL and Cairo.
    mkdir -p out
    read -ra flags <<<"$(pkg-config --cflags --libs cairo sdl2)"
    "${CXX:-g++}" -O2 -std=c++20 -fno-fast-math -DSEMILLA_SYSTEM_CAIRO -I../vendor/pulso/common/include main.cpp "${flags[@]}" -o out/Semilla
    exit 0
fi
exec ../vendor/pulso/common/tools/build/standalone.sh Semilla "$target" --fonts-only
