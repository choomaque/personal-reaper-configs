# Tasks

## 1. Pre-Change Snapshot, Gitignore & ReaPack Installation

- [x] 1.1 Snapshot `reaper.ini`, `reaper-mouse.ini`, and `reaper-kb.ini` with SHA-256 checksums under `Backups/pre-reapack/` and verify snapshot checksums match the live files
- [x] 1.2 Update `.gitignore` to ignore `reapack.ini`, `ReaPack/`, `ColorThemes/paRt*.ReaperThemeZip`, `Data/paRt/`, and `Scripts/Fleeesch/` (preserving `UserPlugins/*.so` ignore and tracked stock/FL files) and verify via `git check-ignore`
- [x] 1.3 Download ReaPack `v1.2.6` (`reaper_reapack-x86_64.so`) to `/home/choomaque/.config/REAPER/UserPlugins/reaper_reapack-x86_64.so`, verify size/SHA-256 and `ldd UserPlugins/reaper_reapack-x86_64.so` resolves with zero missing libraries, and verify REAPER startup loads both ReaPack (`ReaPack_AddSetRepository` API present) and `reaper_fl_playlist.so` (`ExtState` `FL_Workflow/plugin_status == attached`)

## 2. Fleeesch Repository Sync & paRt 1.3.2 Installation

- [x] 2.1 Seed `reapack.ini` (`[general]` `version=4`) and register/synchronize `Fleeesch` (`https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml`) via `ReaPack_AddSetRepository` (`autoInstall=1` during initial sync, then reset to `2`) + `ReaPack_ProcessQueue`, verifying `ReaPack/registry.db` records `paRt` `1.3.2` cleanly
- [x] 2.2 Verify all `paRt` `1.3.2` payloads exist at expected paths (`ColorThemes/paRt - Dark.ReaperThemeZip`, `paRt - Dimmed.ReaperThemeZip`, `paRt - Light.ReaperThemeZip`, `Scripts/Fleeesch/themes/paRt/paRt - Theme Adjuster.lua`, `paRt - Load Bank 1..8.lua`, `Data/paRt/splash/paRt_splash*.png`) and `git status` stays clean of untracked ReaPack/`paRt` files
- [x] 2.3 Diff `reaper-mouse.ini`, `reaper-kb.ini`, and `reaper.ini` against `Backups/pre-reapack/`, verifying `reaper-mouse.ini` has zero non-startup diff (only `Scripts/__startup.lua`'s `Draw (P)` `MM_CTX_MIDI_PIANOROLL` `mm_0=12 m`/`mm_4=17 m` normalization), zero modified/removed `KEY` or `FL_Workflow` lines in `reaper-kb.ini` (`Y` still unbound, only `Fleeesch/themes/paRt/*.lua` `SCR` entries appended), and unchanged FL/Wayland keys in `reaper.ini`

## 3. Theme Activation, Documentation & End-to-End Wayland Verification

- [x] 3.1 Activate `ColorThemes/paRt - Dark.ReaperThemeZip` and update `Scripts/FL_Workflow/README.md` documenting ReaPack + `paRt` coexistence, the built-in config slots `1`–`8` workaround (no `js_ReaScriptAPI` external file-browser), and rollback steps, verifying documented paths match the workspace
- [x] 3.2 Verify live under REAPER 7.86 on KDE Wayland with `paRt - Dark` active: `Extensions -> ReaPack` opens `Browse packages...`/`Manage repositories...`, `paRt - Theme Adjuster.lua` and `Load Bank 1..8` work via built-in slots `1`–`8`, and all FL Studio Arrange/MIDI behaviors (`P`/`B`/`C`/`D`/`T`/`S`/`Z`/`E`, RMB click menu vs. RMB-drag sweep erase, full-height edge resize & `Shift+Edge` stretch with corner fade handles disabled, and `Y` unbound) work without regression
