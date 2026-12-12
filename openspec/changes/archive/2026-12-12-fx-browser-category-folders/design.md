# Design

## Context

See `proposal.md` for motivation and scope.

Inspection of `/home/choomaque/.config/REAPER/` and `/opt/REAPER/reaper` (REAPER 7.86) establishes four constraints:
1. **No third-party plugins scanned yet**: `reaper-vstplugins64.ini` lists only the 23 stock Cockos `rea*.vst.so` plugins, `reaper-jsfx.ini` lists only built-in JSFX, and `~/.vst`, `~/.vst3`, `~/.clap`, and `~/.lv2` contain no third-party plugins.
2. **`reaper-fxtags.ini` cannot hold empty categories**: Its `[category]` section maps scanned plugin IDs to category labels (`<plugin>=<category>`). REAPER's `Categories` tree (`cat_root=1` in `reaper.ini`) does not display categories with zero assigned plugins, and `reaper-fxtags.ini` is excluded by `.gitignore`.
3. **`reaper-fxfolders.ini` supports empty custom-ordered folders**: REAPER reads `[Folders]` (`NbFolders`, `Name0..N`, `Id0..N`) and per-folder sections `[Folder0]..[FolderN]` (`Nb=0` for empty folders). `reaper.ini` already has `userf_root=1` under `[REAPER-fxadd]`, and `reaper-fxfolders.ini` is git-trackable under `.gitignore`.
4. **Flat folder model only**: `/opt/REAPER/reaper` binary inspection confirms `reaper-fxfolders.ini` supports only a single-level flat list (`NbFolders`, `Name%d`, `Id%d`, `Folder%d`, `Item%d`, `Type%d`, `Nb`) with no parent or nested subfolder mechanism.

## Goals / Non-Goals

**Goals:**
- Represent all 22 Effects leaf folders and 12 Generators folders from `/mnt/media1/downloads/02_audio_software/LINUX/` in `/home/choomaque/.config/REAPER/reaper-fxfolders.ini`.
- Preserve exact folder order (`00`..`99` within `FX:` followed by `00`..`99` within `GEN:`) via sequential `Id0`..`Id33` mappings.
- Keep `reaper-fxfolders.ini` cleanly formatted with `Nb=0` per `[FolderN]` section so REAPER loads and saves all 34 empty folders cleanly.

**Non-Goals:**
- Assigning or moving the 23 stock Cockos VSTs or stock JSFX into `My Folders` or editing `reaper-fxtags.ini`.
- Writing ReaScripts or third-party ReaImGui FX browsers to emulate nested trees.
- Installing, scanning, or categorizing actual plugin binaries inside `/mnt/media1/downloads/02_audio_software/LINUX/`.

## Decisions

### Decision 1: Target `reaper-fxfolders.ini` (`My Folders`) and leave `reaper-fxtags.ini` untouched
- **Rationale**: `reaper-fxfolders.ini` renders empty folders immediately and stays git-trackable, whereas `reaper-fxtags.ini` only stores tags on already-installed plugins and is gitignored as volatile scan state.
- **Alternative considered**: Re-tagging stock Cockos plugins in `reaper-fxtags.ini` — rejected because none of the downloaded plugin categories have installed binaries yet, and stock Cockos plugins already use Cockos defaults.

### Decision 2: Flatten hierarchy with `FX: ` and `GEN: ` prefixes plus numeric prefixes
- **Rationale**: REAPER displays `My Folders` in `[Folders]` index order and does not nest folders. Prefixing with `FX: ` / `GEN: ` makes every entry self-identifying in flat lists and `Add to folder` context menus, disambiguates `00 Utility` and `98 Junk`, and keeps `00`..`99` prefixes aligned with the disk taxonomy.
- **Alternative considered**: Visual divider dummy folders (`--- EFFECTS ---`, `--- GENERATORS ---`) with unprefixed names — rejected by user in favor of explicit prefixes.

### Decision 3: Exclude `00 Editor/paulxstretch`, omit `FX: 96 Guitar FX` parent, and flatten guitar leaves
- **Rationale**: `00 Editor/paulxstretch/` is an extracted plugin source repository (`Source/`, `deps/`, `.git/`), not a category. Meanwhile, `96 Guitar FX/` contains four true subcategories (`00 Amps`, `01 Pedals`, `02 Multis`, `03 Cabs`), which the user explicitly mapped to `FX: 96 Guitar FX Amps`, `FX: 96 Guitar FX Pedals`, `FX: 96 Guitar FX Multis`, and `FX: 96 Guitar FX Cabs` without keeping an empty `FX: 96 Guitar FX` parent folder.
- **Alternative considered**: Retaining `FX: 96 Guitar FX` as folder 16 (35 total) or pruning `98 Junk` / `99 Demo Versions` — rejected per user preference to keep all category leaves (including empty, `14 Generators`, `98 Junk`, `99 Demo Versions`) and omit the `96 Guitar FX` parent.

