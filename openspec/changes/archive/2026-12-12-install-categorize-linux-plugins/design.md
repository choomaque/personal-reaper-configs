# Design

## Context

See `proposal.md` for motivation and scope, and `specs/` for normative requirements.

Inspection of `/mnt/media1/downloads/02_audio_software/LINUX/`, `/opt/REAPER/reaper` (REAPER 7.86), and `/home/choomaque/.config/REAPER/` establishes the technical baseline:
1. **System compatibility**: Fedora 45 (`x86_64`) supports `avx2` and `sse4_2`; all Linux plugin binaries and helper executables (`middleman`) have zero missing `ldd` shared dependencies, and runtime libs (`libcurl`, `libasound`, `libfreetype`, `libxcb*`) are installed.
2. **REAPER scan paths**: `reaper.ini` already sets `vstpath=~/.vst;~/.vst3`, and REAPER's built-in defaults include `~/.clap` (`/usr/local/lib/clap;/usr/lib/clap;~/.clap;%CLAP_PATH%`) and `~/.lv2`.
3. **REAPER categorization internals**:
   - `reaper-fxfolders.ini` stores `My Folders` items under `[FolderN]` (`Nb`, `ItemK`, `TypeK`) with `Type=7` for CLAP, `Type=3` for VST2/VST3, and `Type=1` for LV2. For `Type=7`, REAPER matches `ItemK` case-insensitively against each CLAP plugin's internal `descriptor.id` (from `reaper-clap-linux-x86_64.ini`), not the `.clap` filename. For `Type=3`, REAPER strips directory prefixes and matches the basename case-insensitively against `reaper-vstplugins64.ini`.
   - `reaper-fxtags.ini` `[category]` maps sanitized plugin keys (leading `[`/whitespace stripped, trailing whitespace stripped, `=` replaced with `_`) to category labels (here matching the exact 34 `FX: ...` and `GEN: ...` names).

## Goals / Non-Goals

**Goals:**
- Install every eligible Linux plugin from `/mnt/media1/downloads/02_audio_software/LINUX/` into `~/.clap/`, `~/.vst3/`, or `~/.vst/` using strict `CLAP > VST3 > VST2 > LV2` priority.
- Provision required runtime data and factory presets so every installed plugin (including `Protoverb`, `Charlatan3`, `TONE3000`, Uhhyou VST3s, and `clack-ue-ue-wah`) initializes properly inside REAPER.
- Scan plugins in REAPER and populate both `reaper-fxfolders.ini` and `reaper-fxtags.ini` consistently across all 34 `FX: ...` / `GEN: ...` categories.

**Non-Goals:**
- Modifying source repositories (`paulxstretch`), compiling source tarballs (`drumgizmo`), configuring/installing non-plugin standalone downloaders (`TheUsualSuspects-PluginManager`), installing root-owned packages into `/opt/` (`Plogue sforzando`, excluded per user decision for separate handling), or installing unnecessary standalone executables/AppImages.
- Altering existing FL Studio (`reaper-kb.ini`, `reaper-mouse.ini`, `Scripts/`), `paRt - Dark` theme (`libSwell-user.colortheme`), ReaPack, or the 23 stock Cockos entries in `reaper-fxtags.ini`.

## Decisions

### Decision 1: Format selection and complete source-to-target mapping
Applying `CLAP > VST3 > VST2 > LV2`, `.deb` unpacking, and source/non-Linux/system-root exclusions yields **58 installed plugin binaries** (22 CLAP, 32 VST3, 4 VST2, 0 LV2) and **4 omitted entries**:

