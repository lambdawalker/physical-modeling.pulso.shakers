#!/usr/bin/env bash
# Run on macOS with the portable app ZIP and generated editor includes.
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
installer="$stage/disk/Install Semilla.app"
payload="$installer/Contents/Resources/Payload"
mkdir -p "$payload" "$installer/Contents/MacOS"
ditto -x -k "dist/Semilla-$v-macOS-universal.zip" "$stage/portable"
mv "$stage/portable/Semilla.app" "$payload/"
app="$payload/Semilla.app"
lipo "$app/Contents/MacOS/Semilla" -verify_arch x86_64 arm64
framework="$app/Contents/Frameworks/SDL2.framework"
lipo "$framework/Versions/A/SDL2" -verify_arch x86_64 arm64
codesign --force --sign - "$framework"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"

export MACOSX_DEPLOYMENT_TARGET=11.0
for arch in arm64 x86_64; do
  for multi in 0 1; do
    make -C Source -j3 vst3 clap-versioned PORTABLE_UI=1 MULTI="$multi" NOOPT=true \
      CC=clang CXX=clang++ CFLAGS="-arch $arch" CXXFLAGS="-arch $arch" \
      BUILD_DIR_SUFFIX="-$arch" DPF_TARGET_DIR="../bin/$arch"
  done
  swiftc -O -target "$arch-apple-macosx11.0" packaging/Installer.swift -o "$stage/setup-$arch"
done
for name in Semilla SemillaMulti; do
  name="$name-$v"
  bundle="$payload/$name.vst3"
  ditto "bin/arm64/$name.vst3" "$bundle"
  binary="$bundle/Contents/MacOS/$name"
  lipo -create bin/{arm64,x86_64}/"$name.vst3/Contents/MacOS/$name" -output "$binary"
  lipo "$binary" -verify_arch x86_64 arm64
  plutil -replace CFBundleVersion -string "$v" "$bundle/Contents/Info.plist"
  plutil -replace CFBundleIdentifier -string "music.semilla.$name.vst3" "$bundle/Contents/Info.plist"
  codesign --force --sign - "$bundle"
  codesign --verify --strict "$bundle"
done
for name in Semilla SemillaMulti; do
  bundle="$payload/$name-$v.clap"
  ditto "bin/arm64/$name-$v.clap" "$bundle"
  binary="$bundle/Contents/MacOS/$name-$v"
  lipo -create bin/{arm64,x86_64}/"$name-$v.clap/Contents/MacOS/$name-$v" -output "$binary"
  lipo "$binary" -verify_arch x86_64 arm64
  plutil -replace CFBundleVersion -string "$v" "$bundle/Contents/Info.plist"
  plutil -replace CFBundleIdentifier -string "music.pulso.$name-$v.clap" "$bundle/Contents/Info.plist"
  codesign --force --sign - "$bundle"
  codesign --verify --strict "$bundle"
done
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Semilla --platform macos --directory "$payload"
lipo -create "$stage"/setup-{arm64,x86_64} -output "$installer/Contents/MacOS/Setup"
plist="$installer/Contents/Info.plist"
plutil -create xml1 "$plist"
plutil -insert CFBundleIdentifier -string music.semilla.setup "$plist"
plutil -insert CFBundleName -string "Install Semilla" "$plist"
plutil -insert CFBundleExecutable -string Setup "$plist"
plutil -insert CFBundlePackageType -string APPL "$plist"
plutil -insert CFBundleVersion -string "$v" "$plist"
codesign --force --sign - "$installer"
codesign --verify --deep --strict "$installer"
hdiutil create -quiet -ov -volname "Semilla $v" -srcfolder "$stage/disk" -format UDZO \
  "dist/Semilla-$v-macOS-universal.dmg"
