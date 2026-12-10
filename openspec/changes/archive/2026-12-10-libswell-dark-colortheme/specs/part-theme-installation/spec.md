# Spec Delta

## ADDED Requirements

### Requirement: Git-tracked Linux native chrome dark theming paired with paRt - Dark
REAPER on Linux SHALL apply a git-tracked `libSwell-user.colortheme` override in the REAPER resource directory whose surfaces, borders, text, and teal accents match `paRt - Dark` while preserving stock font and control sizing metrics and activating REAPER's native dark-mode misc window styling.

#### Scenario: Native menus, dialogs, and miscellaneous REAPER panels render in dark paRt palette
- **WHEN** REAPER 7.86 starts on Linux with `paRt - Dark.ReaperThemeZip` active and `libSwell-user.colortheme` present in `/home/choomaque/.config/REAPER/`
- **THEN** top menu bars, context menus, Preferences, Action List, FX Browser, ReaPack dialogs, scrollbars, buttons, checkboxes, combo boxes, and tree/list views SHALL render with dark charcoal backgrounds, dark subtle borders, high-contrast light text, and `paRt` teal active highlights/selections without light-beige OS fallback chrome or unreadable dark-on-dark text

#### Scenario: Native font and layout metrics remain intact under DPI scaling
- **WHEN** `libSwell-user.colortheme` is loaded alongside `[.swell]` `ui_scale=1.25` in `reaper.ini`
- **THEN** `libSwell-user.colortheme` SHALL explicitly preserve the stock `/opt/REAPER/libSwell.colortheme` font face, font sizes, menubar dimensions, scrollbar widths, and combo box height so no native widget reverts to hardcoded fallback metrics

#### Scenario: Colortheme override remains git-trackable without disturbing FL or ReaPack config boundaries
- **WHEN** `libSwell-user.colortheme` is present and `git status` is checked
- **THEN** `libSwell-user.colortheme` SHALL NOT be matched by `.gitignore` exclusions, while `reaper-mouse.ini`, `reaper-kb.ini`, `Scripts/__startup.lua`, `Scripts/Cockos/`, and existing FL Studio Arrange/MIDI interactions remain unaffected
