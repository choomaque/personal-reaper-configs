# Proposal

## Why

This fresh REAPER 7.86 installation on Linux x86_64 (Wayland) uses default REAPER mouse modifiers, scroll/zoom bindings, and modal behaviors that invert FL Studio's Piano Roll and Playlist muscle memory (double-click to insert notes, `Ctrl`-drag to copy, `Shift`-drag to bypass snap, right-drag marquee instead of erase, and looping items by default). Aligning REAPER's tactile interaction layer with FL Studio via native configuration and stock Lua ReaScripts eliminates constant input friction while keeping zero C++ extension dependencies and full Wayland stability.

## What Changes

- **BREAKING** Remap core drag, marquee, snap-bypass, and mousewheel zoom/scroll modifiers across Arrange View and the MIDI Editor to match FL Studio (`Shift`=independent copy, `Alt`=ignore snap, `Ctrl`=marquee select, `Middle-drag`=2D hand pan, `Wheel`=vertical scroll, `Shift+Wheel`=horizontal scroll, `Ctrl+Wheel`=horizontal zoom, `Alt+Wheel`=vertical zoom).
- **BREAKING** Override single-letter shortcuts `P`, `B`, `C`, `D`, `T`, `S`, `Z`, and `E` in both the Main and MIDI Editor sections to act as unified FL-style modal editing tools (`Draw`, `Paint`, `Slice`, `Delete`, `Mute`, `Slip`, `Zoom`, `Select`), relocating displaced REAPER defaults where needed.
- Configure Piano Roll preferences and mouse modifiers for single-click note insertion, remembered last-note length, automatic non-looping item expansion, visible-grid snapping, note preview, velocity handles, and right-drag sweep erase.
- Add stock Lua ReaScript helpers under `Scripts/` for unified cross-editor tool switching, single-click clip placement/creation in Arrange View (`P`/`B` modes), single-click clip deletion under mouse (`D` mode), and startup initialization.
- Keep all clip copies independent (non-pooled) and exclude C++ extensions (`UserPlugins/` remains empty) to preserve zero Wayland fragility.

## Capabilities

### New Capabilities

- `editor-navigation-modifiers`: Unified FL-style mouse modifiers, modifier-key roles (`Shift`/`Alt`/`Ctrl`), 2D middle-drag panning, and mousewheel scroll/zoom bindings across Arrange View and MIDI Editor.
- `piano-roll-editing`: FL-style Piano Roll note creation, length memory, item extension, right-drag erase, visible-grid snap, preview/velocity handles, and standard MIDI editing shortcuts.
- `playlist-arrange-editing`: FL-style Arrange View clip interaction including non-looping item defaults, independent copy-drag, single-click clip placement at mouse grid, and single-click clip deletion under cursor.
- `fl-tool-modes`: Cross-section modal FL tool switcher (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`) coordinating mouse modifiers via `SetMouseModifier`, toolbar toggle feedback, and startup defaults.

### Modified Capabilities

<!-- None: no existing specs in openspec/specs/. -->

## Impact

- **REAPER configuration files**: `reaper.ini`, `reaper-mouse.ini`, `reaper-kb.ini` (created/updated in `/home/choomaque/.config/REAPER/`).
- **Stock Lua ReaScripts**: New script package under `/home/choomaque/.config/REAPER/Scripts/` registered in both Main and MIDI Editor Action List sections.
- **Runtime constraints**: Linux x86_64 Wayland native compatibility (stock REAPER 7.86 ReaScript API only; no `SWS` or `js_ReaScriptAPI` `.so` binaries in `UserPlugins/`).
- **Explicit non-goals**: Channel Rack step sequencing, FL Pattern-pool/trackless Playlist routing, stationary 0-px right-click item deletion in Arrange View, and hover-without-selecting `Alt+Wheel` note velocity.
