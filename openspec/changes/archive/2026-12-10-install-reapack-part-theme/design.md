# Design

## Context

This REAPER 7.86 Linux `x86_64` workspace (KDE Plasma Wayland/XWayland) runs a custom FL Studio UX stack across `reaper.ini`, `reaper-mouse.ini`, `reaper-kb.ini`, `Scripts/__startup.lua`, `Scripts/FL_Workflow/*.lua`, and the locally compiled Arrange extension `UserPlugins/reaper_fl_playlist.so` (`Extensions/fl_playlist/`). See `proposal.md` for motivation and `specs/` for behavioral contracts.

Key verified facts from static inspection of `cfillion/reapack` (`v1.2.6`) and `Fleeesch/ReaPack-Fleeesch` (`index.xml` commit `b90a9f8a5ed19075eb20b921e5ec52696b44e8ef`, `paRt 1.3.2`):
- `cfillion/reapack` `v1.2.6` ships `reaper_reapack-x86_64.so` (`2,128,912` bytes), stores config in `reapack.ini` (`<ResourcePath>/reapack.ini`) and state/cache in `ReaPack/registry.db` + `ReaPack/cache/`, and exposes `ReaPack_AddSetRepository` / `ReaPack_ProcessQueue`.
- On an uninitialized `reapack.ini` (`version < 4` or missing file), ReaPack's `Config::migrate()` sets `m_isFirstRun = true` and pops up the `Manage repositories` dialog during startup.
- Across all 35 versions (`2,167` `<source>` entries) in `Fleeesch/ReaPack-Fleeesch/master/index.xml`, only `theme`, `script`, and `data` sources appear—zero `keymap`, `mousemap`, `extension`, or INI files.
- `paRt 1.3.2` installs scripts under `Scripts/Fleeesch/themes/paRt/` (confirmed by SHA-1 command ID lookup `_RS6cc1a19365fa0f5b0b1ad6d3d9018dc41f087917` in `Launch paRt Theme Adjuster.lua` matching `FLEEESCH/THEMES/PART/PART - THEME ADJUSTER.LUA`), themes into `ColorThemes/`, and splash images into `Data/paRt/splash/`.
- `paRt` Lua scripts never call `SetMouseModifier`, `AddRemoveReaScript`, or `SNM_*`, never write `reaper.ini`/`reaper-mouse.ini`/`reaper-kb.ini`, and `part_dark.ReaperThemeZip` contains only `part_dark/rtconfig.txt`, `part_dark_unpacked.ReaperTheme`, and DPI PNGs (no `libSwell.colortheme`, `.cur`, or menu files). `config.lua` calls `reaper.JS_Dialog_BrowseForSaveFile` / `JS_Dialog_BrowseForOpenFiles` only if the user clicks the external `.partmap` file-browser buttons rather than the built-in 1–8 config slots.

## Goals / Non-Goals

**Goals:**
- Install `UserPlugins/reaper_reapack-x86_64.so` (`v1.2.6`), verify shared-library linkage (`ldd`), and verify clean startup alongside `UserPlugins/reaper_fl_playlist.so`.
- Register `Fleeesch` (`https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml`) and synchronize/install `paRt` (`1.3.2`) cleanly via ReaPack's own transaction/registry mechanism so future ReaPack updates/uninstalls stay consistent.
- Guarantee zero mutation of `reaper-mouse.ini`, `reaper-kb.ini` `KEY` and `FL_Workflow` lines, `reaper.ini` FL/Wayland settings, `Scripts/__startup.lua`, and `Scripts/Cockos/`, verified by pre/post snapshots and diffs.
- Keep git working tree clean by updating `.gitignore` for ReaPack runtime state and ReaPack-managed `paRt` payloads.

**Non-Goals:**
- Installing `SWS` or `js_ReaScriptAPI` (intentionally omitted per existing Wayland/extension constraints).
- Replacing `Scripts/Cockos/` or copying `Launch paRt Theme Adjuster.lua` into `Scripts/` to hijack `Options: Show theme adjuster`.
- Editing `paRt` upstream Lua scripts to guard `JS_Dialog_BrowseFor*` (kept stock so ReaPack checksums/updates remain clean; documented limitation to use built-in slots `1`–`8`).

