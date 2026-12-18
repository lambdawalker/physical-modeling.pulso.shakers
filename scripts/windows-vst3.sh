#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/../Source"
exec vendor/pulso/common/tools/build/windows-vst3.sh
