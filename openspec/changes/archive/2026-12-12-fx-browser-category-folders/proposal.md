# Proposal

## Why

The local Linux audio software collection under `/mnt/media1/downloads/02_audio_software/LINUX/` is organized into two top-level groups (`Effects/` and `Generators/`) with 34 category and subcategory directories, but REAPER's FX Browser currently has no custom `My Folders` taxonomy reflecting that structure. Because those third-party plugins are not yet installed or scanned into REAPER (`reaper-fxtags.ini` only tags the 23 stock Cockos VSTs and `Categories` cannot hold empty categories), creating `reaper-fxfolders.ini` establishes the full empty category layout in REAPER's FX Browser ahead of plugin installation.

## What Changes

- Create `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` defining 34 empty custom folders (`NbFolders=34`, each `[FolderN]` with `Nb=0`) in REAPER's `My Folders` FX Browser view, mirroring the subdirectories under `/mnt/media1/downloads/02_audio_software/LINUX/Effects/` and `Generators/`.
- Flatten the on-disk hierarchy using explicit `FX: ` and `GEN: ` prefixes while preserving the original `00`–`99` numeric prefixes and keeping all leaf category directories (including `FX: 14 Generators`, `FX: 98 Junk`, `GEN: 98 Junk`, and `GEN: 99 Demo Versions`).
- Exclude the extracted plugin directory `Effects/00 Editor/paulxstretch/` from category generation, omit the `FX: 96 Guitar FX` parent folder, and map its four nested children to `FX: 96 Guitar FX Amps`, `FX: 96 Guitar FX Pedals`, `FX: 96 Guitar FX Multis`, and `FX: 96 Guitar FX Cabs`.
- Preserve `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, `reaper-jsfx.ini`, `reaper.ini`, `.gitignore`, and all FL Studio / `paRt` / ReaPack configurations unchanged.

## Capabilities

### New Capabilities

- `fx-browser-folders`: Defines REAPER's git-trackable `reaper-fxfolders.ini` `My Folders` category layout mirroring the `LINUX/Effects` and `LINUX/Generators` taxonomy with explicit `FX:` / `GEN:` prefixes, empty initial folder slots, and non-interference with `reaper-fxtags.ini` and stock plugin caches.

### Modified Capabilities

<!-- None: no existing capability requirements change. -->

## Impact

- **New git-tracked config file**: `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` (not excluded by `.gitignore`).
- **Preserved files & configs**: `reaper-fxtags.ini` (23 stock Cockos VST categories), `reaper-vstplugins64.ini`, `reaper-jsfx.ini`, `reaper.ini` (`[REAPER-fxadd]`), `.gitignore`, `reaper-mouse.ini`, `reaper-kb.ini`, `Scripts/`, `UserPlugins/`, and `openspec/specs/*` remain untouched.
