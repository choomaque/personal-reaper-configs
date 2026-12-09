# Design

## Context

This REAPER 7.86 installation at `/home/choomaque/.config/REAPER` runs on Linux `x86_64` under KDE Plasma Wayland (`XDG_SESSION_TYPE=wayland`, `WAYLAND_DISPLAY=wayland-1`, `DISPLAY=:0`) and already contains the `fl-studio-piano-roll-playlist-ux` setup (`reaper.ini`, `reaper-mouse.ini`, `reaper-kb.ini`, `Scripts/__startup.lua`, and `Scripts/FL_Workflow/*.lua`). Inspecting `/opt/REAPER/libSwell.so` and `/opt/REAPER/reaper` confirms:
- `libSwell.so` loads `libgtk-3.so.0` / `libgdk-3.so.0` using `gdk_set_allowed_backends("x11")` (XWayland) and implements Win32/SWELL APIs (`SetWindowLong`, `CallWindowProc`, `SetCapture`, `ReleaseCapture`, `ScreenToClient`, `ClientToScreen`, `GetClientRect`, `InvalidateRect`, `GetAsyncKeyState`).
- REAPER 7.86's stock Lua 5.4.6 ReaScript API has `GetMousePosition()`, `GetItemFromPoint()`, `GetTrackFromPoint()`, `GetThingFromPoint()` (returns `"arrange"` inside the Arrange canvas), `SplitMediaItem()`, and `DeleteTrackMediaItem()`, **but does not expose `GetAsyncKeyState()` or allow custom ReaScripts in left-drag / right-drag mouse modifier slots**.
- `MM_CTX_ARRANGE_RMOUSE` has no delete/erase option and no context-menu suppression option, and `MM_CTX_TRACK` (`"Draw a copy of the selected media item"`) creates a single drag-resized item rather than FL Pen stamp-and-move or FL Brush tiling.
- System build tools (`/usr/bin/g++`, `/usr/bin/cmake`, `/usr/bin/make`) are available locally.

See `proposal.md` for motivation and capability boundaries, and `specs/` for observable behavioral contracts.

## Goals / Non-Goals

**Goals:**
- Deliver seamless FL Studio Playlist clip workflows in Arrange View: single-RMB native context menu vs. RMB-drag continuous clip sweep-erase across all tools, clean full-height edge extend/contract, chunk-cached clip placement, and true `P`/`B`/`C`/`D`/`T`/`S`/`Z`/`E` drag semantics.
- Keep Wayland/XWayland stability 100% intact by using only internal SWELL window subclassing (`GWLP_WNDPROC`) on `trackview` plus stock REAPER C APIs—zero raw `libX11` grabs, zero external binaries (`SWS`/`js_ReaScriptAPI`), and zero `[.swell]` overrides.
- Keep all C++ extension source and build scripts in-repo so `UserPlugins/reaper_fl_playlist.so` (gitignored per `.gitignore`) compiles cleanly and deterministically on this machine.

**Non-Goals:**
- Changing existing MIDI Piano Roll (`32060`) interactions, scroll/zoom wheel bindings, or `Ctrl`/`Shift`/`Alt` modifier roles.
- Adding `Y` (Playback/Scrub) tool bindings or audio scrubbing features.
- Replicating FL Studio's Channel Rack, Pattern Picker panel, or trackless Playlist routing.

## Decisions

