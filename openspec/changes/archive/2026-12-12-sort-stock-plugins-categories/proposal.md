# Proposal

## Why

The 34 `FX:` and `GEN:` category folders in REAPER's `My Folders` (`reaper-fxfolders.ini`) and `Categories` (`reaper-fxtags.ini`) currently organize only third-party plugins, while REAPER's stock plugins (23 Cockos VST2 plugins, 224 stock JSFX, and the built-in `Video processor`) remain outside `My Folders` and split across Cockos's 13 default VST `[category]` labels (`Tools`, `External`, `Dynamics`, etc.) or untagged JSFX folders. Sorting all stock plugins into the same `FX:` and `GEN:` taxonomy makes the entire FX Browser unified across both `My Folders` and `Categories`.

## What Changes

- Sort all 248 REAPER stock plugins — 23 Cockos VST2 plugins (`rea*.vst.so`, `Type=3`), 224 stock JSFX (`Effects/`, `Type=2`), and `Video processor` (`Type=6`) — into the existing 34 `FX: ...` and `GEN: ...` folders in `/home/choomaque/.config/REAPER/reaper-fxfolders.ini`.
- Dual-sync the same category assignments for the 23 Cockos VST2 plugins and 224 stock JSFX into `/home/choomaque/.config/REAPER/reaper-fxtags.ini` `[category]` (replacing Cockos's 13 default `[category]` values while preserving all `[developer]=Cockos` entries), keeping `Video processor` in `My Folders` only because REAPER does not load `[category]` tags for `Type=6`.
- Support multi-category placement where a stock plugin spans roles (duplicating entries across relevant `My Folders` sections and joining categories with `|` in `reaper-fxtags.ini` `[category]`).
- Place endless-sound FX generators into `FX: 14 Generators`, instruments/loopers/MIDI generators into `GEN:` categories, `Video processor` + `misc/video_sample_peeker` into `FX: 00 Utility`, and the 6 explicitly deprecated/superseded/demo stock JSFX into `FX: 98 Junk`.
- **BREAKING** (spec change to `fx-browser-folders`): Relaxes the requirement that preserved Cockos's 13 default `[category]` labels for the 23 `rea*.vst.so` plugins in `reaper-fxtags.ini`, replacing them with `FX: ...` / `GEN: ...` categories while retaining `[developer]` tags and existing `.gitignore` boundaries.

## Capabilities

### New Capabilities

<!-- None: extends the existing `fx-browser-folders` capability. -->

### Modified Capabilities

- `fx-browser-folders`: Extends `My Folders` and `Categories` dual-sync taxonomy from third-party plugins to cover all REAPER stock plugins (Cockos VST2 `Type=3`, stock JSFX `Type=2`, and `Video processor` `Type=6` in `My Folders`), explicitly permits pipe-delimited (`|`) multi-category duplication, and replaces the 23 Cockos default `[category]` tags in `reaper-fxtags.ini` with `FX: ...` / `GEN: ...` labels while preserving `[developer]` entries, `reaper-jsfx.ini`, `reaper.ini`, FL Studio/`paRt`/ReaPack configs, and `.gitignore`.

## Impact

- **Config files updated during implementation**: `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` (git-tracked) and `/home/choomaque/.config/REAPER/reaper-fxtags.ini` (gitignored).
- **Preserved files**: `reaper-jsfx.ini`, `reaper-vstplugins64.ini`, `reaper-clap-linux-x86_64.ini`, `reaper.ini`, `reaper-kb.ini`, `reaper-mouse.ini`, `.gitignore`, and all `[developer]` entries in `reaper-fxtags.ini` remain intact.
- **No binary or source changes**: `/opt/REAPER/` and `/home/choomaque/.config/REAPER/Effects/` files remain untouched.
