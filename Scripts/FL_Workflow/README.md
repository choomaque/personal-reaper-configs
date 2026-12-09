# FL Studio Muscle-Memory Layer for REAPER 7.86 (Linux / Wayland)

Pure native INI/keymap configuration + stock Lua ReaScripts (`UserPlugins/` remains empty for zero Wayland mouse-hook fragility).

## Installed Files

- `reaper.ini`: Non-looping new items (`loopnewitems=0`), remember last note length (`uselastlen=1`), auto-extend parent MIDI items (`midivu=16384`), single project-wide MIDI editor window, visible-grid snap, note preview, and on-note velocity handles.
- `reaper-mouse.ini`: FL-aligned drag, snap-bypass, marquee, hand-pan, and right-drag baselines.
- `reaper-kb.ini`: Registered `FL_Workflow` Lua actions and key/mousewheel bindings across Main (`0`) and MIDI Editor (`32060`).
- `Scripts/__startup.lua`: Initializes REAPER to `Draw (P)` mode on launch.
- `Scripts/FL_Workflow/`:
  - `fl_tools.lua` (shared `SetMouseModifier` coordinator)
  - `fl_tool_draw.lua`, `fl_tool_paint.lua`, `fl_tool_slice.lua`, `fl_tool_delete.lua`, `fl_tool_mute.lua`, `fl_tool_slip.lua`, `fl_tool_zoom.lua`, `fl_tool_select.lua`
  - `fl_place_clip_at_mouse.lua`, `fl_delete_item_at_mouse.lua`, `fl_toggle_mute_item_at_mouse.lua`

## Tool Shortcuts (Main `0` & MIDI Editor `32060`)

| Key | Tool | Piano Roll (L-Click / L-Drag) | Arrange View (L-Click / L-Drag) |
|---|---|---|---|
| `P` | Draw | Insert note / Insert + move | Stamp independent clip copy (or new MIDI) / Draw clip |
| `B` | Paint | Insert note / Paint notes | Stamp independent clip copy / Draw clip |
| `C` | Slice | Split note at mouse / Marquee | Split item at cursor (`Alt` ignores snap) / Marquee |
| `D` | Delete | Erase note / Erase notes (drag) | Delete item under mouse / Marquee |
| `T` | Mute | Toggle note mute / Marquee | Toggle item mute under mouse / Marquee |
| `S` | Slip | Draw note (standard move) | Marquee / Move item contents (`Alt` ignores snap) |
| `Z` | Zoom | Deselect / Marquee | No-op click / Marquee zoom |
| `E` | Select | Deselect / Marquee | Deselect / Move item |

## Shared Mouse & Wheel Controls

- `Shift + Left-drag`: Independent (non-pooled) copy (`Shift+Alt` = copy ignoring snap)
- `Alt + Left-drag`: Move / draw / resize ignoring snap
- `Ctrl + Left-drag`: Marquee select (`Ctrl+Shift` = add to marquee)
- `Middle-drag`: 2D Hand Pan
- `Ctrl+Alt + Left-click` (Arrange item): Instant delete clip without switching to `D`
- `Piano Roll Right-click / Right-drag`: `Delete notes/CC immediately (suppress right-click context menu)` (`Alt + Right-drag` = Hand scroll; use the MIDI Editor menu bar, toolbar, or ruler right-click for context options)
- `Arrange Right-drag`: `Marquee select items` (press `Delete` to remove selected clips)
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

## Rollback

Restore the untouched baseline from `Backups/baseline-fresh/`:

```bash
cp -p /home/choomaque/.config/REAPER/Backups/baseline-fresh/reaper.ini /home/choomaque/.config/REAPER/reaper.ini
cp -p /home/choomaque/.config/REAPER/Backups/baseline-fresh/reaper-mouse.ini /home/choomaque/.config/REAPER/reaper-mouse.ini
rm -f /home/choomaque/.config/REAPER/reaper-kb.ini /home/choomaque/.config/REAPER/Scripts/__startup.lua
rm -rf /home/choomaque/.config/REAPER/Scripts/FL_Workflow
```
