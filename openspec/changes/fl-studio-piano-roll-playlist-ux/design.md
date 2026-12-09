# Design

## Context

This fresh REAPER 7.86 installation at `/home/choomaque/.config/REAPER` runs on Linux `x86_64` in a Wayland session (`$XDG_SESSION_TYPE=wayland`), with an empty `UserPlugins/` directory, untouched defaults in `reaper.ini`, and minimal initial state in `reaper-mouse.ini`. See `proposal.md` for motivation and capability boundaries.

REAPER 7.86 natively provides `SetMouseModifier()`/`GetMouseModifier()` in ReaScript (accepting unlocalized descriptions or `MM_CTX_*` context strings), per-section keyboard bindings in `reaper-kb.ini` (section `0` = Main, section `32060` = MIDI Editor), and native item/mouse geometry APIs (`GetMousePosition`, `GetItemFromPoint`, `GetTrackFromPoint`, `GetItemStateChunk`, `SetItemStateChunk`, `AddMediaItemToTrack`, `DeleteTrackMediaItem`, `CreateNewMIDIItemInProj`, `SnapToGrid`, `SetExtState`, `SetToggleCommandState`, `RefreshToolbar2`).

## Goals / Non-Goals

**Goals:**
- Deliver FL Studio tactile muscle memory across Piano Roll and Arrange View using only native REAPER configuration and stock Lua ReaScripts (`Scripts/FL_Workflow/`).
- Keep `UserPlugins/` completely empty (no SWS, ReaPack, or `js_ReaScriptAPI` `.so` binaries) for zero Wayland mouse-hook fragility.
- Synchronize modal tools (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`) seamlessly across Main (`0`) and MIDI Editor (`32060`) contexts.
- Keep all duplicated/drawn clips independent (non-pooled) and non-looping by default.

**Non-Goals:**
- Emulating FL Studio's Channel Rack, Pattern-based shared-clip architecture, or trackless Playlist routing.
- Intercepting 0-px stationary right-click in Arrange View or Piano Roll via background OS mouse hooks (explicit Path 1 tradeoff).
- Supporting hover-without-selecting `Alt+Mousewheel` note velocity (requires SWS `BR_GetMouseCursorContext_MIDI`).

## Decisions

### 1. Path 1 (Native + Stock Lua) over Path 2 (SWS + `js_ReaScriptAPI`)
- **Decision**: Implement solely with native INI/keymap config and stock Lua scripts in `Scripts/FL_Workflow/`.
- **Rationale**: Eliminates C++ binary dependencies and Wayland/libSwell event-hook issues while covering ~85-90% of Piano Roll and Arrange tactile muscle memory natively.
- **Alternatives considered**: Installing `SWS` and `js_ReaScriptAPI` for true stationary right-click item/note erase and hover-note `Alt+Wheel` velocity; rejected due to Wayland fragility (`GDK_BACKEND=x11` dependency).

### 2. Unified Lua `SetMouseModifier` Tool Switcher over `Arrange view override A..D`
- **Decision**: Build a shared Lua tool-state module (`Scripts/FL_Workflow/fl_tools.lua`) with thin per-tool entry scripts registered in both section `0` (Main) and section `32060` (MIDI Editor), coordinated via `ExtState("FL_Workflow", "active_tool")` and `__startup.lua` (initializing to `P` Draw).
- **Rationale**: REAPER's built-in `Arrange view override A..D` (`MM_CTX_ARRANGE_A`..`D`) covers only Arrange View and provides only 4 slots with no MIDI Editor counterpart. `SetMouseModifier()` dynamically updates both `MM_CTX_MIDI_*` and Arrange `MM_CTX_*` contexts in lockstep, supports all 8 FL tools (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`), and updates toolbar toggle highlights via `SetToggleCommandState()` + `RefreshToolbar2()`.
- **Alternatives considered**: Using `Arrange view override A..D` plus separate MIDI scripts; rejected because tool state would desynchronize between editors and cap Arrange at 4 modes.

### 3. Single-Click Clip Placement via Chunk Cloning + Remembered Item
- **Decision**: In `P` (Draw) and `B` (Paint) modes, bind `MM_CTX_TRACK_CLK` to a stock Lua script that stamps an independent copy of the currently selected item (or falls back to the last-selected item cached in `ExtState` if selection was cleared) at `SnapToGrid()` on the track under `GetTrackFromPoint()`. If no item has been selected/cached yet, it creates a grid-sized MIDI item via `CreateNewMIDIItemInProj()`.
- **Rationale**: REAPER's native `MM_CTX_TRACK` (`Draw a copy of the selected media item`) fires only on drag, not stationary single-click, and does nothing if nothing is currently selected. Cloning via `GetItemStateChunk`/`SetItemStateChunk` (regenerating item/take GUIDs via `genGuid`) works for both audio and MIDI items using stock ReaScript without SWS and enforces non-pooled independence.
- **Alternatives considered**: Using `MM_CTX_TRACK` drag-only (`Draw a copy...`); retained for left-drag painting, paired with Lua `MM_CTX_TRACK_CLK` for single-click placement.