### 1. Locally Compiled SWELL `trackview` Extension (`reaper_fl_playlist.so`) over `js_ReaScriptAPI` or Pure Lua
- **Decision**: Build a minimal C++ REAPER extension (`Extensions/fl_playlist/` source -> `UserPlugins/reaper_fl_playlist.so`) using `REAPER_PLUGIN_ENTRYPOINT` + `SWELLAPI_GetFunc` to subclass REAPER's `"trackview"` child `HWND` via `SetWindowLong(..., GWLP_WNDPROC, ...)`.
- **Rationale**: Pure Lua cannot read mouse button state (`VK_RBUTTON`/`VK_LBUTTON`) outside a `gfx` window or intercept `WM_RBUTTONDOWN`/`WM_MOUSEMOVE` inside `trackview`. Compared to `js_ReaScriptAPI` + 30Hz `defer` polling, a synchronous SWELL `WNDPROC` in C++ has zero polling lag, never leaves `WM_RBUTTONDOWN` stuck blocked if a Lua script crashes, requires no third-party `.so` downloads, and operates strictly inside REAPER's SWELL event loop above GDK/XWayland.
- **Alternatives considered**:
  - *Stay script-only*: Cannot implement RMB-drag sweep erase, `P` stamp-and-move, `B` brush tiling, `C` multi-track cut line, or `D`/`T` left-drag sweeps.
  - *Install `js_ReaScriptAPI` + Lua `defer`*: Possible, but adds external binary dependencies, 30Hz polling misses on fast drags, and crash-prone message-intercept state.

### 2. Right Mouse Button State Machine (`PendingRMB` -> Click Replay vs. `EraseSweep`)
- **Decision**: On unmodified `WM_RBUTTONDOWN` inside `"trackview"`, enter `PendingRMB` (`SetCapture`, record `(x0, y0)` and flags, do not forward to `orig_wndproc` yet):
  - If `WM_RBUTTONUP` arrives before `|dx| >= 4 || |dy| >= 4`: `ReleaseCapture()`, replay `WM_RBUTTONDOWN` at `(x0, y0)` followed immediately by `WM_RBUTTONUP` at `(x, y)` to `orig_wndproc` (with a re-entrancy guard flag) so REAPER opens its exact native Item or Track/Arrange context menu.
  - Once pointer moves `>= 4px`: transition to `EraseSweep`, trace interpolated screen points every ~4px along `(x0, y0) -> (cur_x, cur_y)` (and each subsequent `WM_MOUSEMOVE` segment), deleting any unique hit `MediaItem*` via `GetItemFromPoint` + `DeleteTrackMediaItem`. Start `Undo_BeginBlock2(0)` lazily on the first deleted item and commit `Undo_EndBlock2(0, "FL: Erase clips", -1)` on `WM_RBUTTONUP` / `WM_CAPTURECHANGED`.
  - If `Ctrl`, `Shift`, or `Alt` is held on `WM_RBUTTONDOWN`, pass straight through to `orig_wndproc`.
- **Rationale**: Waiting up to a 4px threshold prevents REAPER from initiating `MM_CTX_ARRANGE_RMOUSE` marquee drawing on RMB-drag while preserving 100% native REAPER right-click menus everywhere when clicked without dragging. Lazy undo creation prevents empty undo points when dragging over blank lanes.
- **Alternatives considered**: Forwarding `WM_RBUTTONDOWN` immediately and trying to cancel REAPER's marquee later; rejected because REAPER's internal drag loop captures and draws marquee boxes before an extension sees drag motion.

