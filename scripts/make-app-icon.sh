#!/usr/bin/env bash
# Builds the app icon, packaging/MacFiles.icns, from upstream Nautilus's app icon
# (assets/icons/org.gnome.Nautilus.svg, unmodified; source in assets/icons/README.md).
#
#   scripts/make-app-icon.sh [PNG_DIR]
#
# The SVG is rendered by AppKit (scripts/render-svg.swift) at every size an .icns holds, then
# joined by iconutil. Both come with the Xcode command line tools. Give PNG_DIR to keep the
# rendered PNGs for a look; by default they go to a temporary folder. The .icns is kept in the
# repository, so a build does not need to run this; run it again when the SVG changes.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
svg="$root/assets/icons/org.gnome.Nautilus.svg"
icns="$root/packaging/MacFiles.icns"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
iconset="$work/MacFiles.iconset"
mkdir -p "$iconset"

# name:pixels, as iconutil expects them.
sizes=(16x16:16 16x16@2x:32 32x32:32 32x32@2x:64 128x128:128 128x128@2x:256
       256x256:256 256x256@2x:512 512x512:512 512x512@2x:1024)
args=()
for entry in "${sizes[@]}"; do
  args+=("$iconset/icon_${entry%%:*}.png" "${entry##*:}")
done
swift "$root/scripts/render-svg.swift" "$svg" "${args[@]}"

iconutil -c icns -o "$icns" "$iconset"
if (($#)); then
  mkdir -p "$1"
  cp "$iconset"/*.png "$1"/
fi
echo "Wrote ${icns#"$root/"}"
