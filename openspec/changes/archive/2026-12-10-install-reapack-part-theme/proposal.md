# Proposal

## Why

This REAPER 7.86 Linux `x86_64` installation currently lacks ReaPack and still ships only stock `Default_6.0` and `Default_7.0` themes, while the user wants ReaPack installed alongside Fleeesch's `paRt` (`1.3.2`) theme family from `https://github.com/Fleeesch/ReaPack-Fleeesch/`—provided doing so does not disturb the FL Studio mouse, keyboard, INI, and C++ Arrange configs built in prior sessions. Static analysis of `Fleeesch/ReaPack-Fleeesch` (`index.xml`, theme zips, and `paRt` Lua scripts) confirms zero `SetMouseModifier`, `AddRemoveReaScript`, `reaper-mouse.ini`, `reaper-kb.ini` `KEY`, or fade-handle/Wayland conflicts, making a clean, non-destructive ReaPack + `paRt` installation safe to plan and execute.

## What Changes

- Install ReaPack (`v1.2.6`, `reaper_reapack-x86_64.so`) into `UserPlugins/` alongside `UserPlugins/reaper_fl_playlist.so`, keeping both extensions coexisting cleanly on Linux `x86_64` Wayland/XWayland.
- Register the `Fleeesch` ReaPack repository (`https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml`) in `reapack.ini` and install `paRt` (`1.3.2`), placing `paRt - Dark.ReaperThemeZip`, `paRt - Dimmed.ReaperThemeZip`, and `paRt - Light.ReaperThemeZip` in `ColorThemes/`, Theme Adjuster/bank scripts in `Scripts/Fleeesch/themes/paRt/`, and splash images in `Data/paRt/splash/`.
- Preserve all existing FL Studio workflow files and settings intact: `reaper-mouse.ini` unchanged, `reaper-kb.ini` `KEY` bindings and `FL_Workflow` `SCR` entries unchanged (`Y` remains unbound), `reaper.ini` FL preferences (`loopnewitems=0`, `itemfadehandle_maxwidth=0`, elevated `itemfade_min*`, `deffadelen=0`, `defsplitxfadelen=0`, `splitautoxfade=0`, `[midiedit]`, `[.swell]`) unchanged, and `Scripts/Cockos/` + `Scripts/__startup.lua` untouched.
- Activate `paRt - Dark.ReaperThemeZip` as an install-verified theme option without installing `js_ReaScriptAPI` or overwriting REAPER's default Theme Adjuster launcher (`Scripts/`), noting the two `JS_Dialog_BrowseFor*` `.partmap` file-browser buttons as unsupported without `js_ReaScriptAPI` (use built-in slots `1`–`8` instead).
- Update `.gitignore` to ignore volatile ReaPack runtime state (`reapack.ini`, `ReaPack/`) and ReaPack-managed third-party assets (`ColorThemes/paRt*.ReaperThemeZip`, `Data/paRt/`, `Scripts/Fleeesch/`) while leaving `UserPlugins/*.so` ignored and tracked stock/FL files intact.

## Capabilities

### New Capabilities

- `reapack-package-management`: Installing ReaPack (`reaper_reapack-x86_64.so`) on Linux `x86_64`, registering external package repositories (`Fleeesch`), synchronizing/registering ReaPack-managed assets without altering FL mouse modifiers or keymaps, and keeping volatile ReaPack files gitignored.
- `part-theme-installation`: Installing and verifying Fleeesch's `paRt` (`1.3.2`) theme variants (`Dark`, `Dimmed`, `Light`) and Theme Adjuster scripts (`paRt - Theme Adjuster.lua`, `Load Bank 1..8`) while preserving FL Studio Arrange/MIDI interactions, disabled corner fade handles, and `reaper_fl_playlist.so` behavior.

### Modified Capabilities

<!-- None: openspec/specs/ is currently empty. -->

## Impact

- **New native plugin binary (gitignored)**: `/home/choomaque/.config/REAPER/UserPlugins/reaper_reapack-x86_64.so` (`v1.2.6`).
- **ReaPack runtime & installed assets (gitignored)**: `reapack.ini`, `ReaPack/`, `ColorThemes/paRt - {Dark,Dimmed,Light}.ReaperThemeZip`, `Scripts/Fleeesch/themes/paRt/`, and `Data/paRt/splash/`.
- **Action List registry**: `reaper-kb.ini` gains only ReaPack-registered `SCR` entries for `paRt` `main` scripts (zero `KEY` modifications).
- **Repository config**: `.gitignore` updated for ReaPack state and third-party `paRt` assets.
- **Preserved files & configs**: `reaper-mouse.ini`, existing `reaper-kb.ini` `KEY`/`FL_Workflow` lines, `reaper.ini` FL/Wayland settings (only active theme reference changes if `paRt - Dark` is selected), `Scripts/__startup.lua`, `Scripts/FL_Workflow/`, `Scripts/Cockos/`, and `UserPlugins/reaper_fl_playlist.so`.
