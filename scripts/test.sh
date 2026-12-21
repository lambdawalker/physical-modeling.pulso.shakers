#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
v=$(cat VERSION)
mkdir -p Source/build-check
flags=(-O2 -std=c++20 -Wall -Wextra -Werror -ISource -ISource/vendor/pulso/common/include -fno-fast-math)
"${CXX:-g++}" "${flags[@]}" Source/tests/engine.cpp -o Source/build-check/engine
Source/build-check/engine
"${CXX:-g++}" "${flags[@]}" -fPIC -shared -DDISTRHO_PLUGIN_TARGET_STATIC -DDGL_USE_FILE_BROWSER \
    -ISource/DPF/distrho Source/Semilla.cpp Source/vendor/pulso/common/web/bridge.cpp \
    -o Source/build-check/adapter.so
python3 Source/tests/adapter.py "$(pwd)/Source/build-check/adapter.so"
"${CXX:-g++}" "${flags[@]}" -ISource/DPF/distrho/src Source/tests/buses.cpp -ldl -o Source/build-check/buses
Source/build-check/buses bin/Semilla-$v.vst3/Contents/x86_64-linux/Semilla-$v.so \
                         bin/SemillaMulti-$v.vst3/Contents/x86_64-linux/SemillaMulti-$v.so
if [[ -f Source/standalone/font.inc ]]; then
    "${CXX:-g++}" "${flags[@]}" -Wno-unused-function Source/tests/portable.cpp -o Source/build-check/portable
    Source/build-check/portable
fi
