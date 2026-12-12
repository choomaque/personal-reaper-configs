# Tasks

## 1. Preconditions and Plugin Installation

- [x] 1.1 Verify REAPER is not running (`pgrep -x reaper` exits non-zero) and create `~/.clap`, `~/.vst3`, and `~/.vst`, confirming target directories exist cleanly
- [x] 1.2 Install all prioritized CLAP plugins from `/mnt/media1/downloads/02_audio_software/LINUX/` (archives, `.deb` packages, all 6 `ToneTwistPlugs`, `KV-Element` + `KV-Element-FX`, `Charlatan3` + `~/.local/share/charlatan/presets`, `TONE3000` + `~/.config/TONE3000/Presets/Factory`, and `Flechtwerk` omitting Windows/macOS files) into `~/.clap/` and verify 22 non-Plogue `.clap` files plus `Charlatan3` and `TONE3000` preset directories exist
- [x] 1.3 Install all prioritized VST3 bundles and VST2 `.so` plugins into `~/.vst3/` and `~/.vst/` (including `.deb` extractions, `clack-ue-ue-wah` with `middleman` + `Resources/`, `Protoverb` via `install.sh --quiet` into `~/.u-he/Protoverb` and `~/.vst3/u-he/`, Uhhyou bundles stripped of `x86_64-win`/`MacOS`/`_CodeSignature` with presets in `~/.vst3/presets/Uhhyou/`, and 4 GVST `.so` files in `~/.vst/`) and verify 32 `.vst3` bundles, 4 `.so` files, and zero `.lv2` / `paulxstretch` / `drumgizmo` / `TheUsualSuspects-PluginManager` entries exist
- [x] 1.4 Exclude `Plogue sforzando` (verified upstream binaries hardcode root-owned `/opt/Plogue/`, so removed `~/.clap/sforzando.clap`, `~/.local/share/Plogue/`, `~/.config/Plogue/`, and REAPER INI/cache references per user request)

## 2. REAPER Plugin Scan and Categorization

- [x] 2.1 Launch REAPER to scan `~/.clap/`, `~/.vst3/`, and `~/.vst/`, instantiate/verify all 58 third-party plugins load cleanly, close REAPER cleanly, and verify all 58 third-party plugins (`22` CLAP + `32` VST3 + `4` VST2) appear in `reaper-clap-linux-x86_64.ini` and `reaper-vstplugins64.ini` with zero failed loads and zero Plogue traces
- [x] 2.2 Populate `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` (`Folder0..Folder33`, `Type=7` for CLAP IDs and `Type=3` for VST3/VST2 basenames) and `/home/choomaque/.config/REAPER/reaper-fxtags.ini` (`[category]` sanitized plugin keys -> `FX: ...` / `GEN: ...`) while REAPER is closed, placing `KV-Element` in `GEN: 00 Utility` and `KV-Element-FX` in `FX: 00 Utility`, and verify INI counts, keys, and preservation of all 23 stock Cockos entries

## 3. End-to-End REAPER Verification and Git Hygiene

- [x] 3.1 Reopen REAPER and verify in the FX Browser (`My Folders` and `Categories`) that all 34 category folders appear with the 58 plugins assigned to their matching categories, special-case plugins (`Protoverb`, `Charlatan3`, `TONE3000`, `clack-ue-ue-wah`, `Parrot`) load cleanly, and `git status` in `/home/choomaque/.config/REAPER/` keeps `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, `reaper-clap-linux-x86_64.ini`, and `reaper.ini` untouched or properly gitignored
