# Design

## Context

See `proposal.md` for motivation. Static and binary inspection of REAPER 7.86 (`/opt/REAPER/reaper`, `/opt/REAPER/libSwell.so`, `/opt/REAPER/libSwell.colortheme`), `paRt - Dark.ReaperThemeZip`, `Scripts/Fleeesch/themes/paRt/lib/res/lua/color_palette.lua`, `reaper.ini`, and `.gitignore` established the constraints shaping this implementation:

- `libSwell.so` loads colortheme files once at startup in order: `/opt/REAPER/libSwell.colortheme`, then `<resource_path>/libSwell.colortheme`, then `<resource_path>/libSwell-user.colortheme`.
- `libSwell.so`'s colortheme parser initializes every numeric/color entry on a fresh stack buffer to `-1` and resets any omitted key to hardcoded fallback defaults (`#C0C0C0`/`#E0E0E0`/`#606060`, `default_font_size 12`, `menubar_font_size 13`, etc.) rather than inheriting values from `/opt/REAPER/libSwell.colortheme` (only `default_font_face` persists if omitted).
- `paRt - Dark.ReaperThemeZip` (`part_dark_unpacked.ReaperTheme`) sets `col_main_bg=-2137219940` and `col_nodarkmodemiscwnd=1` with light `genlist_*` / `col_main_editbk` / `windowtab_bg` entries. REAPER 7.86 checks `GetSysColor(2)` (`_3dface` red channel `<= 127`) to auto-detect dark mode on Linux; when dark mode is detected, REAPER skips those light misc-window theme overrides and delegates to `libSwell`'s dark colors.
- `reaper.ini` uses `[.swell]` `ui_scale=1.25` and `paRt - Dark.ReaperThemeZip` as active theme.
- `.gitignore` contains no rules ignoring `*.colortheme` or `libSwell-user.colortheme`.

## Goals / Non-Goals

**Goals:**
- Provide a complete, self-contained, git-trackable `/home/choomaque/.config/REAPER/libSwell-user.colortheme` calibrated to `paRt - Dark`'s neutral charcoal palette and signature teal accents.
- Preserve `/opt/REAPER/libSwell.colortheme`'s exact font and layout geometry metrics (`Liberation Sans`, font sizes, menubar/scrollbar/combo dimensions).
- Trigger REAPER 7.86's native Linux dark-mode detection cleanly so `genlist_*` and misc REAPER windows harmonize with `libSwell` and `paRt - Dark`.
- Document the override, startup-only limitation, and rollback steps in `Scripts/FL_Workflow/README.md`.

**Non-Goals:**
- Modifying `/opt/REAPER/libSwell.colortheme` (root-owned system install, lost on REAPER updates).
- Editing `paRt - Dark.ReaperThemeZip` or `Scripts/Fleeesch/` (kept stock and ReaPack-managed).
- Dynamically switching `libSwell-user.colortheme` at runtime when toggling between `paRt - Dark`, `paRt - Dimmed`, and `paRt - Light`.

## Decisions

### 1. Canonical Override Path: `libSwell-user.colortheme` in Resource Directory
- **Decision**: Create `/home/choomaque/.config/REAPER/libSwell-user.colortheme` rather than `libSwell.colortheme` or editing `/opt/REAPER/libSwell.colortheme`.
- **Rationale**: `libSwell-user.colortheme` is REAPER's highest-precedence user override file loaded last during `SWELL_dllMain`, survives REAPER upgrades under `/opt/REAPER/`, and is automatically git-tracked at the root of the REAPER config repository.
- **Alternatives considered**:
  - *Resource-dir `libSwell.colortheme`*: Lower precedence than `libSwell-user.colortheme` if a user override is ever added later; no advantage over `-user.colortheme`.
  - *Editing `/opt/REAPER/libSwell.colortheme`*: Outside the git repository and overwritten on REAPER upgrades.

### 2. Complete Colortheme Specification (Metrics + All Supported Keys)
- **Decision**: Copy all font/metric definitions from `/opt/REAPER/libSwell.colortheme` (`default_font_face Liberation Sans`, `default_font_size 13`, `menubar_height 17`, `menubar_font_size 12`, `menubar_spacing_width 8`, `menubar_margin_width 6`, `scrollbar_width 14`, `scrollbar_min_thumb_height 4`, `combo_height 20`) and explicitly populate all color keys supported by `libSwell.so` (including `button_bg`, `edit_hilight`/`edit_shadow`, `menu_*` including `menu_submenu_arrow_sel`, `menubar_*` including `menubar_bg_inactive`/`menubar_text_inactive`, `label_text*`, `combo_*`, `listview_*` including `listview_shadow`/`listview_hilight`/`listview_grid`/`listview_hdr_*`, `treeview_*`, and `group_*`).
- **Rationale**: Prevents `libSwell.so`'s parser from resetting omitted keys to bright hardcoded Win32-era defaults (`#C0C0C0`, `#E0E0E0`, `#606060`) or altering font/menubar/scrollbar metrics.
- **Alternatives considered**:
  - *Minimal color-only override file*: Rejected after disassembling `libSwell.so` (`0x45d30`/`0x45f4b`), which confirmed omitted entries fall back to hardcoded defaults rather than merging with `/opt/REAPER/libSwell.colortheme`.

