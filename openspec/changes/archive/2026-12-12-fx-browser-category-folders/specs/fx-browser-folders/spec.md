# Spec Delta

## Purpose

Defines REAPER's custom `My Folders` FX Browser taxonomy so that `/mnt/media1/downloads/02_audio_software/LINUX/` Effects and Generators category directories are mirrored cleanly in `/home/choomaque/.config/REAPER/` before plugins are installed.

## ADDED Requirements

### Requirement: Complete empty My Folders taxonomy matching Linux plugin directories
REAPER SHALL expose 34 custom FX Browser folders under `My Folders` ordered across all 22 Effects leaf categories and all 12 Generators categories from `/mnt/media1/downloads/02_audio_software/LINUX/`, even when each folder contains zero plugins.

#### Scenario: All 34 empty category folders appear in My Folders
- **WHEN** REAPER opens the FX Browser with `userf_root=1` enabled
- **THEN** `My Folders` SHALL display all 34 folders in exact numerical order, including `FX: 14 Generators`, `FX: 98 Junk`, `GEN: 98 Junk`, and `GEN: 99 Demo Versions`, with every folder initially empty

### Requirement: Explicit FX and GEN prefixing with flattened Guitar FX subcategories
Every folder under `My Folders` SHALL carry an explicit `FX: ` or `GEN: ` prefix with its original numeric prefix, while omitting nested plugin directories and flattening `96 Guitar FX` children directly into leaf names.

#### Scenario: Guitar FX children are flattened and plugin source directories excluded
- **WHEN** inspecting the Effects entries in `My Folders`
- **THEN** neither an `FX: 96 Guitar FX` parent folder nor `paulxstretch` SHALL appear, and the four guitar subcategories SHALL appear directly as `FX: 96 Guitar FX Amps`, `FX: 96 Guitar FX Pedals`, `FX: 96 Guitar FX Multis`, and `FX: 96 Guitar FX Cabs`

#### Scenario: Duplicate subcategory names remain unambiguous
- **WHEN** inspecting `00 Utility` and `98 Junk` across both top-level groups
- **THEN** Effects folders SHALL appear as `FX: 00 Utility` and `FX: 98 Junk`, distinct from `GEN: 00 Utility` and `GEN: 98 Junk`

### Requirement: Preservation of stock plugin tags, REAPER settings, and git tracking boundaries
Defining `My Folders` SHALL NOT alter stock plugin categories, scanned plugin caches, REAPER preferences, or `.gitignore` exclusions, while keeping the folder definition file git-trackable.

#### Scenario: Stock plugin metadata and FL/paRt configs stay untouched
- **WHEN** `reaper-fxfolders.ini` is added and `git status` is checked in `/home/choomaque/.config/REAPER/`
- **THEN** `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, `reaper-jsfx.ini`, and `reaper.ini` SHALL remain unchanged, and `reaper-fxfolders.ini` SHALL NOT be ignored by `.gitignore`