## Decisions

### 1. Official ReaPack v1.2.6 Binary Installation into `UserPlugins/`
- **Decision**: Download `reaper_reapack-x86_64.so` from `cfillion/reapack` release `v1.2.6`, verify its GitHub asset digest/size (`2,128,912` bytes) and `ldd` resolution on this machine, and place it at `/home/choomaque/.config/REAPER/UserPlugins/reaper_reapack-x86_64.so`.
- **Rationale**: Uses Christian Fillion's official Linux `x86_64` release without introducing local PHP/Boost/Catch2 build dependencies, and `.gitignore` already ignores `UserPlugins/*.so`.
- **Alternatives considered**:
  - *Build ReaPack from source*: Unnecessary given official `x86_64` `.so` release and adds heavy build-time dependencies (Boost, Catch2, PHP, libxml2, OpenSSL, SQLite, libcurl dev headers).

### 2. Automated Repository Seeding & Sync via ReaPack API (`reapack.ini` + `ReaPack_AddSetRepository`)
- **Decision**: Before launching REAPER for sync, seed `reapack.ini` with `[general]\nversion=4\n` (avoiding the first-run `Manage repositories` modal blocking automation while keeping `Config::restoreDefaultRemotes()` or adding `Fleeesch` explicitly), then run a temporary one-shot ReaScript inside REAPER (`ReaPack_AddSetRepository("Fleeesch", "https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml", true, 1)` + `ReaPack_ProcessQueue(false)`) or trigger `ReaPack: Synchronize packages` so ReaPack itself downloads `paRt 1.3.2`, populates `ReaPack/registry.db`, and registers the `10` `main` scripts in `reaper-kb.ini`. Afterwards, reset `Fleeesch`'s `autoInstall` flag to `2` (`obey user setting`) if desired and remove the temporary script.
- **Rationale**: Installing via ReaPack's own transaction pipeline guarantees `ReaPack/registry.db`, `reapack.ini`, file ownership receipts, and `reaper-kb.ini` `SCR` entries match ReaPack's exact expectations—avoiding half-installed untracked files that ReaPack wouldn't recognize for updates or uninstallation.
- **Alternatives considered**:
  - *Manually downloading `.ReaperThemeZip` and Lua files without ReaPack sync*: Bypasses ReaPack's `registry.db` receipts, defeating the goal of managing the theme via ReaPack.
  - *Setting global `[install] autoinstall=1`*: Would also auto-install every package from default `ReaTeam` repositories! Scoping `autoInstall=1` strictly to the `Fleeesch` remote (`ReaPack_AddSetRepository(..., true, 1)`) installs only `paRt`.