| Folder / Category (`Id`) | Archive / Source | Action & Format | Installed Target |
|---|---|---|---|
| `FX: 00 Editor` (`0`) | `paulxstretch/` | Omit (git repo) | — |
| `FX: 00 Utility` (`1`) | `ZL.Splitter-0.4.0-...zip` | VST3 (`> LV2`) | `~/.vst3/ZL Splitter.vst3` |
| `FX: 00 Utility` (`1`) | `element-1.1.1-...deb` (FX split) | CLAP (from `.deb`) | `~/.clap/KV-Element-FX.clap` |
| `FX: 01 EQ` (`2`) | `ZL.Equalizer.2-1.4.2-...zip` | VST3 (`> LV2`) | `~/.vst3/ZL Equalizer 2.vst3` |
| `FX: 02 Dynamics` (`3`) | `GClipLinux64.zip`, `GFaderLinux64.zip` | VST2 | `~/.vst/GClip.so`, `~/.vst/GFader.so` |
| `FX: 02 Dynamics` (`3`) | `ZL.Limiter-0.1.0-...zip` | VST3 (`> LV2`) | `~/.vst3/ZL Limiter.vst3` |
| `FX: 03 Reverb` (`4`) | `Protoverb_101_12092_Linux.tar.xz` | VST3 (`SUPPORT_CLAP=0`) | `~/.u-he/Protoverb` + `~/.vst3/u-he/Protoverb.vst3` |
| `FX: 03 Reverb` (`4`) | `TAL-Reverb-4_64_linux.zip` | CLAP | `~/.clap/TAL-Reverb-4.clap` |
| `FX: 03 Reverb` (`4`) | `turboalexis-...zip`, `turbopaco-...zip` | VST3 | `~/.vst3/TurboAlexis.vst3`, `TurboPaco.vst3` |
| `FX: 04 Delay` (`5`) | `ecopaco-x64-linux-v1-0-0.zip` | VST3 | `~/.vst3/EcoPaco.vst3` |
| `FX: 04 Delay` (`5`) | `parrot_v1.1.0_linux.tar.gz` | CLAP | `~/.clap/Parrot.clap` |
| `FX: 05 Filter` (`6`) | `da-n0b-1-0-0-linux.zip` | CLAP | `~/.clap/Da N0b.clap` |
| `FX: 06 Modulation` (`7`) | `clack-ue-ue-wah_1-1-2-1_amd64-deb.zip` | VST3 (`.deb` in `.zip`) | `~/.vst3/clack-ue-ue-wah.vst3` |
| `FX: 06 Modulation` (`7`) | `MainSt6V6Trem_...zip`, `MainStPhotocellVibe_...zip` | VST3 | `~/.vst3/MainSt6V6Trem.vst3`, `MainStPhotocellVibe.vst3` |
| `FX: 06 Modulation` (`7`) | `Malibu-plugin 0.1.0-beta Files.zip` | CLAP | `~/.clap/Malibu.clap` |
| `FX: 06 Stereo Panorama Spatial` (`8`) | `GMonoBassLinux64.zip` | VST2 | `~/.vst/GMonoBass.so` |
| `FX: 08 Distortion Others` (`9`) | `ToneLib-TubeWarmth-amd64.deb` | VST3 (from `.deb`) | `~/.vst3/ToneLib-TubeWarmth.vst3` |
| `FX: 09 Enrichers` (`10`) | `sucrose-linux-4.zip` | CLAP | `~/.clap/Sucrose.clap` |
| `FX: 09 Lo-Fi` (`11`) | `ChowTapeModel-Linux-x64-2.11.4.deb` | CLAP (from `.deb`) | `~/.clap/CHOWTapeModel.clap` |
| `FX: 09 Lo-Fi` (`11`) | `codec-linux.zip` | VST3 | `~/.vst3/Codec.vst3` |
| `FX: 12 Pitch Shifter` (`12`) | `GSnapLinux64.zip` | VST2 | `~/.vst/GSnap.so` |
| `FX: 13 Gaters` (`13`) | `ToneLib-NoiseReducer-amd64.deb` | VST3 (from `.deb`) | `~/.vst3/ToneLib-NoiseReducer.vst3` |
| `FX: 96 Guitar FX Amps` (`16`) | `Chameleon-*.deb`, `EpochAmp-*.deb`, `SmartAmp-*.deb`, `ToneLib-BassDrive-amd64.deb` | VST3 (from `.deb`) | `~/.vst3/{Chameleon,EpochAmp,SmartAmp,ToneLib-BassDrive}.vst3` |
| `FX: 96 Guitar FX Amps` (`16`) | `MainSt5F1_...zip`, `MidnightRambler_...zip`, `ripper-linux.zip` | VST3 | `~/.vst3/{MainSt5F1,MidnightRambler,Ripper}.vst3` |
| `FX: 96 Guitar FX Pedals` (`17`) | `ChowCentaur-Linux-x64-1.4.0.deb`, `ToneLib-BigPuff-amd64.deb` | VST3 (from `.deb`) | `~/.vst3/{ChowCentaur,ToneLib-BigPuff}.vst3` |
| `FX: 96 Guitar FX Pedals` (`17`) | `MainStDorado94_...zip`, `MainStTS82_...zip`, `Plugin Fuzz...zip`, `VZtec Overdrive...zip.zip` | VST3 | `~/.vst3/{MainStDorado94,MainStTS82,Fuzz,Overdrive}.vst3` |
| `FX: 96 Guitar FX Pedals` (`17`) | `ToneTwistPlugs-v0.8-linux-x86_64.tar.xz` | 6x CLAP | `~/.clap/{boobtube,collisiondrive,metaltone,rumor,tubescreamer,valvecaster}.clap` |
| `FX: 96 Guitar FX Multis` (`18`) | `Air-G Pedalboard - LINUX NO INSTALLER.zip` | VST3 | `~/.vst3/AirGPedalboard.vst3` |
| `FX: 96 Guitar FX Multis` (`18`) | `BYOD-Linux-x64-1.3.0.deb`, `TONE3000-v0.0.12-linux-x64.tar.gz` | CLAP | `~/.clap/BYOD.clap`, `~/.clap/TONE3000.clap` + presets |
| `FX: 97 Visualizers & Monitoring` (`20`) | `gFractor-1.3.8-Linux-VST3.tar.gz` | VST3 | `~/.vst3/gFractor.vst3` |
| `GEN: 00 Utility` (`22`) | `element-1.1.1-linux-x86_64.deb` | CLAP (from `.deb`) | `~/.clap/KV-Element.clap` |
| `GEN: 01 Sampler-Mangler` (`23`) | `TAL-Sampler_64_linux.zip` | CLAP | `~/.clap/TAL-Sampler.clap` |
| `GEN: 02 Multisample Player` (`24`) | `LINUX_plogue-sforzando_1.982_x86_64.zip` | Omit (requires `/opt/Plogue/`) | — |
| `GEN: 02 Multisample Player` (`24`) | `shortcircuit-xt-linux-...zip` | CLAP | `~/.clap/Shortcircuit XT.clap` |
| `GEN: 03 Physical Models` (`26`) | `ripplerx-linux-v1.5.18.zip` | VST3 | `~/.vst3/RipplerX.vst3` |
| `GEN: 03 Synth Classic` (`27`) | `charlatan3_3.3.2_linux.zip` | CLAP (`Charlatan3.so`) | `~/.clap/Charlatan3.clap` + `~/.local/share/charlatan/presets/` |
| `GEN: 03 Synth Classic` (`27`) | `jc303-0.14.1-linux_x64-plugins.zip` | CLAP | `~/.clap/JC303.clap` |
| `GEN: 03 Synth Classic` (`27`) | `TheUsualSuspects-PluginManager-...zip` | Omit (app/downloader) | — |
| `GEN: 05 Synth Experimental` (`29`) | `CLAP-VST3-AU.zip` (`Flechtwerk`) | CLAP (omit win/mac) | `~/.clap/Flechtwerk.clap` |
| `GEN: 05 Synth Experimental` (`29`) | `CollidingCombSynth_0.1.20.zip` | VST3 (Linux-only) | `~/.vst3/CollidingCombSynth.vst3` + presets |
| `GEN: 07 Everything Drum` (`31`) | `DoubleLoopCymbal_0.1.3.zip`, `GenericDrum_0.1.6.zip` | VST3 (Linux-only) | `~/.vst3/{DoubleLoopCymbal,GenericDrum}.vst3` + presets |
| `GEN: 07 Everything Drum` (`31`) | `drumgizmo-0.9.20.tar.gz` | Omit (source tarball) | — |
| `GEN: 07 Everything Drum` (`31`) | `tomicdrumsynth-linux.1783943566.zip` | CLAP | `~/.clap/TomicDrumSynth.clap` |

