# Tasks

## 1. Preconditions and Folder Configuration

- [x] 1.1 Verify REAPER is not running (`pgrep -x reaper` exits non-zero) so writing configuration files cannot be overwritten on REAPER exit
- [x] 1.2 Create `/home/choomaque/.config/REAPER/reaper-fxfolders.ini` with `[Folders]` (`NbFolders=34`, `Name0..33`, `Id0..33`) and `[Folder0]..[Folder33]` (`Nb=0`) matching the 34-entry mapping in `design.md`, and verify INI keys and counts parse cleanly

## 2. Config Preservation and REAPER Verification

- [x] 2.1 Verify `reaper-fxtags.ini`, `reaper-vstplugins64.ini`, `reaper-jsfx.ini`, and `reaper.ini` remain unchanged and confirm `git status` shows `reaper-fxfolders.ini` is not excluded by `.gitignore`
- [x] 2.2 Open REAPER's FX Browser (`My Folders`) and verify all 34 empty folders (`FX: 00 Editor` through `GEN: 99 Demo Versions`, including `FX: 96 Guitar FX Amps/Pedals/Multis/Cabs` with no `FX: 96 Guitar FX` parent or `paulxstretch`) appear in exact order
