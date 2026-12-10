# FL Studio Muscle-Memory Layer for REAPER 7.86 (Linux / Wayland)

Native INI/keymap configuration + stock Lua ReaScripts (`Scripts/FL_Workflow/`) + a minimal locally compiled SWELL Arrange extension (`Extensions/fl_playlist/` -> `UserPlugins/reaper_fl_playlist.so`) with zero raw `libX11` calls or global OS grabs for full KDE Wayland/XWayland stability.

## Installed Files

- `reaper.ini`: Non-looping new items (`loopnewitems=0`), disabled top-corner fade handles (`itemfadehandle_maxwidth=0`, `itemfade_minwidth=100000`, `itemfade_minheight=100000`, `itemfadecurve_minwidth=100000`, `itemfadecurve_minheight=100000`), zero default split/item fades (`deffadelen=0`, `defsplitxfadelen=0`, `splitautoxfade=0`), auto-crossfade & trim-behind disabled on startup, remember last note length (`uselastlen=1`), auto-extend parent MIDI items (`midivu=16384`), single project-wide MIDI editor window, and untouched `[.swell]` Wayland settings.
- `reaper-mouse.ini`: FL-aligned drag, snap-bypass, edge resize/stretch, marquee, hand-pan, and right-drag baselines.
- `reaper-kb.ini`: Registered `FL_Workflow` Lua actions and key/mousewheel bindings across Main (`0`) and MIDI Editor (`32060`). Note: `Y` remains unbound.
- `Scripts/__startup.lua`: Initializes REAPER to `Draw (P)` mode on launch, disables auto-crossfade/trim-behind/split-crossfade, and runs the clip-cache watcher.
- `Scripts/FL_Workflow/`:
  - `fl_tools.lua` (shared `SetMouseModifier` coordinator and clip chunk cache)
  - `fl_tool_draw.lua`, `fl_tool_paint.lua`, `fl_tool_slice.lua`, `fl_tool_delete.lua`, `fl_tool_mute.lua`, `fl_tool_slip.lua`, `fl_tool_zoom.lua`, `fl_tool_select.lua`
  - `fl_place_clip_at_mouse.lua`, `fl_delete_item_at_mouse.lua`, `fl_toggle_mute_item_at_mouse.lua`
  - `tests/test_fl_playlist_lua.lua` (headless LuaJIT clip-cache unit tests)
- `Extensions/fl_playlist/` -> `UserPlugins/reaper_fl_playlist.so`:
  - `reaper_fl_sdk.h`, `fl_playlist_engine.h`, `reaper_fl_playlist.cpp`, `Makefile`
  - `tests/test_fl_playlist.cpp` (C++ unit tests), `tests/reaper_integration_probe.cpp`

## Building & Testing the Arrange Extension

```bash
make -C /home/choomaque/.config/REAPER/Extensions/fl_playlist clean all test
luajit /home/choomaque/.config/REAPER/Scripts/FL_Workflow/tests/test_fl_playlist_lua.lua
```

## Tool Shortcuts (Main `0` & MIDI Editor `32060`)

| Key | Tool | Piano Roll (L-Click / L-Drag) | Arrange View (L-Click / L-Drag) |
|---|---|---|---|
| `P` | Draw | Insert note / Insert + move | Empty: stamp intact independent clip & move smoothly across tracks/grid; Clip body: move (`Shift`=copy, `Alt`=no snap); Clip edge: resize |
| `B` | Paint | Insert note / Paint notes | Empty: stamp clip & drag to tile consecutive grid-aligned copies; Clip body/edge: move/resize |
| `C` | Slice | Split note at mouse / Marquee | Click clip: split at cursor (`Alt`=no snap); Drag across tracks/clips: cut-line preview (`Shift`=vertical, `Alt`=no snap), splits all intersected clips on release |
| `D` | Delete | Erase note / Erase notes (drag) | Click or left-drag sweep across clips: erase all touched clips in one undo step |
| `T` | Mute | Toggle note mute / Marquee | Click or left-drag sweep across clips: toggle first clip & apply same mute/unmute state across all touched clips |
| `S` | Slip | Draw note (standard move) | Clip body: `Move item contents` (`Alt` ignores snap); Edge: resize |
| `Z` | Zoom | Deselect / Marquee | Drag anywhere (even starting over clips): `Marquee zoom` |
| `E` | Select | Deselect / Marquee | Drag anywhere (even starting over clips): `Marquee select items` |

