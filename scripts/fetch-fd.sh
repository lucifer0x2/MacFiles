#!/usr/bin/env bash
# Downloads the fd release this app searches with and puts its binary and licences in OUTDIR.
#
#   scripts/fetch-fd.sh OUTDIR [ARCH...]    # ARCH: arm64 and/or x86_64; default: this machine
#
# The version and the SHA-256 of every archive are pinned below; an archive whose digest
# differs is refused. With two architectures the binaries are joined into one universal binary.
# Run by CMake at build time; nothing is downloaded again while OUTDIR holds this version.
set -euo pipefail

version=10.5.2
digest_for() {
  case "$1" in
    aarch64-apple-darwin) echo 81bf98a16d3d7230e4a9123fcede243d71ea31a577113476ed43f1cdf4773162 ;;
    x86_64-apple-darwin) echo 0f02e6000a8c896cd254cf4dccc7da1e604e77a32c6783609eed5e4cb07785e3 ;;
  esac
}

outdir=${1:?usage: fetch-fd.sh OUTDIR [ARCH...]}
shift
archs=("$@")
((${#archs[@]})) || archs=("$(uname -m)")

stamp="$outdir/VERSION"
if [[ -x "$outdir/fd" && -f "$stamp" && "$(cat "$stamp")" == "$version ${archs[*]}" ]]; then
  touch "$outdir/fd" # newer than this script, so the build does not ask again
  exit 0
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
binaries=()
for arch in "${archs[@]}"; do
  case "$arch" in
    arm64 | aarch64) target=aarch64-apple-darwin ;;
    x86_64) target=x86_64-apple-darwin ;;
    *) echo "fetch-fd: unsupported architecture '$arch'" >&2; exit 1 ;;
  esac
  name="fd-v$version-$target"
  archive="$work/$name.tar.gz"
  curl --proto '=https' --tlsv1.2 -fsSL -o "$archive" \
    "https://github.com/sharkdp/fd/releases/download/v$version/$name.tar.gz"
  actual=$(shasum -a 256 "$archive" | cut -d' ' -f1)
  if [[ "$actual" != "$(digest_for "$target")" ]]; then
    echo "fetch-fd: digest mismatch for $name.tar.gz ($actual)" >&2
    exit 1
  fi
  mkdir "$work/$target"
  tar -xzf "$archive" -C "$work/$target"
  binaries+=("$work/$target/$name/fd")
  licences="$work/$target/$name"
done

mkdir -p "$outdir/licenses"
if ((${#binaries[@]} > 1)); then
  lipo -create -output "$outdir/fd" "${binaries[@]}"
else
  cp "${binaries[0]}" "$outdir/fd"
fi
chmod 755 "$outdir/fd"
cp "$licences"/LICENSE-* "$outdir/licenses/"
echo "$version ${archs[*]}" > "$stamp"