### Exact Folder Mapping (`Id0`..`Id33`)

| Id | Folder Name | Source Directory |
|---:|---|---|
| 0 | `FX: 00 Editor` | `Effects/00 Editor` |
| 1 | `FX: 00 Utility` | `Effects/00 Utility` |
| 2 | `FX: 01 EQ` | `Effects/01 EQ` |
| 3 | `FX: 02 Dynamics` | `Effects/02 Dynamics` |
| 4 | `FX: 03 Reverb` | `Effects/03 Reverb` |
| 5 | `FX: 04 Delay` | `Effects/04 Delay` |
| 6 | `FX: 05 Filter` | `Effects/05 Filter` |
| 7 | `FX: 06 Modulation` | `Effects/06 Modulation` |
| 8 | `FX: 06 Stereo Panorama Spatial` | `Effects/06 Stereo Panorama Spatial` |
| 9 | `FX: 08 Distortion Others` | `Effects/08 Distortion Others` |
| 10 | `FX: 09 Enrichers` | `Effects/09 Enrichers` |
| 11 | `FX: 09 Lo-Fi` | `Effects/09 Lo-Fi` |
| 12 | `FX: 12 Pitch Shifter` | `Effects/12 Pitch Shifter` |
| 13 | `FX: 13 Gaters` | `Effects/13 Gaters` |
| 14 | `FX: 13 Manglers Glitchers` | `Effects/13 Manglers Glitchers` |
| 15 | `FX: 14 Generators` | `Effects/14 Generators` |
| 16 | `FX: 96 Guitar FX Amps` | `Effects/96 Guitar FX/00 Amps` |
| 17 | `FX: 96 Guitar FX Pedals` | `Effects/96 Guitar FX/01 Pedals` |
| 18 | `FX: 96 Guitar FX Multis` | `Effects/96 Guitar FX/02 Multis` |
| 19 | `FX: 96 Guitar FX Cabs` | `Effects/96 Guitar FX/03 Cabs` |
| 20 | `FX: 97 Visualizers & Monitoring` | `Effects/97 Visualizers & Monitoring` |
| 21 | `FX: 98 Junk` | `Effects/98 Junk` |
| 22 | `GEN: 00 Utility` | `Generators/00 Utility` |
| 23 | `GEN: 01 Sampler-Mangler` | `Generators/01 Sampler-Mangler` |
| 24 | `GEN: 02 Multisample Player` | `Generators/02 Multisample Player` |
| 25 | `GEN: 02 Romplers` | `Generators/02 Romplers` |
| 26 | `GEN: 03 Physical Models` | `Generators/03 Physical Models` |
| 27 | `GEN: 03 Synth Classic` | `Generators/03 Synth Classic` |
| 28 | `GEN: 04 Synth FM` | `Generators/04 Synth FM` |
| 29 | `GEN: 05 Synth Experimental` | `Generators/05 Synth Experimental` |
| 30 | `GEN: 06 Beat Slicer` | `Generators/06 Beat Slicer` |
| 31 | `GEN: 07 Everything Drum` | `Generators/07 Everything Drum` |
| 32 | `GEN: 98 Junk` | `Generators/98 Junk` |
| 33 | `GEN: 99 Demo Versions` | `Generators/99 Demo Versions` |

## Risks / Trade-offs

- **Running REAPER instance could overwrite INI on exit** → Verify no `/opt/REAPER/reaper` process is running before writing `/home/choomaque/.config/REAPER/reaper-fxfolders.ini`.
- **On-disk directory additions/renames will not auto-sync** → Adding new category directories later requires updating `reaper-fxfolders.ini` (either via REAPER's `My Folders` UI or editing the INI while REAPER is closed).
- **Prefix length in a narrow FX Browser sidebar** → `fxadd_divx=251` in `reaper.ini` accommodates short prefixes (`FX: ` / `GEN: `); the divider remains user-resizable if longest entries (`FX: 97 Visualizers & Monitoring`) wrap or clip slightly at 1.25x UI scale.

## Migration Plan

1. Confirm REAPER is closed (`pgrep -x reaper` returns no running REAPER instance).
2. Write `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` with `[Folders]` (`NbFolders=34`, `Name0..33`, `Id0..33`) and `[Folder0]..[Folder33]` (`Nb=0`).
3. Validate `Name0..33` / `Id0..33` alignment, `NbFolders=34`, and `git status` cleanliness on `reaper-fxtags.ini` and `reaper.ini`.
4. Launch REAPER and verify all 34 folders appear empty in order under `My Folders` in the FX Browser.
5. **Rollback**: Remove `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` while REAPER is closed.