Note: `Y` is intentionally left unbound (no playback/scrub override).

## Consistent Right-Mouse-Button & Edge Resize Controls

- **Arrange View Single RMB (`< 4px` motion, all tools)**: Replays stationary right-click to REAPER, opening the standard media item context menu (on a clip) or track/arrange context menu (on empty space).
- **Arrange View Right-Click-Drag (`>= 4px` motion, all tools)**: Suppresses context menus and marquee boxes and continuously sweep-erases every touched clip along the drag path in a single undoable step (empty drags create zero undo entries).
- **Modified RMB (`Ctrl`/`Shift`/`Alt` + RMB)**: Passes through directly to REAPER.
- **Clip Extending & Contracting (`MM_CTX_ITEMEDGE`)**:
  - `Left-drag` clip edge (full vertical height, including top corners): `Move edge` (snapped)
  - `Alt + Left-drag` clip edge: `Move edge ignoring snap`
  - `Shift + Left-drag` clip edge: `Stretch item` (`Shift+Alt` = `Stretch item ignoring snap`)
- **Shared Modifiers & Wheel**:
  - `Shift + Left-drag` (clip/note body): Independent (non-pooled) copy (`Shift+Alt` = copy ignoring snap)
  - `Alt + Left-drag`: Move / draw / resize ignoring snap
  - `Ctrl + Left-drag`: Marquee select (`Ctrl+Shift` = add to marquee)
  - `Middle-drag`: 2D Hand Pan
  - `Ctrl+Alt + Left-click` (Arrange item): Instant delete clip without switching tools
  - `Piano Roll Right-click / Right-drag`: `Delete notes/CC immediately (suppress right-click context menu)` (`Alt + Right-drag` = Hand scroll)
  - `Mousewheel`: Vertical scroll (`Shift+Wheel` = Horizontal scroll, `Ctrl+Wheel` = Horizontal zoom, `Alt+Wheel` = Vertical zoom, `Shift+Alt+Wheel` in MIDI Editor = Adjust selected note velocity)

## Keyboard Editing Shortcuts & Relocated REAPER Defaults

- **MIDI Editor (`32060`)**:
  - `Ctrl+D`: Edit: Unselect all
  - `Ctrl+B`: Edit: Duplicate events within time selection, if any (smart duplicate)
  - `Ctrl+Q`: Quantize notes position to grid (`Q` remains Quantize dialog)
  - `Ctrl+L`: Set note ends to start of next note (legato)
  - `Ctrl+Up` / `Ctrl+Down`: Move notes up/down one octave
  - `Shift+Up` / `Shift+Down`: Move notes up/down one semitone
  - `K`: Edit: Split notes (displaced from `S`)
  - `Alt+T`: Transpose notes... (displaced from `T`)
- **Main / Arrange (`0`)**:
  - `Ctrl+D`: Item: Unselect (clear selection of) all items
  - `Ctrl+B`: Item: Duplicate items
  - `K`: Item: Split items at edit or play cursor (select right) (displaced from `S`)
  - `Shift+P`: Track: Toggle track pan envelope visible (displaced from `P`)
  - `Ctrl+Alt+D`: Edit: Dynamic split items... (displaced from `D`)
  - `Alt+E`: Item: Open item inline editors (displaced from `E`)
  - `Ctrl+Shift+B`: View: Show project bay window (displaced from `Ctrl+B`)

## ReaPack & paRt Theme Coexistence

- **ReaPack (`v1.2.6`)**: Installed at `UserPlugins/reaper_reapack-x86_64.so` (alongside `reaper_fl_playlist.so`), storing config in `reapack.ini` and database/cache under `ReaPack/` (all gitignored).
- **Fleeesch `paRt` (`1.3.2`)**: Registered from `https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml`, installing:
  - `ColorThemes/paRt - Dark.ReaperThemeZip` (active), `paRt - Dimmed.ReaperThemeZip`, `paRt - Light.ReaperThemeZip`
  - `Scripts/Fleeesch/themes/paRt/` (`paRt - Theme Adjuster.lua`, `paRt - Restart Theme Adjuster.lua`, `paRt - Load Bank 1..8.lua`)
  - `Data/paRt/splash/paRt_splash.png`, `paRt_splash_x2.png`