### Decision 2: Exclude `Plogue sforzando` for separate user handling
- **Rationale**: REAPER instantiation testing and ELF disassembly of `sforzando.clap`, `sforzando.so`, and `libAria.so` confirmed that Plogue's Aria engine wrapper hardcodes system-level lookups (`scope = 1`) at `/opt/Plogue/sforzando/.config` (`base_dir`) and `/opt/Plogue/Aria/.config` (`path`) without falling back to `~/.config/Plogue/`, while `/opt` is `root:root`. Per the user's decision, all installed Plogue binaries, runtime directories, and REAPER INI/cache references were removed cleanly so the user can handle `Plogue sforzando` separately.
- **Alternative considered**: Creating `/opt/Plogue/` with `sudo` or binary-patching proprietary Plogue binaries — rejected per user choice to defer `Plogue sforzando`.

### Decision 3: Scan-first REAPER categorization into both `reaper-fxfolders.ini` and `reaper-fxtags.ini`
- **Rationale**: CLAP items in `reaper-fxfolders.ini` (`Type=7`) and `reaper-fxtags.ini` (`[category]`) require each plugin's internal CLAP `descriptor.id` (which REAPER resolves and caches in `reaper-clap-linux-x86_64.ini`), and VST3/VST2 items require the scanned entry names in `reaper-vstplugins64.ini`. Running a REAPER plugin scan immediately after installing plugins produces authoritative IDs/keys before writing both INI files deterministically (while REAPER is closed).
- **Alternative considered**: Hardcoding guessed CLAP IDs from binary strings before scanning — rejected because multi-plugin or JUCE/clap-wrapper binaries can differ in ID casing or sanitization, whereas reading `reaper-clap-linux-x86_64.ini` and `reaper-vstplugins64.ini` guarantees 100% key parity.

