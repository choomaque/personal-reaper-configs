# fx-browser-folders Specification

## Purpose

Defines REAPER's custom `My Folders` FX Browser taxonomy so that `/mnt/media1/downloads/02_audio_software/LINUX/` Effects and Generators category directories are mirrored cleanly in `/home/choomaque/.config/REAPER/` before plugins are installed.

## Requirements

### Requirement: Complete empty My Folders taxonomy matching Linux plugin directories
REAPER SHALL expose 34 custom FX Browser folders under `My Folders` ordered across all 22 Effects leaf categories and all 12 Generators categories from `/mnt/media1/downloads/02_audio_software/LINUX/`, retaining empty folders for unpopulated categories and populating installed third-party plugins alongside all REAPER stock plugins into their matching category folders.

#### Scenario: All 34 empty category folders appear in My Folders
- **WHEN** REAPER opens the FX Browser with `userf_root=1` enabled
- **THEN** `My Folders` SHALL display all 34 folders in exact numerical order, and categories without assigned plugins (`FX: 00 Editor`, `GEN: 02 Romplers`, `GEN: 04 Synth FM`, `GEN: 06 Beat Slicer`, `GEN: 98 Junk`, `GEN: 99 Demo Versions`, and any other unpopulated category) SHALL remain visible with zero items

#### Scenario: All 34 category folders appear in My Folders with installed plugins assigned
- **WHEN** REAPER opens the FX Browser with `userf_root=1` enabled after plugin installation, scanning, and stock plugin categorization
- **THEN** each installed third-party plugin SHALL appear inside the folder matching its source directory under `/mnt/media1/downloads/02_audio_software/LINUX/`, and all REAPER stock plugins SHALL appear inside their assigned `FX: ...` or `GEN: ...` folders

### Requirement: Explicit FX and GEN prefixing with flattened Guitar FX subcategories
Every folder under `My Folders` SHALL carry an explicit `FX: ` or `GEN: ` prefix with its original numeric prefix, while omitting nested plugin directories and flattening `96 Guitar FX` children directly into leaf names.

#### Scenario: Guitar FX children are flattened and plugin source directories excluded
- **WHEN** inspecting the Effects entries in `My Folders`
- **THEN** neither an `FX: 96 Guitar FX` parent folder nor `paulxstretch` SHALL appear, and the four guitar subcategories SHALL appear directly as `FX: 96 Guitar FX Amps`, `FX: 96 Guitar FX Pedals`, `FX: 96 Guitar FX Multis`, and `FX: 96 Guitar FX Cabs`

#### Scenario: Duplicate subcategory names remain unambiguous
- **WHEN** inspecting `00 Utility` and `98 Junk` across both top-level groups
- **THEN** Effects folders SHALL appear as `FX: 00 Utility` and `FX: 98 Junk`, distinct from `GEN: 00 Utility` and `GEN: 98 Junk`

### Requirement: Preservation of stock plugin tags, REAPER settings, and git tracking boundaries
Updating `My Folders` and plugin categories SHALL preserve all `[developer]` entries (`Cockos` and third-party developers) in `reaper-fxtags.ini`, `reaper-jsfx.ini`, `reaper.ini`, FL Studio / `paRt` / ReaPack configurations, and `.gitignore` exclusions, while keeping `reaper-fxfolders.ini` git-trackable and plugin scan caches gitignored.

#### Scenario: Stock plugin metadata and FL/paRt configs stay untouched
- **WHEN** `reaper-fxfolders.ini`, `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, and `reaper-clap-linux-x86_64.ini` are updated and `git status` is checked in `/home/choomaque/.config/REAPER/`
- **THEN** all 23 stock Cockos `rea*.vst.so` `[developer]` entries in `reaper-fxtags.ini`, `reaper-jsfx.ini`, `reaper.ini`, `reaper-kb.ini`, and `reaper-mouse.ini` SHALL remain untouched, `reaper-fxfolders.ini` SHALL NOT be ignored by `.gitignore`, and `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, `reaper-jsfx.ini`, and `reaper-clap-linux-x86_64.ini` SHALL remain excluded by `.gitignore`