### 3. Pre/Post Config Snapshot & Diff Verification + Theme Activation
- **Decision**: Take SHA-256 / file snapshots of `reaper-mouse.ini`, `reaper-kb.ini`, and `reaper.ini` before installing ReaPack/syncing `paRt`. After sync, diff all three files to confirm:
  - `reaper-mouse.ini` has zero non-startup diff (only `Scripts/__startup.lua`'s `Draw (P)` initialization on `MM_CTX_MIDI_PIANOROLL` `mm_0=12 m`/`mm_4=17 m` if the pre-change snapshot persisted another active tool).
  - `reaper-kb.ini` diff consists strictly of appended `SCR` lines under `Fleeesch/themes/paRt/` (zero modified/removed `FL_Workflow` `SCR` lines, zero added/changed `KEY` lines, `Y` unbound).
  - `reaper.ini` FL/Wayland keys (`loopnewitems`, `itemfadehandle_maxwidth`, `itemfade_min*`, `deffadelen`, `defsplitxfadelen`, `splitautoxfade`, `[midiedit]`, `[.swell]`) remain identical.
  - Select `ColorThemes/paRt - Dark.ReaperThemeZip` (`OpenColorThemeFile` / `Options -> Themes -> paRt - Dark`) so `reaper.ini` records `paRt - Dark` cleanly and live Wayland verification runs with `paRt - Dark` active.
- **Rationale**: Gives deterministic proof that neither ReaPack nor `paRt` touched FL mouse/keyboard/INI behavior, while still verifying the theme visually and functionally with `reaper_fl_playlist.so`.

### 4. `.gitignore` Boundaries for ReaPack State and Installed Assets
- **Decision**: Add ignore patterns in `.gitignore` for:
  - `reapack.ini`
  - `ReaPack/`
  - `ColorThemes/paRt*.ReaperThemeZip`
  - `Data/paRt/`
  - `Scripts/Fleeesch/`
- **Rationale**: Keeps `git status` clean and prevents tracking ~40 MB of third-party zip/PNG assets or machine-local ReaPack window state/SQLite caches, while preserving git tracking of stock `Default_{6,7}.0.ReaperThemeZip`, `Scripts/FL_Workflow/`, and `Extensions/fl_playlist/`.
- **Alternatives considered**:
  - *Track `reapack.ini` or `Scripts/Fleeesch/` in git*: `reapack.ini` embeds GUI window coordinates (`state=...`) and timestamps (`reaper-wndpos.ini`-style churn), and `Scripts/Fleeesch/` is already versioned upstream and managed by ReaPack's `registry.db`.

## Risks / Trade-offs

- **Risk: `reaper_reapack-x86_64.so` v1.2.6 fails `dlopen` due to missing system shared library (e.g., `libcurl`, `libxml2`, `libssl`, `libsqlite3`)** -> Mitigation: Run `ldd UserPlugins/reaper_reapack-x86_64.so` immediately after download and verify ReaPack loads in live REAPER before attempting sync; report any missing distro package if `ldd` fails.
- **Risk: Asynchronous `ReaPack_AddSetRepository` transaction exits before HTTP downloads finish if REAPER closes too early** -> Mitigation: Run sync in a supervised REAPER session (monitoring `ReaPack/registry.db` / `ColorThemes/paRt - Dark.ReaperThemeZip` + waiting for download completion or running interactively during live verification) rather than blind immediate `-closeall:exit`.
- **Risk: Clicking `Save Config` / `Load Config` external file-browser buttons in `paRt - Theme Adjuster.lua` throws a nil-index error on `JS_Dialog_BrowseFor*` because `js_ReaScriptAPI` is not installed** -> Mitigation: Document in `Scripts/FL_Workflow/README.md` (or verify and note) that `paRt`'s built-in config slots `1`–`8` and `Load Bank 1..8` should be used instead of the external file dialog buttons.
- **Risk: `paRt - Theme Adjuster.lua` stores theme parameters in `Scripts/Fleeesch/themes/paRt/conf/` and ExtState `"Fleeesch - paRt Theme Adjuster"`** -> Mitigation: Confirmed disjoint from `"FL_Workflow"`, and theme/WALTER layout changes only affect TCP/MCP/Transport/item visuals rather than `reaper.ini` fade handles or `trackview` hit testing.

## Migration Plan

1. Snapshot `reaper.ini`, `reaper-mouse.ini`, and `reaper-kb.ini` checksums/copies.
2. Download and install `UserPlugins/reaper_reapack-x86_64.so` (`v1.2.6`), verify `ldd`, and update `.gitignore`.
3. Seed `reapack.ini` (so first-run modal doesn't interrupt), register `Fleeesch` (`https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml`), and install `paRt` (`1.3.2`) via ReaPack sync.
4. Verify pre/post config diffs (`reaper-mouse.ini`, `reaper-kb.ini`, `reaper.ini`), activate `paRt - Dark.ReaperThemeZip`, and test ReaPack menu/actions + `paRt - Theme Adjuster.lua` + existing FL Studio Arrange/MIDI interactions under KDE Wayland.
5. Rollback: Remove `UserPlugins/reaper_reapack-x86_64.so`, `reapack.ini`, `ReaPack/`, `ColorThemes/paRt*.ReaperThemeZip`, `Data/paRt/`, and `Scripts/Fleeesch/`, and restore pre-change `reaper-kb.ini` / `reaper.ini` / `.gitignore` snapshots (`git checkout -- .gitignore reaper-kb.ini reaper.ini`).
