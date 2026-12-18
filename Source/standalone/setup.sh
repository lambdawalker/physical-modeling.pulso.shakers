#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
exec ../vendor/pulso/common/tools/build/setup.sh
