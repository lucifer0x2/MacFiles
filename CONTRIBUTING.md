# Contributing

MacFiles rewrites GNOME Nautilus for macOS in C++20, Qt 6 and QML. Upstream Nautilus is the
reference for behavior and look; no upstream source is ported line by line.

Agents working in this repository follow `AGENTS.md`. The rules below are the ones that apply to
every contributor, human or agent.

## Setup

Requirements: macOS, Xcode command line tools, CMake 3.21+, Ninja, Qt 6.9 or newer
(`qtbase`, `qtdeclarative`, `qtsvg`).

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build
ctest --test-dir build --output-on-failure
open build/MacFiles.app
```

Once per Mac, create the local code-signing identity every build is signed with, so macOS
keeps the folder access it granted across rebuilds (README, "Signing"):

```bash
scripts/create-signing-identity.sh
```

Enable the commit hook once per clone:

```bash
git config core.hooksPath .githooks
```

## Before you write code

- Read `docs/ARCHITECTURE.md`. Decide which layer the change belongs to and which files it
  creates or changes before you start.
- Check `docs/REJECTED-APPROACHES.md` (when it exists) before adding a dependency, toolkit or
  storage design. Reintroducing a rejected approach needs the maintainer's approval.
- For a visual change, compare with upstream Nautilus on Linux. macOS conventions win in three
  places only: native window buttons on the left, the system menu bar, and keyboard
  shortcuts/scrolling.

## Code organization

- `src/core`: logic with no UI and no platform headers.
- `src/theme`: reads theme files and exposes tokens.
- `src/platform/macos`: Objective-C++; the only place that includes AppKit.
- `qml`: UI only. It talks to C++ through models and controller objects.

Dependencies point downward only. Keep modules focused, with small, explicit public APIs:

- Over 500 lines in one file: consider splitting. Over 1000 lines: needs a concrete reason.
  Line count is not a hard limit, and files are not split only to hit a number.
- Business logic goes into services, reusable functions into utilities, UI pieces into
  components.
- Refactor when responsibilities are mixed. Keep behavior and public interfaces, avoid circular
  dependencies, and update imports and tests after a split.

## Themes

- Every color, radius and duration in QML comes from the `Theme` singleton. Do not write literal
  colors in components.
- A new visual need means a new token: add it to `src/theme/ThemeTokens.cpp`, to both built-in
  themes in `themes/`, to `qml/Theme.qml` and to `docs/THEMES.md`.
- A change to the theme file format is a compatibility change: bump `formatVersion`, keep reading
  the old version, and update `docs/THEMES.md` and `tests/`.

## Icons

- Icons are unmodified upstream GNOME files in `assets/icons`. Do not redraw or edit them.
- Take a missing icon from adwaita-icon-theme or Nautilus, keep its file name, add it to the
  `icons` resource in `CMakeLists.txt` and record the source in `assets/icons/README.md`.

## Checks

- Verify the area you changed, and report a check as passed only after running it.
- C++ logic needs a Qt Test case in `tests/`. Tests never touch the real `~/.macfiles` or the
  real Trash; they use a temporary directory and a fake Trash.
- UI behavior (selection, keyboard, drops) needs a case in `tests/tst_ui.cpp` or its area file (`tst_ui_dialogs`, `tst_ui_navigation`, `tst_ui_search`), which drive the
  real QML offscreen. Check looks in the running app with a light and a dark theme, and switch
  between them once to see the transition.
- Run `scripts/check-public-content.sh` before you finish. The pre-commit hook runs it on staged
  files and blocks the commit when it finds something. Do not bypass it with `--no-verify`.

## Repository content

- **English only.** Docs, code comments, test strings, fixtures, sample content and commit
  messages are in English.
- **No private data.** This is a public repository. Do not commit people's names, usernames or
  emails, machine or host names, private IPs, local absolute paths (`/Users/<name>/`,
  `/home/<name>/`, `/Volumes/`), names of clients or private repositories, secrets, or file
  listings from a real home directory. Use synthetic fixtures and placeholders such as `$HOME`,
  `$TMPDIR` and `<repo root>`. Names that must never appear go in the untracked
  `.private-patterns` file, one regex per line.
- Commit source, tests and docs only. Build output and generated logs stay out of git.

## Commits and pull requests

- One logical change per commit, with a short imperative subject (`Add grid view model`).
- Say what changed and how you verified it in the pull request description. Add screenshots for
  UI changes, in light and dark.
- Do not rewrite or discard other people's work (reset, force-push to shared branches).

## Licence

Contributions are licensed under GPL-3.0-or-later, the licence of upstream Nautilus. Adwaita
assets keep their upstream licence notices. Do not paste code from projects with an incompatible
licence.
