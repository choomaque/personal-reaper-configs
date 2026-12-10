# Tasks

## 1. Colortheme Authoring, Metric Parity & Git Tracking

- [x] 1.1 Create `/home/choomaque/.config/REAPER/libSwell-user.colortheme` copying all font and layout metric lines from `/opt/REAPER/libSwell.colortheme` (`default_font_face Liberation Sans`, `default_font_size 13`, `menubar_height 17`, `menubar_font_size 12`, `menubar_spacing_width 8`, `menubar_margin_width 6`, `scrollbar_width 14`, `scrollbar_min_thumb_height 4`, `combo_height 20`) and defining all `libSwell.so` color keys in the `paRt - Dark` charcoal (`#2D2D2D` / `#242424` / `#1E1E1E`) and teal (`#2F6351` / `#387560` / `#54B993`) palette (`_3dface` red channel `<= 127` to trigger REAPER Linux dark mode); verify via a parse/diff script against `/opt/REAPER/libSwell.so`'s 100 supported keys that zero color or metric keys are missing or malformed
- [x] 1.2 Verify git tracking and non-interference by running `git check-ignore -v libSwell-user.colortheme` (must report non-ignored / exit non-zero) and `git status` (confirming `libSwell-user.colortheme` appears as trackable without altering `.gitignore`, `reaper-mouse.ini`, `reaper-kb.ini`, or `Scripts/__startup.lua`)
- [x] 1.3 Document `libSwell-user.colortheme`, its `paRt - Dark` pairing, the startup-only reload caveat, and rollback steps in `Scripts/FL_Workflow/README.md`, and verify the documented file paths and commands match the workspace

## 2. Live REAPER 7.86 Wayland Visual & Regression Verification

- [x] 2.1 Launch REAPER 7.86 under KDE Wayland with `paRt - Dark.ReaperThemeZip` active and verify `IsDarkMode()` reports `true` and native SWELL surfaces (menubar, context menus, Preferences, Action List, FX Browser, ReaPack Manager, scrollbars, buttons, checkboxes, combo boxes, list/tree views, tooltips) render in the dark charcoal + teal palette with readable contrast and zero light-beige fallback panels
- [x] 2.2 Verify in the same live REAPER session that existing FL Studio Arrange/MIDI workflows (`P`/`B`/`C`/`D`/`T`/`S`/`Z`/`E`, RMB click menu vs. RMB-drag sweep erase, `reaper_fl_playlist.so` attachment, disabled top-corner fade handles, and `Y` unbound) and `paRt - Theme Adjuster.lua` continue operating without regression