### Requirement: Dual My Folders and Categories synchronization for scanned third-party plugins
Every installed third-party plugin scanned by REAPER SHALL be assigned to its matching `FX: ...` or `GEN: ...` category in both `reaper-fxfolders.ini` (`My Folders`) and `reaper-fxtags.ini` (`[category]`), using REAPER's native scanned plugin keys.

#### Scenario: CLAP, VST3, and VST2 plugins resolve in both My Folders and Categories
- **WHEN** REAPER scans `~/.clap/`, `~/.vst3/`, and `~/.vst/` and loads `reaper-fxfolders.ini` and `reaper-fxtags.ini`
- **THEN** each CLAP plugin SHALL be referenced in `reaper-fxfolders.ini` with `Type=7` and its scanned CLAP plugin ID, each VST3/VST2 plugin SHALL be referenced with `Type=3` and its plugin bundle/library name, and `reaper-fxtags.ini` `[category]` SHALL map each corresponding sanitized key to the identical `FX: ...` or `GEN: ...` folder name

#### Scenario: Element dual plugins map to Generator and FX Utility categories
- **WHEN** categorizing the two plugins unpacked from `Generators/00 Utility/element-1.1.1-linux-x86_64.deb`
- **THEN** `KV-Element.clap` SHALL be assigned to `GEN: 00 Utility` and `KV-Element-FX.clap` SHALL be assigned to `FX: 00 Utility` in both `reaper-fxfolders.ini` and `reaper-fxtags.ini`

### Requirement: Dual My Folders and Categories synchronization for REAPER stock plugins
All REAPER stock plugins — the 23 stock Cockos VST2 plugins (`rea*.vst.so`), all 224 stock JSFX (`Effects/`), and the built-in `Video processor` — SHALL be sorted into the 34 `FX: ...` and `GEN: ...` categories, with Cockos VST2 and stock JSFX dual-synced across `reaper-fxfolders.ini` (`My Folders`) and `reaper-fxtags.ini` (`Categories` `[category]`), including multi-category placement where plugins span roles.

#### Scenario: Stock Cockos VST2, JSFX, and Video processor resolve with native REAPER keys
- **WHEN** REAPER loads `reaper-fxfolders.ini` and `reaper-fxtags.ini`
- **THEN** each stock Cockos VST2 plugin SHALL appear in `reaper-fxfolders.ini` with `Type=3` and its `.vst.so` basename and in `reaper-fxtags.ini` `[category]` under the matching `FX: ...` or `GEN: ...` label(s), each stock JSFX SHALL appear in `reaper-fxfolders.ini` with `Type=2` and its relative `Effects/` path and in `reaper-fxtags.ini` `[category]` under its normalized basename after `/`, and `Video processor` SHALL appear in `FX: 00 Utility` in `reaper-fxfolders.ini` with `Type=6` and `Item=Video processor`

#### Scenario: Multi-category plugins appear in every assigned folder and pipe-delimited tag
- **WHEN** a stock plugin belongs to more than one category (such as `reafir.vst.so`, `reatune.vst.so`, `reavocode.vst.so`, `reasamplomatic.vst.so`, `guitar/amp-model`, or `synthesis/spectral_hold`)
- **THEN** the plugin SHALL appear in each assigned `[FolderN]` in `reaper-fxfolders.ini` and its `reaper-fxtags.ini` `[category]` value SHALL join those identical folder names with `|`

#### Scenario: Endless FX generators, Video utility, and deprecated stock JSFX map to dedicated slots
- **WHEN** inspecting `FX: 14 Generators`, `FX: 00 Utility`, and `FX: 98 Junk`
- **THEN** `FX: 14 Generators` SHALL contain endless-sound FX generators (`tonegenerator`, `sine_sweep`, `pinknoisegen`, `WhiteNoise`, `gaussian_noise_generator`, `lorenzattractor`, `spectropaint`, `spectral_hold`), `FX: 00 Utility` SHALL include `Video processor` and `misc/video_sample_peeker`, and `FX: 98 Junk` SHALL contain the six explicitly deprecated, superseded, or demo stock JSFX (`old_unsupported/dither`, `utility/volume`, `utility/volume_pan`, `Till/Transient-driven Auto-Pan v1.0 (Receiver)`, `Till/Transient-driven Auto-Pan v1.0 (Transmitter)`, and `analysis/zoomanalyzer`)