### 4. Right-Click/Drag Erase Ergonomics Without Mouse Hooks
- **Decision**:
  - In **Piano Roll**, bind `MM_CTX_MIDI_RMOUSE` (right-drag) to native `Delete notes/CC immediately (suppress right-click context menu)` (`10 m`), which deletes touched notes on both stationary right-click and right-drag sweep, and in **`D` (Delete)** tool mode bind `MM_CTX_MIDI_NOTE_CLK` -> `Erase note` and `MM_CTX_MIDI_PIANOROLL` -> `Erase notes` (verified in REAPER 7.86).
  - In **Arrange View**, retain `MM_CTX_ARRANGE_RMOUSE` as `Marquee select items` (paired with `Delete`), and in **`D` (Delete)** tool mode bind `MM_CTX_ITEM_CLK` to a Lua delete-under-mouse script (`GetItemFromPoint` + `DeleteTrackMediaItem`, wrapped in `Undo_BeginBlock2`/`Undo_EndBlock2`) while setting `MM_CTX_ITEM` drag to `No action` to prevent accidental moves. Also expose `Ctrl+Alt+Left-click` on `MM_CTX_ITEM_CLK` as an optional instant clip delete without switching tools.
- **Rationale**: Native `MM_CTX_ARRANGE_RMOUSE` has no erase action and stock ReaScript lacks `GetMouseState` for drag-sweeping in Arrange. Combining `D` mode (click-to-delete) with `Ctrl+Alt+Click` and right-drag marquee+`Delete` avoids accidental clicks and keeps all Wayland input native.

### 5. Static Modifier & Mousewheel Layout + Displaced Shortcuts
- **Decision**:
  - Flip drag modifiers across `MM_CTX_MIDI_*` and Arrange `MM_CTX_ITEM`/`MM_CTX_ITEMEDGE`/`MM_CTX_TRACK`: `Default`=Move/Draw (snapped), `Shift`=Copy (independent), `Alt`=Ignore snap, `Shift+Alt`=Copy ignoring snap, `Ctrl`=Marquee select, `Ctrl+Shift`=Marquee add, `Middle-drag`=2D Hand Pan (`Scroll hand` / built-in MIDI handscroll).
  - Bind mousewheel identically in Main (`0`) and MIDI Editor (`32060`): `Wheel`=Vertical scroll, `Shift+Wheel`=Horizontal scroll, `Ctrl+Wheel`=Horizontal zoom, `Alt+Wheel`=Vertical zoom; bind `Shift+Alt+Wheel` in MIDI Editor to `Edit: Adjust value for events (mousewheel/MIDI controller only)` for selected-note velocity alongside native on-note velocity handles.
  - Override single-letter keys `P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E` directly in `reaper-kb.ini` for both sections, and bind displaced essentials cleanly on non-conflicting chords (e.g., `X` or `Ctrl+Alt+S` for Split at edit cursor, `Ctrl+M` for Metronome, `Ctrl+R` for Record) plus standard FL Piano Roll edits (`Ctrl+D` Deselect, `Ctrl+B` Duplicate, `Ctrl+Q` Quantize, `Ctrl+L` Legato, `Ctrl+Up/Down` Octave, `Shift+Up/Down` Semitone).

## Risks / Trade-offs

- **Piano Roll Right-Click Context Menu Suppressed by Immediate Delete** -> Mitigation: Use the MIDI Editor menu bar, toolbar, or ruler right-click when context actions are needed; `Alt+Right-drag` remains bound to `Hand scroll`, and `D` tool maps left-click/drag to erase.
- **No Drag-Sweep Delete in Arrange Without `GetMouseState`** -> Mitigation: `D` tool deletes individual clips cleanly on Left-click (`MM_CTX_ITEM_CLK`), while Right-drag marquee + `Delete` handles bulk clip removal.
- **`SetMouseModifier` State Persists Across Restarts in `reaper-mouse.ini`** -> Mitigation: Reset tool mode to `P` (Draw) via `__startup.lua` so REAPER never boots stuck in `D` (Delete) or `C` (Slice) mode from the prior session, while keeping a clean backup of the stock `reaper-mouse.ini` and `reaper.ini`.
- **Single-Letter Key Overrides Hide Some REAPER Defaults** -> Mitigation: Preserve displaced high-frequency REAPER actions (Split at edit cursor, Metronome, Record, Markers) on explicit chorded bindings documented in `reaper-kb.ini`.
- **Selected-Item Memory for `MM_CTX_TRACK_CLK` Requires Initial Selection or Cache** -> Mitigation: Update cached item reference during placement/clicks and fall back cleanly to creating a fresh MIDI item (`CreateNewMIDIItemInProj`) if no valid item reference exists in the project.

## Migration Plan

1. Snapshot current baseline config files (`reaper.ini`, `reaper-mouse.ini`, and empty `reaper-kb.ini` state) before applying changes.
2. Create `Scripts/FL_Workflow/` Lua scripts and register them in `reaper-kb.ini` across sections `0` and `32060`, plus `__startup.lua` initialization.
3. Apply `reaper.ini` preferences, `reaper-mouse.ini` baseline modifiers, and `reaper-kb.ini` wheel/shortcut mappings.
4. Rollback: restore the backed-up INI files and remove `Scripts/FL_Workflow/` (and `__startup.lua` hook).
