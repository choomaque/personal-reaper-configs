# Proposal

## Why

While `paRt - Dark.ReaperThemeZip` darkens REAPER's arrange view, mixer, track panels, and transport, Linux REAPER's native `libSwell` windows, menus, and dialogs still fall back to `/opt/REAPER/libSwell.colortheme`'s light gray/beige Y2K palette because no resource-path colortheme override exists. Adding a git-tracked `libSwell-user.colortheme` matched to `paRt - Dark`'s charcoal and teal palette eliminates the jarring light chrome and activates REAPER 7.86's Linux dark-mode integration across miscellaneous windows and dialogs.

## What Changes

- Create a git-tracked user colortheme override at `libSwell-user.colortheme` matching `paRt - Dark` (`#2D2D2D` / `#242424` / `#1E1E1E` surfaces, `#E6E6E6` primary text, muted dark borders, and `paRt` teal selection/accent colors `#2F6351` / `#387560` / `#54B993`).
- Preserve `/opt/REAPER/libSwell.colortheme` font and sizing metrics (`Liberation Sans`, `default_font_size 13`, `menubar_height 17`, `menubar_font_size 12`, spacing/scrollbar/combo dimensions) and define all `libSwell.so` color keys so nothing resets to hardcoded internal fallback defaults.
- Verify `libSwell-user.colortheme` remains untracked by `.gitignore` exclusions (git-trackable alongside `reaper.ini` and `Scripts/`) and document the override and startup-only theme limitation in `Scripts/FL_Workflow/README.md`.
- Preserve all existing FL Studio mouse modifiers, keybindings, Arrange/MIDI edge-resize behavior, corner fade-handle settings, `reaper_fl_playlist.so`, and ReaPack/`paRt` installations unchanged.

## Capabilities

### New Capabilities

<!-- None: extends existing paRt theme configuration spec with Linux SWELL native chrome styling. -->

### Modified Capabilities

- `part-theme-installation`: Add requirement for a git-tracked Linux `libSwell-user.colortheme` override paired with `paRt - Dark` so native REAPER menus, dialogs, and Linux dark-mode misc windows match `paRt - Dark` with teal accents without altering FL Studio workflows or `.gitignore` boundaries.

## Impact

- **New git-tracked config file**: `/home/choomaque/.config/REAPER/libSwell-user.colortheme`.
- **Documentation**: `/home/choomaque/.config/REAPER/Scripts/FL_Workflow/README.md` updated with `libSwell-user.colortheme` details, startup-reload behavior, and rollback instructions.
- **Preserved files & workflows**: `reaper.ini`, `reaper-mouse.ini`, `reaper-kb.ini`, `.gitignore`, `Scripts/__startup.lua`, `Scripts/FL_Workflow/`, `Scripts/Cockos/`, `Scripts/Fleeesch/`, `ColorThemes/`, `ReaPack/`, `reapack.ini`, and `UserPlugins/*.so` remain untouched.