### Decision 4: Per-bundle non-Linux cleanup and companion data rules
- Strip `Contents/x86_64-win/`, `Contents/MacOS/`, and `Contents/_CodeSignature/` inside Uhhyou VST3 bundles (`CollidingCombSynth`, `DoubleLoopCymbal`, `GenericDrum`), keeping `Contents/Resources/` and `Contents/x86_64-linux/` intact, and copy `presets/Uhhyou/<Plugin>` into `~/.vst3/presets/Uhhyou/<Plugin>/`.
- Keep `clack-ue-ue-wah.vst3/Contents/x86_64-linux/middleman` (`chmod +x`) and `Contents/Resources/` intact so its embedded web UI helper executes cleanly.
- Install `Protoverb` via its own `install.sh --quiet --vst3dir="$HOME/.vst3/u-he"` (or exact equivalent copying `Protoverb/` to `~/.u-he/Protoverb` and symlinking `Protoverb.64.so` into `~/.vst3/u-he/Protoverb.vst3/Contents/x86_64-linux/Protoverb.so`).

## Risks / Trade-offs

- **Running REAPER instance overwrites INI files on exit** → Verify `pgrep -x reaper` is empty before modifying `reaper-fxfolders.ini` and `reaper-fxtags.ini`; close REAPER cleanly after the initial scan step before writing categorized INIs.
- **`reaper-vstplugins64.ini` / `reaper-clap-linux-x86_64.ini` scan failure on a specific plugin** → Inspect scan logs/caches (`reaper-clap-linux-x86_64.ini`, `reaper-vstplugins64.ini`) for all 58 expected plugins and verify runtime instantiation before finalizing categorization.
- **Duplicate plugin IDs or missing preset dirs** → Verify every plugin's `.clap` / `.vst3` / `.so` appears exactly once (no duplicate VST3/LV2 copies where CLAP exists) and test instantiating special-case plugins (`Protoverb`, `Charlatan3`, `TONE3000`, `clack-ue-ue-wah`, `Parrot`) inside REAPER.

## Migration / Verification Plan

1. Ensure REAPER is closed (`pgrep -x reaper` empty).
2. Run a deterministic installation script (into `~/.clap/`, `~/.vst3/`, `~/.vst/`, and companion data/preset paths) without modifying any source archive in `/mnt/media1/downloads/02_audio_software/LINUX/`.
3. Launch REAPER once so it scans `~/.clap/`, `~/.vst3/`, and `~/.vst/` into `reaper-clap-linux-x86_64.ini` and `reaper-vstplugins64.ini`; verify all 58 plugins appear and instantiate cleanly, then close REAPER cleanly.
4. Map every scanned plugin key to its source directory's `FX: ...` / `GEN: ...` category and update `reaper-fxfolders.ini` (`Folder0..Folder33` with `Type=7`/`3`) and `reaper-fxtags.ini` (`[category]`, preserving the 23 stock Cockos entries).
5. Reopen REAPER and verify both `My Folders` and `Categories` in the FX Browser display all 58 plugins under their matching categories, and confirm `git status` in `/home/choomaque/.config/REAPER/` keeps volatile caches/tags gitignored.
6. **Rollback**: Remove installed plugins/companion data under `~/.clap/`, `~/.vst3/`, `~/.vst/`, `~/.u-he/`, `~/.local/share/charlatan/`, `~/.config/TONE3000/`, and restore `reaper-fxfolders.ini` and `reaper-fxtags.ini` while REAPER is closed.
