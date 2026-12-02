# MacFiles — working rules for agents

This file is loaded into every session (Codex, Claude Code), so it holds only rules, current status and references.
The active log is `docs/agents/LOG.md`; rejected technologies are listed in `docs/REJECTED-APPROACHES.md` (create it with the first rejected approach).
Rules adapted from the FAgent project's `AGENTS.md`; human contributors read `CONTRIBUTING.md`, which repeats the shared ones.

## Working rules

- Read "Current status" below and `docs/ARCHITECTURE.md` before implementing. Upstream GNOME Nautilus is the reference for behavior and look; this project is a rewrite in C++/Qt 6/QML, not a source port.
- Codex: hand each implementation task to a new subsession (separate chat); the main session only coordinates and accepts, and workers do not start further sessions. Claude Code keeps using subagents.
- Handoff: goal, scope, workspace/branch, AC, how to verify, outputs and authority. Codex uses `create_thread`; do not fork history or change model/effort on your own; do not reuse finished sessions.
- Use `rg`/`rg --files` and read through the shell; use `apply_patch` to edit code. Do not use Python for routine text operations. Exclude .git, build from searches.
- Prefer explicit RTK where supported (`rtk ls`, `rtk git status`); use raw output for diffs, debugging and evidence. Do not enable hooks/proxy/experimental features on your own. See `~/.codex/RTK.md`.
- Codex: while a worker runs, wait only with `wait_threads`; do not read/edit/review source or comment midway; accept after handoff. Handle user steering when it arrives.
- Verify exactly the changed area; record a pass only after running it (`cmake --build build && ctest --test-dir build`). UI behavior gets a case in `tests/tst_ui*.cpp` (by area: `tst_ui`, `_dialogs`, `_navigation`, `_search`; offscreen, no window); looks are checked in the running app, in a light and a dark theme.
- Other instances of the app may be running and belong to the user. Start a test instance with its own `HOME` and `MACFILES_SETTINGS=<file>` (macOS keeps preferences outside `HOME`), act only on that process id, and stop it by id, never by name.
- Version only source, tests, conclusion reports and rerun commands; build output and generated logs must be ignored, never committed.
- Do not write demo or test data into the real `~/.macfiles`; tests use a temporary directory (`QTemporaryDir`) and pass it to the code under test.
- Write to `docs/agents/LOG.md` at each assignment, result, blocker found and before stopping (format under "Log and memory"). Never put secrets or the user's private data into the repository.
- **English only (user rule).** Everything committed is in English: docs, logs, reports, code comments, test strings, fixtures, sample content and commit messages. Talking to the user in another language is fine; repository content is not.
- **Public repository — no private data (user rule, blocking).** Never write into it: names of clients, other products or private repos and their paths; people's names, usernames, emails, machine or Tailscale host names, private IPs; local absolute paths (`/Users/<name>/`, `/home/<name>/`, `/Volumes/`, `/var/folders/`); credential locations; secrets; file names or folder listings taken from a real home directory. Use synthetic fixtures and placeholders (`<repo root>`, `$HOME`, `$TMPDIR`). Machine notes go in the untracked `CLAUDE.local.md`; names to block go in the untracked `.private-patterns`. Run `scripts/check-public-content.sh` before finishing; the pre-commit hook (`git config core.hooksPath .githooks`) runs it (plus gitleaks when installed) on staged files and blocks the commit. Never bypass it (`--no-verify`) or weaken it without the user's approval.
- **Licence.** The project is GPL-3.0-or-later because it follows upstream Nautilus. Adwaita assets (icons, fonts, palette) keep their upstream licence notices. Do not paste code from projects with an incompatible licence.
- Before adding a dependency, toolkit, renderer or storage design, read `docs/REJECTED-APPROACHES.md` when it exists; do not reintroduce a rejected approach without the user's approval.
- Do not reset/checkout/stash or discard other people's changes; push only when the user asks.

## Project rules

