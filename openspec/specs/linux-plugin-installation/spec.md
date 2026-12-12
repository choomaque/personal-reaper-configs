# linux-plugin-installation Specification

## Purpose

Defines automated Linux x86_64 audio plugin extraction, format-priority installation, exclusion filtering, and runtime/preset provisioning from `/mnt/media1/downloads/02_audio_software/LINUX/` into user plugin directories for REAPER.

## Requirements

### Requirement: Format-priority plugin installation into user directories
The installer SHALL install eligible Linux x86_64 plugins from `/mnt/media1/downloads/02_audio_software/LINUX/` into `~/.clap/`, `~/.vst3/`, and `~/.vst/`, selecting one format per plugin according to `CLAP > VST3 > VST2 > LV2`.

#### Scenario: Multi-format plugin selects CLAP over VST3, VST2, and LV2
- **WHEN** a plugin archive or package provides CLAP alongside VST3, VST2, or LV2 (such as `TAL-Reverb-4`, `Parrot`, `Malibu`, `CHOWTapeModel`, `ToneTwistPlugs`, `BYOD`, `TONE3000`, `Shortcircuit XT`, `Charlatan3`, `JC303`, `Flechtwerk`, or `TomicDrumSynth`)
- **THEN** only the `.clap` binary SHALL be installed into `~/.clap/` and duplicate VST3/VST2/LV2 builds for that plugin SHALL be omitted

#### Scenario: Non-CLAP plugin prefers VST3 over LV2 and falls back to VST2
- **WHEN** a plugin package lacks CLAP and ships VST3 plus LV2 (such as `ZL Splitter`, `ZL Equalizer 2`, `ZL Limiter`, `Chameleon`, `EpochAmp`, `SmartAmp`, `ChowCentaur`, `Fuzz`, `Overdrive`, `clack-ue-ue-wah`, or `RipplerX`)
- **THEN** only the `.vst3` bundle SHALL be installed into `~/.vst3/`, while VST2-only plugins (`GClip`, `GFader`, `GMonoBass`, `GSnap`) SHALL install into `~/.vst/` and zero `.lv2` bundles SHALL be installed

### Requirement: Debian package extraction without system package installation
The installer SHALL unpack `.deb` plugin packages (including `.deb` files nested inside `.zip` archives) to extract Linux `.clap` or `.vst3` binaries into user directories without requiring `dpkg` or `apt` installation.

#### Scenario: Standalone and zipped .deb packages yield user-space binaries
- **WHEN** processing `.deb` packages such as `ChowTapeModel`, `BYOD`, `ToneLib-*`, `Chameleon`, `EpochAmp`, `SmartAmp`, `ChowCentaur`, `element`, or `clack-ue-ue-wah` (nested `.zip`)
- **THEN** the prioritized `.clap` or `.vst3` payload (including internal helper files such as `clack-ue-ue-wah.vst3/Contents/x86_64-linux/middleman` and `Resources/`) SHALL be extracted to `~/.clap/` or `~/.vst3/`

### Requirement: Exclusion of source repositories, unbuilt tarballs, and non-Linux artifacts
The installer SHALL omit source-only repositories, source tarballs lacking binary install scripts, non-Linux binaries/metadata, and non-plugin standalone tools.

#### Scenario: Source trees, non-Linux payloads, and plugin managers are excluded
- **WHEN** scanning `/mnt/media1/downloads/02_audio_software/LINUX/`
- **THEN** `Effects/00 Editor/paulxstretch/` (git source repo), `Generators/07 Everything Drum/drumgizmo-0.9.20.tar.gz` (source tarball without installer), `Generators/03 Synth Classic/TheUsualSuspects-PluginManager-2.2.30-Linux_x86_64.zip` (standalone manager app), `Generators/02 Multisample Player/LINUX_plogue-sforzando_1.982_x86_64.zip` (deferred because upstream Aria binaries hardcode root-owned `/opt/Plogue/`), Windows/macOS files (`win64`, `macos-universal.dmg`, `x86_64-win`, `MacOS`, `_CodeSignature`), and unneeded standalone executables SHALL be omitted from plugin folders

### Requirement: Companion runtime data and preset provisioning
The installer SHALL provision required companion runtime assets and factory presets so installed plugins load and function inside REAPER without missing dependencies or preset directories.

#### Scenario: Multi-file plugins receive runtime directories and presets
- **WHEN** installing `Protoverb`, `Charlatan3`, `TONE3000`, and Uhhyou VST3 plugins (`CollidingCombSynth`, `DoubleLoopCymbal`, `GenericDrum`)
- **THEN** `Protoverb` data and VST3 symlink SHALL be installed via `~/.u-he/Protoverb` -> `~/.vst3/u-he/Protoverb.vst3`, `Charlatan3` presets SHALL be installed to `~/.local/share/charlatan/presets/`, `TONE3000` factory presets SHALL be installed to `~/.config/TONE3000/Presets/Factory/`, and Uhhyou `.vstpreset` directories SHALL be installed to `~/.vst3/presets/Uhhyou/`

### Requirement: Multi-plugin package expansion and Element FX split
When an eligible archive or `.deb` packages multiple plugins, the installer SHALL install each plugin binary and support assigning `KV-Element` and `KV-Element-FX` to their respective roles.

#### Scenario: ToneTwistPlugs and Element unpack all included plugins
- **WHEN** processing `ToneTwistPlugs-v0.8-linux-x86_64.tar.xz` and `element-1.1.1-linux-x86_64.deb`
- **THEN** all six `ToneTwistPlugs` CLAP plugins (`boobtube`, `collisiondrive`, `metaltone`, `rumor`, `tubescreamer`, `valvecaster`) and both `KV-Element.clap` and `KV-Element-FX.clap` SHALL be installed into `~/.clap/`
