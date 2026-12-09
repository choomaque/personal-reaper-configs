# Tasks

## 1. Baseline Backup & REAPER Preference Setup

- [x] 1.1 Snapshot the untouched baseline (`reaper.ini`, `reaper-mouse.ini`, and absence of `reaper-kb.ini`) under a backup directory/archive and verify backup files match pre-edit checksums
- [x] 1.2 Configure `reaper.ini` for non-looping new/recorded/MIDI items (`loopnewitems=0` and related MIDI editor flags), single project-wide MIDI editor window, remembered note length, item auto-extension on MIDI edit, visible-grid snap, note preview, and velocity handles, verifying each setting persists across a REAPER launch/exit cycle

## 2. Stock Lua Helpers & Tool Switcher (`Scripts/FL_Workflow/`)

- [x] 2.1 Implement `Scripts/FL_Workflow/fl_tools.lua` with `SetMouseModifier()` mappings for all 8 FL tools (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`) across Arrange and MIDI contexts plus `ExtState` state tracking and toolbar toggle updates, and verify Lua syntax/runtime execution against REAPER 7.86 without errors
- [x] 2.2 Create the per-tool action entry scripts (`fl_tool_draw.lua` .. `fl_tool_select.lua`) and `Scripts/__startup.lua` initialization to Draw (`P`) mode, verifying `SetToggleCommandState()` and `RefreshToolbar2()` highlight the active tool cleanly on launch
- [x] 2.3 Implement `Scripts/FL_Workflow/fl_place_clip_at_mouse.lua` (cloning selected/cached item chunk with fresh non-pooled GUIDs via `GetItemStateChunk`/`SetItemStateChunk` onto `GetTrackFromPoint()` at `SnapToGrid()`, falling back to `CreateNewMIDIItemInProj()`) and verify single-click placement creates independent MIDI/audio clips in REAPER
- [x] 2.4 Implement `Scripts/FL_Workflow/fl_delete_item_at_mouse.lua` (`GetMousePosition` -> `GetItemFromPoint` -> `DeleteTrackMediaItem` inside `Undo_BeginBlock2`/`Undo_EndBlock2`) and verify clicking an item in `D` mode deletes it in one undoable step

## 3. Mouse Modifiers & Cross-Section Keymap (`reaper-mouse.ini` & `reaper-kb.ini`)

- [x] 3.1 Configure static `reaper-mouse.ini` baselines (`Shift`=Copy independent, `Alt`=Ignore snap, `Shift+Alt`=Copy ignoring snap, `Ctrl`=Marquee select, `Ctrl+Shift`=Marquee add, `Middle-drag`=2D Hand Pan, MIDI right-drag=`Erase notes`, Arrange right-drag=`Marquee select items`, optional `Ctrl+Alt+Click` item delete) and verify `GetMouseModifier()` returns expected actions
- [x] 3.2 Register all `Scripts/FL_Workflow/*.lua` actions and FL keybindings in `reaper-kb.ini` across both Main (`0`) and MIDI Editor (`32060`) sections (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`, mousewheel scroll/zoom bindings, `Shift+Alt+Wheel` selected-note velocity, Piano Roll editing chords `Ctrl+D`/`Ctrl+B`/`Ctrl+Q`/`Ctrl+L`/transpose, and relocated REAPER defaults), verifying no unintended section/key conflicts in REAPER's Action List
- [x] 3.3 Document the installed keybindings, displaced REAPER chord locations, and rollback instructions in `Scripts/FL_Workflow/README.md` and verify every documented path and key matches `reaper-kb.ini` and `reaper-mouse.ini`

## 4. End-to-End Wayland Muscle-Memory Verification

- [ ] 4.1 Verify Piano Roll interactions end-to-end under the live Wayland REAPER 7.86 session (single-click draw with length memory, item auto-extend without looping, right-drag erase, `D` click/drag erase, `C` split, `T` mute, `Shift`-copy, `Alt`-no-snap, `Ctrl`-marquee, middle-drag pan, and wheel scroll/zoom)
- [ ] 4.2 Verify Arrange View interactions end-to-end under the live Wayland REAPER 7.86 session (`P`/`B` single-click placement and drag-copy independence, `D` click delete, `C` split, `T` mute, `S` slip, `Z` marquee zoom, `E` select, `Shift`-copy, `Alt`-no-snap, `Ctrl`-marquee, right-drag marquee+`Delete`, middle-drag pan, and wheel scroll/zoom)
