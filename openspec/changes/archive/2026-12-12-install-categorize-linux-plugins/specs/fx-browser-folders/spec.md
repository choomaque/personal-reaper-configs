# Spec Delta

## MODIFIED Requirements

### Requirement: Complete empty My Folders taxonomy matching Linux plugin directories
REAPER SHALL expose 34 custom FX Browser folders under `My Folders` ordered across all 22 Effects leaf categories and all 12 Generators categories from `/mnt/media1/downloads/02_audio_software/LINUX/`, retaining empty folders for categories with no installed plugins and populating installed third-party plugins into their matching source category folders.

#### Scenario: All 34 empty category folders appear in My Folders
- **WHEN** REAPER opens the FX Browser with `userf_root=1` enabled
- **THEN** `My Folders` SHALL display all 34 folders in exact numerical order, and categories without eligible installed binaries (`FX: 14 Generators`, `FX: 98 Junk`, `GEN: 98 Junk`, `GEN: 99 Demo Versions`, and other unpopulated categories) SHALL remain visible with zero items

#### Scenario: All 34 category folders appear in My Folders with installed plugins assigned
- **WHEN** REAPER opens the FX Browser with `userf_root=1` enabled after plugin installation and scanning
- **THEN** each installed plugin SHALL appear inside the folder matching its source directory under `/mnt/media1/downloads/02_audio_software/LINUX/`

### Requirement: Preservation of stock plugin tags, REAPER settings, and git tracking boundaries
Updating `My Folders` and third-party plugin categories SHALL preserve all 23 stock Cockos plugin categories and developer tags in `reaper-fxtags.ini`, `reaper-jsfx.ini`, `reaper.ini`, FL Studio / `paRt` / ReaPack configurations, and `.gitignore` exclusions, while keeping `reaper-fxfolders.ini` git-trackable and plugin scan caches gitignored.

#### Scenario: Stock plugin metadata and FL/paRt configs stay untouched
- **WHEN** `reaper-fxfolders.ini`, `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, and `reaper-clap-linux-x86_64.ini` are updated and `git status` is checked in `/home/choomaque/.config/REAPER/`
- **THEN** all 23 stock Cockos `rea*.vst.so` `[category]` and `[developer]` entries in `reaper-fxtags.ini`, `reaper-jsfx.ini`, `reaper.ini`, `reaper-kb.ini`, and `reaper-mouse.ini` SHALL remain untouched, `reaper-fxfolders.ini` SHALL NOT be ignored by `.gitignore`, and `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, and `reaper-clap-linux-x86_64.ini` SHALL remain excluded by `.gitignore`

## ADDED Requirements

### Requirement: Dual My Folders and Categories synchronization for scanned third-party plugins
Every installed third-party plugin scanned by REAPER SHALL be assigned to its matching `FX: ...` or `GEN: ...` category in both `reaper-fxfolders.ini` (`My Folders`) and `reaper-fxtags.ini` (`[category]`), using REAPER's native scanned plugin keys.

#### Scenario: CLAP, VST3, and VST2 plugins resolve in both My Folders and Categories
- **WHEN** REAPER scans `~/.clap/`, `~/.vst3/`, and `~/.vst/` and loads `reaper-fxfolders.ini` and `reaper-fxtags.ini`
- **THEN** each CLAP plugin SHALL be referenced in `reaper-fxfolders.ini` with `Type=7` and its scanned CLAP plugin ID, each VST3/VST2 plugin SHALL be referenced with `Type=3` and its plugin bundle/library name, and `reaper-fxtags.ini` `[category]` SHALL map each corresponding sanitized key to the identical `FX: ...` or `GEN: ...` folder name

#### Scenario: Element dual plugins map to Generator and FX Utility categories
- **WHEN** categorizing the two plugins unpacked from `Generators/00 Utility/element-1.1.1-linux-x86_64.deb`
- **THEN** `KV-Element.clap` SHALL be assigned to `GEN: 00 Utility` and `KV-Element-FX.clap` SHALL be assigned to `FX: 00 Utility` in both `reaper-fxfolders.ini` and `reaper-fxtags.ini`