### 3. Left-Click/Drag Dispatch & Item Edge Protection
- **Decision**: Keep `ExtState("FL_Workflow", "active_tool")` (`draw`, `paint`, `slice`, `delete`, `mute`, `slip`, `zoom`, `select`) as the single source of truth shared between `Scripts/FL_Workflow/fl_tools.lua` and `reaper_fl_playlist.so`.
  - **Edge vs. body hit-testing** (`P`, `B`, `S`): Before intercepting `WM_LBUTTONDOWN` on an item, check if the point lies on the left/right item edge (using `GetItemFromPoint` + `GetMediaItemInfo_Value("D_POSITION"/"D_LENGTH")` converted via `GetHZoomLevel()`, e.g., within ~6px of `start` or `end`, clamped cleanly on narrow items so the center remains draggable). Edge drags always pass through to REAPER's `MM_CTX_ITEMEDGE` (`Move edge` / `Alt` unsnapped / `Shift` `Stretch item`).
  - **Empty-track / tool-specific left-drag handlers** in `reaper_fl_playlist.so`:
    - `draw` (`P`): `WM_LBUTTONDOWN` on empty track space (verified via `GetTrackFromPoint` + `GetItemFromPoint == NULL` + `GetThingFromPoint == "arrange"` and no `Ctrl` modifier) calls/replicates `fl_place_clip_at_mouse` placement (cloning selected/cached clip chunk with regenerated GUIDs or creating a 4-beat MIDI item) and tracks `WM_MOUSEMOVE` to reposition that newly placed item across tracks (`MoveMediaItemToTrack`) and snapped/unsnapped timeline positions until `WM_LBUTTONUP`.
    - `paint` (`B`): `WM_LBUTTONDOWN` on empty track places the first clip (recording step width = `D_LENGTH`, fallback grid step) and `WM_MOUSEMOVE` stamps non-overlapping consecutive independent copies along quantized horizontal slots and crossed tracks inside one undo block.
    - `slice` (`C`): `WM_LBUTTONDOWN` + `WM_MOUSEMOVE` tracks slice endpoints `(x0, y0) -> (x1, y1)` (holding `Shift` locks vertical `x1 = x0`; `Alt` bypasses `SnapToGrid`), requests `InvalidateRect` on `trackview`, draws the cut line cleanly during `WM_PAINT` after `orig_wndproc` paints, and on `WM_LBUTTONUP` intersects and splits (`SplitMediaItem`) all crossed clips in one undo block (or splits the clicked item at snapped/unsnapped mouse time on <4px click).
    - `delete` (`D`): `WM_LBUTTONDOWN` + `WM_MOUSEMOVE` sweep-deletes any touched clip (interpolating segment steps) in one undo block.
    - `mute` (`T`): `WM_LBUTTONDOWN` + `WM_MOUSEMOVE` toggles the first touched clip's `B_MUTE` to `target_mute` (`0` or `1`) and applies `target_mute` consistently to every subsequent unique clip touched during that drag in one undo block.
    - `select` (`E`) / `zoom` (`Z`): When unmodified `WM_LBUTTONDOWN` starts over a clip body (or edge), temporarily clear item-move behavior or let `MM_CTX_TRACK` marquee (`Marquee select items` / `Marquee zoom`) handle it—achieved cleanly by setting `MM_CTX_ITEM` `0` & `4` to `"Marquee select items"` in `select` mode and `"Marquee zoom"` in `zoom` mode inside `fl_tools.lua` (which REAPER supports natively when `fl_tools.lua` coordinates mouse modifiers!).
- **Rationale**: Combining native `MM_CTX_ITEM` / `MM_CTX_ITEMEDGE` (`E` marquee, `Z` zoom, `S` slip, `P`/`B` body move & edge resize) with C++ WNDPROC handlers only where REAPER lacks native semantics (`P` empty-drag move, `B` tiled paint, `C` cut line, `D`/`T` sweeps, RMB erase) minimizes custom C++ surface area and avoids duplicating REAPER's move/copy/marquee rendering.

### 4. Clip Edge Resize, Fade Handles, and Chunk Caching (`reaper.ini`, `reaper-mouse.ini`, Lua)
- **Decision**:
  - In `reaper.ini` `[reaper]`: set `itemfadehandle_maxwidth=0` and high `itemfade_minwidth`/`itemfade_minheight` (or map `MM_CTX_ITEMFADE` `0` to `"Move edge"` if supported / verify minimum fade handle hide settings in REAPER 7.86), plus `deffadelen=0`, `defsplitxfadelen=0`, and disable auto-crossfade (`splitautoxfade` / `Options: Toggle auto-crossfade` off at startup if needed) so extending, contracting, and slicing clips behave cleanly like FL Studio.
  - In `reaper-mouse.ini` & `fl_tools.lua` baseline: configure `MM_CTX_ITEMEDGE` `0`=`"Move edge"`, `1` (`Shift`)=`"Stretch item"`, `4` (`Alt`)=`"Move edge ignoring snap"`, `5` (`Shift+Alt`)=`"Stretch item ignoring snap"`.
  - In `Scripts/FL_Workflow/fl_place_clip_at_mouse.lua` (and shared with the C++ plugin via `ExtState("FL_Workflow", "last_clip_chunk")`): whenever a clip is selected or placed, cache its sanitized item state chunk (with GUIDs regenerated on read) in `ExtState`, and add an `OnProjectSelection` / click-update hook so deleting the last instance of a clip from the timeline does not fall back to a blank MIDI item.
  - Keep `Y` key completely unbound in `reaper-kb.ini` and `fl_tools.lua`.