- Layers: `src/core` (no UI, no platform headers), `src/theme` (theme files to colors), `src/platform/macos` (Objective-C++, the only place that includes AppKit), `qml` (UI only; talks to C++ through models and controller objects). Dependencies point downward only.
- Every color, radius and duration in QML comes from the `Theme` singleton. No literal colors in components; a new visual need means a new token in `src/theme/ThemeTokens.cpp`, both built-in themes and `docs/THEMES.md`.
- Icons are unmodified upstream GNOME files (`assets/icons`); do not redraw or edit them. Take a missing icon from adwaita-icon-theme or Nautilus and record it in `assets/icons/README.md`.
- File operations never delete: what they remove or replace goes to the Trash, so undo stays possible. Tests inject a fake Trash (`FileOperations::setTrashFunction`). Exceptions (user, 2026-12-02): Empty Trash, confirmed first, done by Finder (`TrashBin`), faked in tests; a move to another volume removes the original only after a complete copy.
- File drags use the native session in `src/platform/macos/FileDrag.mm`. Do not go back to `QDrag` or the QML `Drag` type: both block the next drag for seconds and cannot size the image for Retina (see `docs/ARCHITECTURE.md`).
- Paths from drops or the clipboard go through `core::fs::normalized` before any file operation. A trailing slash once made a drop treat the destination folder itself as a conflict.
- New overlays (dialogs, menus) must be added to `overlayUp` in `qml/Main.qml`; an item on top does not stop pointer handlers underneath.
- Hover, press and selection feedback appears instantly; only fade-outs are animated (`qml/components/StateLayer.qml`). Do not put a `Behavior` on a control's own state color.
- Theme file format changes are compatibility changes: bump `formatVersion`, keep reading the old version, update `docs/THEMES.md` and the tests.
- macOS conventions win in three places: native window buttons on the left, the system menu bar, and keyboard shortcuts/scrolling. Everything else follows Nautilus.

## Modular Architecture Rules

- Prefer modules with clear responsibilities; follow the existing architecture, with small, explicit public APIs.
- Before a feature: survey the structure, define responsibility boundaries and the files to create/change; split when it makes the code clearer, and keep related logic together.
- Over 500 lines: consider splitting, not mandatory. Over 1000 lines: needs a concrete reason. Line count is not a hard acceptance limit.
- Avoid creating abstractions or small files only to hit a line count.
- Move business logic into services, reusable functions into utilities, types/interfaces where useful, UI pieces into components and stateful UI logic into controller objects.
- Refactor when responsibilities are mixed or the structure is hard to follow; keep behavior and public interfaces, avoid circular dependencies; update imports/tests after splitting.
- Acceptance: review responsibilities and sizes; explain any file over 1000 lines; run the relevant checks.
- Applies to every handoff.

## Log and memory

- `AGENTS.md` holds only rules, current status and references. Budget ≤120 lines / ≤10 KB; check `wc -l -c AGENTS.md` before ending a session.
- "Current status" is at most ~10 lines and is **replaced** when the status changes, not appended to. No PIDs in `AGENTS.md`.
- Assignments, results, blockers and stop points go into `docs/agents/LOG.md` (append-only): one dated heading per task (`### <task> — YYYY-MM-DD`), a few lines per write, only decisions, final results, blockers and report links.
- Do not copy content already in reports, test output or git history; no intermediate numbers. Long technical detail belongs in the task's docs, not the log.
- When `LOG.md` passes ~300 lines: delete closed entries. If a closed entry records a technology or approach that was tried and dropped, first add one line for it to `docs/REJECTED-APPROACHES.md`.
- Memory outside the repo (the Claude Code memory folder, `~/.codex/memories`, global CLAUDE.md/AGENTS.md files) stores only pointers or facts needed across sessions; never copy the repo log there.

## Current status — 2026-12-02

- MacFiles: a C++20 / Qt 6 / QML rewrite of GNOME Nautilus for macOS.
- Done: app shell, themes, upstream icons, file operations with undo/redo, selection, native drag and drop, context menu, grid and list views, sorting, type icons, image thumbnails, offscreen UI tests; groups 7, 8 (no translations), 9, 12 on `feat/roadmap-7-8-9-12`.
- In progress (`docs/ROADMAP.md`): 4 navigation (left: tabs, windows, Recent, Starred, network), 5 search (fd, `scripts/fetch-fd.sh`; left: Stop, custom dates), 6 Properties.
- Open: drag picture shows only the grabbed item for a multi-selection; no auto-scroll while dragging; thumbnails only for images (not HEIC); no completion in the location entry; no cancel for long copies. Not started: 10, 11, 13.
- Icons (full-color, symbolic, icon themes) go through `IconProvider`; AppKit draws full-color and masked SVGs. Packages get thumbnails (`ThumbnailProvider`). New file types: `src/core/FileIcons.cpp`.
- On a new request: read this section, the open entries in `docs/agents/LOG.md`, `README.md` and `git status`.

## References

| Path | Read when |
| --- | --- |
| `README.md` | Building and running the app. |
| `CONTRIBUTING.md` | Preparing a change for review: build, checks, style, commit rules. |
| `docs/ARCHITECTURE.md` | Before any implementation: layers, modules and their boundaries. |
| `docs/ROADMAP.md` | Before defining new work: feature groups, their order and status. |
| `docs/THEMES.md` | Touching tokens, the theme file format, loading or override order. |
| `assets/icons/README.md` | Adding or refreshing icons: upstream sources and licences. |
| `docs/agents/LOG.md` | At session start (open entries) and at every log write. |
| `scripts/check-public-content.sh` | Before finishing any change. |
