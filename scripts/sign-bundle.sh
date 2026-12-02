#!/usr/bin/env bash
# Signs an app bundle and all code inside it with one identity, inside out: helper binaries
# (fd), libraries and plugins, frameworks, then the bundle itself.
#
#   scripts/sign-bundle.sh [--if-needed] BUNDLE.app IDENTITY
#
# IDENTITY is a code-signing identity in the keychain (its name or SHA-1), or "-" for ad hoc.
# macOS ties Files and Folders grants and Full Disk Access to the signature, so builds signed
# with one stable identity keep them; ad hoc signatures change with every build.
# With --if-needed nothing is done when the bundle already has a valid signature by that
# identity (the CMake build runs it after every build).
set -euo pipefail

if_needed=false
if [[ "${1:-}" == --if-needed ]]; then
  if_needed=true
  shift
fi
bundle=${1:?usage: sign-bundle.sh [--if-needed] BUNDLE.app IDENTITY}
identity=${2:?usage: sign-bundle.sh [--if-needed] BUNDLE.app IDENTITY}
[[ -d "$bundle/Contents" ]] || { echo "sign-bundle: $bundle is not an app bundle" >&2; exit 1; }

signed_by_identity() {
  local details
  codesign --verify --deep --strict "$bundle" 2>/dev/null || return 1
  details=$(codesign -dvv "$bundle" 2>&1) || return 1
  if [[ "$identity" == - ]]; then
    grep -q '^Signature=adhoc' <<<"$details"
  else
    grep -qxF "Authority=$identity" <<<"$details"
  fi
}

if $if_needed && signed_by_identity; then
  exit 0
fi

sign() {
  codesign --force --sign "$identity" --timestamp=none "$@"
}

contents="$bundle/Contents"
main=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$contents/Info.plist")

# Loose Mach-O files: helpers next to the executable, dylibs, plugins.
while IFS= read -r -d '' file; do
  [[ "$file" == "$contents/MacOS/$main" ]] && continue
  [[ "$file" == *.framework/* ]] && continue
  if file -b "$file" | grep -q 'Mach-O'; then
    sign "$file"
  fi
done < <(find "$contents" -type f \( -perm -u+x -o -name '*.dylib' -o -name '*.so' \) -print0)

# Frameworks, after anything they might hold.
if [[ -d "$contents/Frameworks" ]]; then
  while IFS= read -r -d '' framework; do
    sign "$framework"
  done < <(find "$contents/Frameworks" -type d -name '*.framework' -prune -print0)
fi

sign "$bundle"