### 3. `paRt - Dark` Charcoal + Teal Palette Mapping
- **Decision**: Derive surfaces, text, borders, and accents directly from `paRt - Dark` (`color_palette.lua` `color_base`/`color_dark` + `part_dark_unpacked.ReaperTheme`):
  - **Window / Menu / Bar surfaces**: `#2D2D2D` (`_3dface`, `menu_bg`, `menubar_bg`) and `#242424` (`menubar_bg_inactive`, `edit_bg_disabled`, `listview_hdr_bg`), ensuring `_3dface` red channel `0x2D` (`45 <= 127`) triggers REAPER 7.86's Linux dark-mode detection.
  - **Input / List / Tree / Scrollbar well surfaces**: `#1E1E1E` (`edit_bg`, `listview_bg`, `treeview_bg`, `checkbox_bg`, `scrollbar_bg`, `trackbar_track`) with subtle `#262626`–`#282828` grids/borders (`listview_grid`).
  - **Interactive controls & subtle bevels**: `#323232`–`#3A3A3A` (`button_bg`, `combo_bg`, `combo_bg2`, `scrollbar_fg`), `#161616`–`#1C1C1C` shadows (`_3ddkshadow`, `*_shadow`, `tab_shadow`), `#3E3E3E`–`#464646` muted highlights (`*_hilight`, `tab_hilight`, `listview_hdr_hilight`).
  - **Typography & arrows**: `#E6E6E6` primary active text (`button_text`, `menu_text`, `menubar_text`, `listview_text`, `treeview_text`, `edit_text`, `label_text`, `combo_text`, `tab_text`, `group_text`), `#B8B8B8` inactive/secondary (`menubar_text_inactive`, `listview_text_sel_inactive`, `treeview_text_sel_inactive`, `combo_arrow`), `#6E6E6E` disabled (`*_disabled`), `#2B3030`/`#D8E0E0` or `#262A2A`/`#E6E6E6` tooltips (`info_bk`/`info_text`).
  - **Teal accent & selections (confirmed Option A)**: Muted `paRt` teal `#2F6351` / `#387560` with `#E6E6E6` text for active selections (`menu_bg_sel`, `menubar_bg_sel`, `listview_bg_sel`, `treeview_bg_sel`, `edit_bg_sel`), `#383838` for inactive selections (`listview_bg_sel_inactive`, `treeview_bg_sel_inactive`), and `paRt` primary cyan-teal `#54B993` for `edit_cursor`, `progress`, `focus_hilight`, and `focusrect` (`#54B993` or `#71D2AE`).
- **Rationale**: Matches `paRt - Dark`'s visual hierarchy (`#2D2D2D` / `#242424` / `#1E1E1E`) and signature `#54B993` teal highlights while keeping text contrast (`#E6E6E6` on `#1E1E1E`/`#2D2D2D`/`#2F6351`) crisp and legible.
- **Alternatives considered**:
  - *Neutral monochrome/slate (`#466168` / `#424242`) selections*: Less cohesive with `paRt`'s teal interactive elements; user explicitly selected teal accent.

## Risks / Trade-offs

- **Risk: `libSwell-user.colortheme` is static at startup and stays dark if switching to `paRt - Light` in `Options -> Themes`** -> Mitigation: Document in `Scripts/FL_Workflow/README.md` that `libSwell-user.colortheme` targets `paRt - Dark` (and `paRt - Dimmed`) and provide one-line temporary disable/rollback (`mv` / `rm` + REAPER restart) if `paRt - Light` is used.
- **Risk: Specific control combinations (disabled text, inactive list selections, tooltip contrast, checkbox intermediate states, trackbars) have low contrast on dark backgrounds** -> Mitigation: Verify live across Preferences, Action List, FX Browser, ReaPack Manager, Theme Adjuster, and context menus on KDE Wayland and fine-tune contrast if any widget looks washed out or clipped.
- **Risk: Pre-existing unstaged `reaper.ini` modifications (`ui_scale=1.25`, `fxadd_*`) in git working tree** -> Mitigation: Avoid modifying `reaper.ini`; verify `libSwell-user.colortheme` shows up as a clean git-trackable file via `git status` and `git check-ignore`.

## Migration Plan

1. Create `/home/choomaque/.config/REAPER/libSwell-user.colortheme` with preserved metrics and the complete `paRt - Dark` teal-accent color palette.
2. Verify `git check-ignore -v libSwell-user.colortheme` returns non-ignored and `git status` surfaces the file for tracking.
3. Update `Scripts/FL_Workflow/README.md` documenting `libSwell-user.colortheme` and rollback steps.
4. Launch REAPER 7.86 under KDE Wayland and visually inspect menus, Preferences, Action List, Add FX, ReaPack dialogs, and existing FL Studio Arrange/MIDI interactions.
5. Rollback: Remove `/home/choomaque/.config/REAPER/libSwell-user.colortheme` and restart REAPER to revert native SWELL chrome to `/opt/REAPER/libSwell.colortheme`.
