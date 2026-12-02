#!/usr/bin/env bash
# Fails when a source file includes a header from a layer it may not depend on
# (docs/ARCHITECTURE.md, "Layers"). Registered as the CTest test `check_layers`.
#
#   scripts/check-layers.sh [--root DIR] [--qt-headers DIR] [--qt-libs DIR]
#
# Layers under src/ and what each may include:
#   core      src/core/*            core; Qt Core and Qt Concurrent
#   theme     src/theme/*           theme; Qt Core and Qt Gui
#   platform  src/platform/macos/*  platform; Qt Core, Qt Gui and the Apple frameworks
#   ui        src/*  (the rest)     every layer below; any Qt module
#   app       src/main.cpp          everything
# Apple framework headers (AppKit, Cocoa, Foundation, ...) and `#import` appear only in platform.
# Qt headers are looked up in the Qt installation to find their module; the directories come from
# CMake, or from `qtpaths` when run by hand. Needs bash 3.2, grep and sed.
set -euo pipefail

root=""
qt_headers=""
qt_libs=""
while (($#)); do
  case "$1" in
    --root) root=$2; shift 2 ;;
    --qt-headers) qt_headers=$2; shift 2 ;;
    --qt-libs) qt_libs=$2; shift 2 ;;
    *) echo "check-layers: unknown argument $1" >&2; exit 2 ;;
  esac
done
[[ -n "$root" ]] || root=$(cd "$(dirname "$0")/.." && pwd)
src="$root/src"
[[ -d "$src" ]] || { echo "check-layers: no src folder under $root" >&2; exit 2; }

if [[ -z "$qt_headers" || -z "$qt_libs" ]]; then
  qtpaths=$(command -v qtpaths6 || command -v qtpaths || true)
  [[ -n "$qtpaths" ]] || { echo "check-layers: pass --qt-headers/--qt-libs or put qtpaths on PATH" >&2; exit 2; }
  [[ -n "$qt_headers" ]] || qt_headers=$("$qtpaths" --query QT_INSTALL_HEADERS)
  [[ -n "$qt_libs" ]] || qt_libs=$("$qtpaths" --query QT_INSTALL_LIBS)
fi

apple_frameworks=" AppKit Cocoa Foundation CoreFoundation CoreServices ApplicationServices Carbon CoreGraphics QuartzCore UniformTypeIdentifiers objc "

layer_of() { # repo-relative path -> layer name
  case "$1" in
    src/core/*) echo core ;;
    src/theme/*) echo theme ;;
    src/platform/macos/*) echo platform ;;
    src/main.cpp) echo app ;;
    src/*) echo ui ;;
    *) echo outside ;;
  esac
}

may_include_layer() { # from-layer to-layer
  case "$1" in
    core | theme | platform) [[ "$2" == "$1" ]] ;;
    ui) [[ "$2" != app && "$2" != outside ]] ;;
    app) [[ "$2" != outside ]] ;;
    *) return 1 ;;
  esac
}

qt_modules_for() { # layer -> allowed Qt modules, or "*" for any
  case "$1" in
    core) echo "QtCore QtConcurrent" ;;
    theme | platform) echo "QtCore QtGui" ;;
    *) echo "*" ;;
  esac
}

qt_header_in() { # header module -> true when the module ships that header
  local dir
  for dir in "$qt_headers/$2" "$qt_libs/$2.framework/Headers"; do
    [[ -f "$dir/$1" ]] && return 0
  done
  return 1
}

failures=0
fail() { echo "  $1" >&2; failures=$((failures + 1)); }

# Every C++/Objective-C++ file under src, with its include and import lines.
while IFS= read -r file; do
  rel=${file#"$root"/}
  layer=$(layer_of "$rel")
  dir=$(dirname "$file")
  while IFS= read -r line; do
    lineno=${line%%:*}
    text=${line#*:}
    where="$rel:$lineno"
    directive=$(sed -E 's/^[[:space:]]*#[[:space:]]*(include|import).*/\1/' <<< "$text")
    target=$(sed -E 's/^[[:space:]]*#[[:space:]]*(include|import)[[:space:]]*["<]([^">]+)[">].*/\2/' <<< "$text")
    opener=$(sed -E 's/^[[:space:]]*#[[:space:]]*(include|import)[[:space:]]*(["<]).*/\2/' <<< "$text")
    [[ "$target" != "$text" ]] || continue  # computed include: nothing to check

    if [[ "$directive" == import && "$layer" != platform ]]; then
      fail "$where: #import outside src/platform/macos: $target"
    fi

    if [[ "$opener" == '"' ]]; then
      # Quoted include: resolve next to the file, then against src/ (the include root).
      case "$target" in moc_* | *.moc) continue ;; esac
      if [[ -f "$dir/$target" ]]; then
        resolved="$dir/$target"
      elif [[ -f "$src/$target" ]]; then
        resolved="$src/$target"
      else
        fail "$where: cannot resolve \"$target\""
        continue
      fi
      resolved=$(cd "$(dirname "$resolved")" && pwd)/$(basename "$resolved")
      to=$(layer_of "${resolved#"$root"/}")
      may_include_layer "$layer" "$to" || fail "$where: $layer includes $to header \"$target\""
      continue
    fi

    # Angle include: Apple frameworks, then Qt modules; anything else is the standard library.
    first=${target%%/*}
    if [[ "$apple_frameworks" == *" $first "* && "$target" == */* ]]; then
      [[ "$layer" == platform ]] || fail "$where: $layer includes Apple framework <$target>"
      continue
    fi
    allowed=$(qt_modules_for "$layer")
    [[ "$allowed" != "*" ]] || continue
    if [[ "$target" == Qt*/* ]]; then
      [[ " $allowed " == *" $first "* ]] || fail "$where: $layer includes <$target> from $first"
    elif [[ "$target" == Q* ]]; then
      found=""
      for module in $allowed; do
        if qt_header_in "$target" "$module"; then found=$module; break; fi
      done
      [[ -n "$found" ]] || fail "$where: $layer includes <$target>, not in $allowed"
    fi
  done < <(grep -nE '^[[:space:]]*#[[:space:]]*(include|import)[[:space:]]*["<]' "$file" || true)
done < <(find "$src" -type f \( -name '*.h' -o -name '*.hpp' -o -name '*.cpp' -o -name '*.mm' -o -name '*.m' \) | sort)

if ((failures)); then
  echo "check-layers: $failures include(s) cross a layer boundary (see docs/ARCHITECTURE.md, \"Layers\")." >&2
  exit 1
fi
echo "check-layers: ok"
