#!/usr/bin/env bash
set -euo pipefail
publish=$(realpath "$(dirname "$0")/publish-release.sh")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
export GITHUB_REPOSITORY=example/semilla
export PATH="$work:$PATH"
cat > gh <<'MOCK'
#!/usr/bin/env bash
set -eu
if [[ $1 == api ]]; then
  [[ $2 == repos/example/semilla/releases/tags/v1.2.3 ]]
  cat response.json
  exit "${api_status:-0}"
fi
printf '%s\n' "$@" >> calls
MOCK
chmod +x gh

for file in Semilla-1.2.3-{Linux-CLAP.zip,Windows-CLAP.zip,macOS-CLAP.zip,Web-WAM.zip,Linux-VST3.zip,Linux-amd64.deb,Linux-x64.tar.gz,Windows-x64-Setup.exe,Windows-x64.zip,macOS-universal.dmg,macOS-universal.zip}; do
  echo "$file" > "$file"
done
echo '{"status":"404"}' > response.json
api_status=1 "$publish" v1.2.3
grep -Fxq create calls
grep -Fxq -- --verify-tag calls
sha256sum --check SHA256SUMS

echo '{"assets":[]}' > response.json
: > calls
"$publish" v1.2.3
diff -u <(printf '%s\n' release upload v1.2.3 --repo example/semilla Semilla-* SHA256SUMS) calls

sha256sum Semilla-* | jq -Rn '{assets: [inputs | split("  ") | {name: .[1], digest: ("sha256:" + .[0])}]}' > response.json
: > calls
"$publish" v1.2.3
diff -u <(printf '%s\n' release upload v1.2.3 --repo example/semilla SHA256SUMS) calls

sha256sum Semilla-* SHA256SUMS | jq -Rn '{assets: [inputs | split("  ") | {name: .[1], digest: ("sha256:" + .[0])}]}' > response.json
: > calls
"$publish" v1.2.3
[[ ! -s calls ]]

echo changed >> Semilla-1.2.3-Linux-amd64.deb
if "$publish" v1.2.3 2> error; then exit 1; fi
grep -q 'Refusing to overwrite' error
echo '{"status":"403"}' > response.json
if api_status=1 "$publish" v1.2.3; then exit 1; fi
[[ ! -s calls ]]
