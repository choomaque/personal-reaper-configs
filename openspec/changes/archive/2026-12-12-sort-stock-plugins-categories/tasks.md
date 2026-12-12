# Tasks

## 1. Preconditions and Baseline Validation

- [x] 1.1 Verify REAPER is closed (`pgrep -x reaper` returns no REAPER PID) and capture pre-change snapshots of `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` and `/home/choomaque/.config/REAPER/reaper-fxtags.ini` so all 58 third-party mappings and `[developer]` entries are verified before editing

## 2. Stock Plugin Categorization in INI Configs

- [x] 2.1 Update `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` (`Folder0`..`Folder33`) to add all 23 Cockos VST2 plugins (`Type=3`), all 224 stock JSFX (`Type=2`), and `Video processor` (`Type=6` in `FX: 00 Utility`) per the `design.md` mapping while keeping `NbFolders=34`, existing `Name0..33`/`Id0..33`, LF line endings, and all 58 third-party items intact, and verify via parser script that every item in `design.md` resolves in its expected folder(s) with no duplicate entries inside the same folder
- [x] 2.2 Update `/home/choomaque/.config/REAPER/reaper-fxtags.ini` `[category]` to assign matching `FX: ...` / `GEN: ...` categories (joined with `|` for multi-category items) to all 23 `rea*.vst.so` keys and all 222 unique case-insensitive normalized stock JSFX basename keys while preserving all 58 third-party entries and the entire `[developer]` section untouched, and verify via parser script 100% parity between `reaper-fxfolders.ini` (`Type=3`/`2`) and `reaper-fxtags.ini` `[category]`

## 3. REAPER FX Browser and Git Hygiene Verification

- [ ] 3.1 Launch REAPER and verify in the FX Browser (`My Folders` and `Categories`) that all 248 stock plugins (plus the 58 third-party plugins) appear in their assigned categories — including `FX: 14 Generators` endless generators, `FX: 00 Utility` (`Video processor` + `misc/video_sample_peeker`), `FX: 98 Junk` (6 deprecated/demo JSFX), multi-category items (`ReaFir`, `ReaTune`, `ReaVocode`, `ReaSamplOmatic5000`, `guitar/amp-model*`, `spectral_hold`), and `[developer]=Cockos` intact — then close REAPER cleanly and confirm INI files stay intact
- [x] 3.2 Run `git status` in `/home/choomaque/.config/REAPER/` and verify `reaper-fxfolders.ini` is tracked cleanly while `reaper-fxtags.ini`, `reaper-jsfx.ini`, `reaper-vstplugins64.ini`, and `reaper-clap-linux-x86_64.ini` remain gitignored and `reaper.ini`, `reaper-kb.ini`, and `reaper-mouse.ini` remain untouched
