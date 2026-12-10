# part-theme-installation Specification

## Purpose

Defines installation and activation of Fleeesch's `paRt` (`1.3.2`) theme family and Theme Adjuster scripts while guaranteeing full preservation of FL Studio Piano Roll, Arrange View, corner fade-handle, and keyboard/mouse workflows.

## Requirements

### Requirement: Complete installation of the paRt theme family and Theme Adjuster scripts
REAPER SHALL have all three `paRt` (`1.3.2`) theme variants (`paRt - Dark`, `paRt - Dimmed`, `paRt - Light`), Theme Adjuster scripts, bank-loading actions, and splash assets installed at their expected resource paths.

#### Scenario: Switching among installed paRt theme variants
- **WHEN** the user opens REAPER's theme selector (`Options -> Themes`) or runs `paRt - Theme Adjuster.lua`
- **THEN** `paRt - Dark`, `paRt - Dimmed`, and `paRt - Light` SHALL be selectable without missing assets or script path errors, and the Action List SHALL contain `paRt - Theme Adjuster.lua` and `paRt - Load Bank 1..8.lua`

### Requirement: FL Studio mouse, keyboard, edge-resize, and Arrange extension compatibility under paRt
Activating `paRt - Dark` and using `paRt` bank/theme scripts SHALL NOT interfere with FL Studio mouse modifiers, keybindings, Arrange edge resizing, or `reaper_fl_playlist.so` interactions.

#### Scenario: FL Studio Arrange and Piano Roll workflows work unchanged under paRt - Dark
- **WHEN** `paRt - Dark.ReaperThemeZip` is active in REAPER 7.86 under KDE Wayland
- **THEN** top-corner fade handles SHALL remain disabled (`itemfadehandle_maxwidth=0`), left-drag clip edge extending/contracting and `Shift+Edge` stretch SHALL work across full edge height, right-click vs. right-drag sweep erase and `P`/`B`/`C`/`D`/`T`/`S`/`Z`/`E` tools SHALL function as before, and `Y` SHALL remain unbound

#### Scenario: Theme Adjuster shortcuts stay scoped to its focused window
- **WHEN** `paRt - Theme Adjuster.lua` is closed or unfocused while Arrange View or the MIDI Editor has focus
- **THEN** single-letter keys (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`, `K`) and navigation chords SHALL continue triggering FL Studio workflow actions rather than Theme Adjuster controls

### Requirement: Safe omission of optional external dependencies and default launcher overrides
Installing `paRt` SHALL NOT introduce `js_ReaScriptAPI` or overwrite Cockos's default Theme Adjuster launcher, and built-in Theme Adjuster configuration slots SHALL operate without external extension dialogs.

#### Scenario: Built-in Theme Adjuster bank and slot presets work without js_ReaScriptAPI
- **WHEN** the user saves or loads `paRt` Theme Adjuster parameters using the built-in config slots (`1`–`8`) or `paRt - Load Bank 1..8.lua` without `js_ReaScriptAPI` installed
- **THEN** parameter presets SHALL apply and persist cleanly using `paRt`'s local `.partmap` configuration directory, while `Scripts/Cockos/` and `Scripts/__startup.lua` remain untouched
