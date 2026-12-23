#!/usr/bin/env bash
set -euo pipefail

usage() {
    cat >&2 <<'EOF'
Usage: tools/deploy-web-assets.sh WEB_ARCHIVE user@host:/remote/site/path
       tools/deploy-web-assets.sh --check WEB_ARCHIVE

WEB_ARCHIVE may be a .tar.gz/.tgz release archive or a .zip workflow artifact.

Deploys the release-owned web payload:
  install.html  installer page
  downloads/    firmware package
  web/          installer and vendor JavaScript
  SHA256SUMS    package checksum

Other website files, such as a separate manual page, are left untouched.
EOF
}

check_only=0
if [[ $# -eq 2 && "$1" == "--check" ]]; then
    check_only=1
    archive=$2
    destination=""
elif [[ $# -eq 2 ]]; then
    archive=$1
    destination=$2
else
    usage
    exit 2
fi

if [[ ! -s "$archive" ]]; then
    echo "archive not found or empty: $archive" >&2
    echo "Pass the archive's full or relative path, for example:" >&2
    echo "  ~/Downloads/<product>-web-<run>-candidate.zip" >&2
    exit 1
fi

work_dir="$(mktemp -d "${TMPDIR:-/tmp}/fm1-web-deploy.XXXXXX")"
cleanup() {
    rm -rf "$work_dir"
}
trap cleanup EXIT

case "$archive" in
    *.tar.gz|*.tgz) tar -xzf "$archive" -C "$work_dir" ;;
    *.zip) unzip -q "$archive" -d "$work_dir" ;;
    *)
        echo "unsupported archive type: $archive" >&2
        echo "Use a .tar.gz, .tgz, or .zip archive." >&2
        exit 1
        ;;
esac

shopt -s nullglob
top_level=("$work_dir"/*)
payload_dir="$work_dir"
if [[ ! -f "$payload_dir/install.html" && ${#top_level[@]} -eq 1 && -d "${top_level[0]}" ]]; then
    payload_dir="${top_level[0]}"
fi

test -s "$payload_dir/install.html"
test -s "$payload_dir/SHA256SUMS"

package_path="$(find "$payload_dir/downloads" -maxdepth 1 -type f -name '*.fwsc' -print -quit)"
installer_path="$(find "$payload_dir/web" -maxdepth 1 -type f -name '*-installer.js' -print -quit)"
test -n "$package_path"
test -s "$package_path"
test -n "$installer_path"
test -s "$installer_path"

if command -v sha256sum >/dev/null 2>&1; then
    (cd "$payload_dir" && sha256sum -c SHA256SUMS)
else
    (cd "$payload_dir" && shasum -a 256 -c SHA256SUMS)
fi

echo "Verified $(basename "$package_path")"
if [[ "$check_only" == 1 ]]; then
    echo "Archive validation complete; no upload performed."
    exit 0
fi
echo "Deploying install.html, downloads/, web/, and SHA256SUMS to $destination"
scp -r "$payload_dir/install.html" "$payload_dir/downloads" "$payload_dir/web" \
    "$payload_dir/SHA256SUMS" "$destination/"
echo "Deployment complete; other website files were not modified."
