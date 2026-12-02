#!/usr/bin/env bash
# Makes a self-contained, signed copy of the app and a disk image of it.
#
#   scripts/package.sh BUILD_DIR [IDENTITY]
#
# Run it through CMake (`cmake --build build --target package_app`), which passes the identity
# the build signs with; without IDENTITY the bundle is signed ad hoc. Steps: copy
# BUILD_DIR/MacFiles.app to BUILD_DIR/package, put Qt inside it with macdeployqt, check that the
# licence notices are in Contents/Resources/licenses, sign every piece of code with
# scripts/sign-bundle.sh, check the signature with
# `codesign --verify --deep --strict`, then write BUILD_DIR/package/MacFiles-<version>.dmg
# (a .zip when a disk image cannot be made). Notarization is not done here: it needs an Apple
# Developer ID; see README, "Signing".
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "${1:?usage: package.sh BUILD_DIR [IDENTITY]}" && pwd)
identity=${2:--}

app="$build/MacFiles.app"
[[ -d "$app" ]] || { echo "package: build the app first ($app is missing)" >&2; exit 1; }
deployqt=$(command -v macdeployqt || true)
if [[ -z "$deployqt" ]] && command -v brew >/dev/null; then
  deployqt="$(brew --prefix)/bin/macdeployqt"
fi
[[ -x "$deployqt" ]] || { echo "package: macdeployqt not found; put Qt's bin folder on PATH" >&2; exit 1; }

out="$build/package"
staged="$out/MacFiles.app"
rm -rf "$out"
mkdir -p "$out"
ditto "$app" "$staged"

# Qt's frameworks, plugins and the QML modules the UI imports. Signing comes after, once.
"$deployqt" "$staged" -qmldir="$root/qml" -verbose=1

# The licence notices the build puts in the bundle (CMakeLists.txt, "bundled_licenses" and fd's).
licenses="$staged/Contents/Resources/licenses"
for notice in MacFiles/LICENSE adwaita-fonts/LICENSE.adwaita-fonts \
    adwaita-icon-theme/COPYING.adwaita-icon-theme nautilus-icons/NOTICE.nautilus-icons; do
  [[ -s "$licenses/$notice" ]] || { echo "package: licence notice missing: $notice" >&2; exit 1; }
done
[[ -n "$(ls -A "$licenses/fd" 2>/dev/null)" ]] || { echo "package: fd's licences are missing" >&2; exit 1; }

bash "$root/scripts/sign-bundle.sh" "$staged" "$identity"
codesign --verify --deep --strict --verbose=2 "$staged"

version=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$staged/Contents/Info.plist")
dmg="$out/MacFiles-$version.dmg"
if hdiutil create -volname MacFiles -srcfolder "$staged" -ov -format UDZO "$dmg" >/dev/null; then
  echo "Wrote ${dmg#"$build/"}"
else
  zip="$out/MacFiles-$version.zip"
  ditto -c -k --keepParent "$staged" "$zip"
  echo "No disk image could be made; wrote ${zip#"$build/"}"
fi
