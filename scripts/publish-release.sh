#!/usr/bin/env bash
# Run from the directory containing the downloaded release artifacts.
set -euo pipefail
tag=${1:?Expected a release tag}
[[ $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "Invalid release tag: $tag" >&2; exit 1; }
repo=${GITHUB_REPOSITORY:?}
packages=()
for suffix in Linux-CLAP.zip Linux-VST3.zip Linux-amd64.deb Linux-x64.tar.gz Web-WAM.zip \
              Windows-CLAP.zip Windows-x64-Setup.exe Windows-x64.zip macOS-CLAP.zip macOS-universal.dmg macOS-universal.zip; do
  file="Semilla-${tag#v}-$suffix"
  packages+=("$file")
  [[ -s $file ]] || { echo "Missing or empty package: $file" >&2; exit 1; }
done
sha256sum "${packages[@]}" > SHA256SUMS

if ! release=$(gh api "repos/$repo/releases/tags/$tag"); then
  # A permissions or network failure must not be treated as a missing release.
  jq -e '.status == "404"' <<<"$release" >/dev/null || exit 1
  gh release create "$tag" --repo "$repo" --verify-tag \
    --title "Semilla $tag" --generate-notes \
    --notes 'Installers for Windows x64, Debian/Ubuntu amd64 and universal macOS include the standalone app and stereo and Multi VST3 and CLAP plug-ins. Browser/WAM and CLAP-only ZIPs are also available. Choose a folder scanned by your DAW. Windows is unsigned and macOS is ad hoc signed and unnotarized. See the project documentation for installation instructions.' \
    "${packages[@]}" SHA256SUMS
  exit 0
fi

# Preflight the entire set before changing a published release.
missing=()
for file in "${packages[@]}" SHA256SUMS; do
  digest=$(jq -r --arg name "$file" '.assets[] | select(.name == $name) | .digest // "unknown"' <<<"$release")
  if [[ -z $digest ]]; then
    missing+=("$file")
  elif [[ $digest != "sha256:$(sha256sum "$file" | cut -d' ' -f1)" ]]; then
    echo "Existing $tag asset $file has a different or unavailable digest. Refusing to overwrite it." >&2
    exit 1
  fi
done
if (( ${#missing[@]} )); then
  gh release upload "$tag" --repo "$repo" "${missing[@]}"
else
  echo "All assets for $tag already match."
fi
