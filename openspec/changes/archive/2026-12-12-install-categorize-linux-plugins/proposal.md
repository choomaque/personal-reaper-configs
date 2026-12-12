# Proposal

## Why

The third-party Linux audio plugins stored under `/mnt/media1/downloads/02_audio_software/LINUX/` are currently unextracted archives, `.deb` packages, and source trees, leaving the 34 category folders defined in `reaper-fxfolders.ini` empty and REAPER's `Categories` view populated only with the 23 stock Cockos VST plugins. Installing the eligible Linux plugin binaries into user plugin directories and assigning their matching `FX: ...` and `GEN: ...` categories in REAPER makes the entire collection usable and identically organized across both `My Folders` and `Categories` in REAPER's FX Browser.

## What Changes

- Install all eligible Linux `x86_64` audio plugins from `/mnt/media1/downloads/02_audio_software/LINUX/` into user plugin paths (`~/.clap/`, `~/.vst3/`, `~/.vst/`), applying format priority `CLAP > VST3 > VST2 > LV2`, extracting binaries from `.deb` packages, omitting non-Linux payloads, omitting source-only repositories/tarballs without install scripts (`paulxstretch`, `drumgizmo`), omitting non-plugin tools (`TheUsualSuspects-PluginManager`), and omitting `Plogue sforzando` (deferred for separate handling because upstream Linux binaries hardcode root-owned `/opt/Plogue/`).
- Install required companion runtime assets and presets (`Protoverb` `~/.u-he/`, `Charlatan3` presets, `TONE3000` factory presets, and Uhhyou `.vstpreset` collections).
- Split `element-1.1.1-linux-x86_64.deb` (`Generators/00 Utility`) into `KV-Element.clap` (`GEN: 00 Utility`) and `KV-Element-FX.clap` (`FX: 00 Utility`).
- Scan installed plugins in REAPER 7.86 so `reaper-clap-linux-x86_64.ini` and `reaper-vstplugins64.ini` resolve exact plugin IDs/keys, then populate both `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` (`My Folders`) and `/home/choomaque/.config/REAPER/reaper-fxtags.ini` (`Categories`) with each plugin's matching `FX: ...` / `GEN: ...` category while preserving all 23 stock Cockos tags and existing REAPER configs.

## Capabilities

### New Capabilities
- `linux-plugin-installation`: Defines extraction, format-priority selection (`CLAP > VST3 > VST2 > LV2`), `.deb` binary extraction, non-Linux/source/non-plugin/root-system-path exclusion rules, and companion runtime/preset setup for installing `/mnt/media1/downloads/02_audio_software/LINUX/` into `~/.clap/`, `~/.vst3/`, and `~/.vst/`.

### Modified Capabilities
- `fx-browser-folders`: Updates `My Folders` (`reaper-fxfolders.ini`) from empty placeholder slots to populated folder item mappings (`Type=7`/`3`, exact scanned CLAP IDs and VST2/VST3 keys) and mirrors the same `FX: ...` / `GEN: ...` taxonomy into `reaper-fxtags.ini` `[category]` while preserving the 23 stock Cockos VST tags, `reaper-jsfx.ini`, `reaper.ini`, and `.gitignore`.

## Impact

- **User plugin directories**: Creates/populates `~/.clap/` (22 CLAP plugins), `~/.vst3/` (32 VST3 bundles), `~/.vst/` (4 VST2 `.so` plugins), plus companion data under `~/.u-he/`, `~/.local/share/charlatan/`, `~/.config/TONE3000/`, and `~/.vst3/presets/Uhhyou/`.
- **REAPER configuration & caches**: Updates `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` (git-tracked), `/home/choomaque/.config/REAPER/reaper-fxtags.ini` (gitignored), `/home/choomaque/.config/REAPER/reaper-vstplugins64.ini` (gitignored), and generates `/home/choomaque/.config/REAPER/reaper-clap-linux-x86_64.ini` (gitignored).
- **Preserved files**: Stock Cockos entries in `reaper-fxtags.ini`, `reaper-jsfx.ini`, `reaper.ini`, `reaper-kb.ini`, `reaper-mouse.ini`, `.gitignore`, `Scripts/`, and `UserPlugins/` remain intact.