### 5. Minimal Header Dependency for Building `reaper_fl_playlist.so`
- **Decision**: Write clean, self-contained C++17 plugin headers (`reaper_fl_sdk.h` declaring only the `reaper_plugin_info_t` struct, SWELL `HWND`/message constants, and `GetFunc`/`SWELLAPI_GetFunc` function pointers needed) compiled with `g++ -shared -fPIC -O2` directly to `/home/choomaque/.config/REAPER/UserPlugins/reaper_fl_playlist.so`, with a `Makefile` or `CMakeLists.txt` under `Extensions/fl_playlist/`.
- **Rationale**: Avoids vendoring large external SDK trees while matching REAPER 7.86's exact ABI (`REAPER_PLUGIN_VERSION 0x20E`, `SWELLAPI_GetFunc`). Note: `.gitignore` already excludes `UserPlugins/*.so`, keeping git history clean with source tracked under `Extensions/fl_playlist/`.

## Risks / Trade-offs

- **Risk: Replaying `WM_RBUTTONDOWN` + `WM_RBUTTONUP` on stationary RMB might interact unexpectedly with REAPER's internal drag threshold or `libSwell` context-menu trigger** -> Mitigation: Verify in live REAPER 7.86 under KDE Wayland (`XDG_SESSION_TYPE=wayland`) whether `trackview` opens its context menu on `WM_RBUTTONUP` vs. `WM_CONTEXTMENU`, and test both over items and over empty tracks during implementation.
- **Risk: `WM_PAINT` post-hook line rendering for Slice (`C`) could be clipped or overdrawn by REAPER child controls/double-buffering** -> Mitigation: Test SWELL `GetDC` / `WM_PAINT` drawing in `trackview` on live KDE Wayland; if `trackview` blits over `WM_PAINT`, fall back to lightweight SWELL `CreatePen`/XOR or timed `InvalidateRect` refresh cleanly inside `trackview`.
- **Risk: Intercepting `WM_LBUTTONDOWN` in `P`/`B`/`D`/`T` could swallow clicks on envelope lanes, stretch markers, or track spacers inside `trackview`** -> Mitigation: Check `GetThingFromPoint()` (`"arrange"` only) and `GetTrackFromPoint()` (`infoOut` envelope/item lane check) so clicks on envelopes/markers/spacers pass straight through to REAPER untouched.
- **Risk: `UserPlugins/reaper_fl_playlist.so` stays loaded across restarts even if scripts are edited** -> Mitigation: Keep tool lookup dynamic via `GetExtState("FL_Workflow", "active_tool")` and provide a clean disable/rollback command (`rm UserPlugins/reaper_fl_playlist.so`) alongside `Backups/`.

## Migration Plan

1. Snapshot current working INI/script state (already committed on `main` at `fb4acbe`).
2. Add `Extensions/fl_playlist/` C++ source + `Makefile` and compile `UserPlugins/reaper_fl_playlist.so`.
3. Update `reaper.ini`, `reaper-mouse.ini`, `Scripts/FL_Workflow/fl_tools.lua`, `Scripts/FL_Workflow/fl_place_clip_at_mouse.lua`, and `Scripts/FL_Workflow/README.md`.
4. Verify live on REAPER 7.86 in the KDE Wayland session (confirming single-RMB menus, RMB-drag erase, edge extend/contract, `P`/`B`/`C`/`D`/`T`/`S`/`Z`/`E` drag behaviors, `Y` untouched, and zero Wayland regressions).
5. Rollback: Remove `UserPlugins/reaper_fl_playlist.so` and restore modified scripts/INI keys via `git checkout`.