- **Linux Native Chrome (`libSwell-user.colortheme`)**: Git-tracked `libSwell` colortheme override at `/home/choomaque/.config/REAPER/libSwell-user.colortheme` matching `paRt - Dark` (`#2D2D2D` / `#242424` / `#1E1E1E` charcoal surfaces + `#2F6351` / `#54B993` teal accents) while preserving `/opt/REAPER/libSwell.colortheme`'s font and layout metrics (`Liberation Sans`, `ui_scale` compatibility) and activating REAPER 7.86's Linux dark mode (`_3dface` red channel `<= 127`).
  - **Startup-only reload**: `libSwell-user.colortheme` is loaded once when REAPER starts (`libSwell.so` does not reload it dynamically when switching `.ReaperThemeZip` variants in `Options -> Themes`). If switching to `paRt - Light`, temporarily rename/remove `libSwell-user.colortheme` and restart REAPER.
- **No FL Config Interference**: `paRt`, ReaPack, and `libSwell-user.colortheme` leave `reaper-mouse.ini`, FL `KEY` bindings (`Y` remains unbound), `reaper.ini` fade-handle/loop/Wayland settings, `Scripts/__startup.lua`, and `Scripts/Cockos/` intact.
- **No `js_ReaScriptAPI` Caveat**: `js_ReaScriptAPI` is intentionally not installed. Inside `paRt - Theme Adjuster.lua`, use the built-in config slots `1`–`8` and `paRt - Load Bank 1..8.lua` actions rather than the external `.partmap` Save/Load file-browser buttons (`JS_Dialog_BrowseFor*`).

## Rollback

Revert only the Linux `libSwell` dark chrome override (and restart REAPER):

```bash
rm -f /home/choomaque/.config/REAPER/libSwell-user.colortheme
```

Disable only the Arrange C++ extension:

```bash
rm -f /home/choomaque/.config/REAPER/UserPlugins/reaper_fl_playlist.so
```

Or remove ReaPack and `paRt` while keeping the FL Studio workflow (`Backups/pre-reapack/`):

```bash
cp -p /home/choomaque/.config/REAPER/Backups/pre-reapack/reaper.ini /home/choomaque/.config/REAPER/reaper.ini
cp -p /home/choomaque/.config/REAPER/Backups/pre-reapack/reaper-mouse.ini /home/choomaque/.config/REAPER/reaper-mouse.ini
cp -p /home/choomaque/.config/REAPER/Backups/pre-reapack/reaper-kb.ini /home/choomaque/.config/REAPER/reaper-kb.ini
rm -f /home/choomaque/.config/REAPER/UserPlugins/reaper_reapack-x86_64.so /home/choomaque/.config/REAPER/reapack.ini
rm -rf /home/choomaque/.config/REAPER/ReaPack /home/choomaque/.config/REAPER/Scripts/Fleeesch /home/choomaque/.config/REAPER/Data/paRt
rm -f /home/choomaque/.config/REAPER/ColorThemes/paRt*.ReaperThemeZip
```

Or restore the untouched baseline from `Backups/baseline-fresh/`:

```bash
cp -p /home/choomaque/.config/REAPER/Backups/baseline-fresh/reaper.ini /home/choomaque/.config/REAPER/reaper.ini
cp -p /home/choomaque/.config/REAPER/Backups/baseline-fresh/reaper-mouse.ini /home/choomaque/.config/REAPER/reaper-mouse.ini
rm -f /home/choomaque/.config/REAPER/reaper-kb.ini /home/choomaque/.config/REAPER/Scripts/__startup.lua /home/choomaque/.config/REAPER/UserPlugins/reaper_fl_playlist.so
rm -rf /home/choomaque/.config/REAPER/Scripts/FL_Workflow /home/choomaque/.config/REAPER/Extensions/fl_playlist
```
