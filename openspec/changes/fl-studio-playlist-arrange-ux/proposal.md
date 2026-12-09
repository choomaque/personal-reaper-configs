# Proposal

## Why

The previous `fl-studio-piano-roll-playlist-ux` change aligned REAPER 7.86's MIDI Piano Roll with FL Studio using stock INI settings and Lua scripts, but left Arrange View far from FL Studio Playlist muscle memory because native `MM_CTX_ARRANGE_RMOUSE` and drag contexts cannot bind custom ReaScripts or read mouse button state without a native plugin. Completing Arrange View parity requires adding a minimal, locally compiled SWELL C++ REAPER extension (`UserPlugins/reaper_fl_playlist.so`) alongside Arrange INI/mouse-modifier refinements so clip erasing, resizing, painting, slicing, and muting match FL Studio Playlist without breaking Linux Wayland/XWayland stability.

## What Changes

- Add a minimal, locally built C++ REAPER extension (`UserPlugins/reaper_fl_playlist.so`, source and build files tracked in-repo) that subclasses only REAPER's Arrange View canvas (`trackview`) via SWELL `GWLP_WNDPROC`—using zero raw `libX11` grabs, zero external daemons, and zero `[.swell]` changes so KDE Wayland/XWayland stability is preserved.
- Implement consistent right-mouse-button handling in Arrange View across all active tools: stationary single right-click (under drag threshold) replays to REAPER so clips and empty tracks open their usual context menu, while right-click-drag suppresses the context menu and marquee box and continuously sweep-erases every touched media item in one undoable step.
- **BREAKING** Upgrade Arrange View left-click and left-drag tool modes (`P` Draw, `B` Paint, `C` Slice, `D` Delete, `T` Mute, `S` Slip, `Z` Zoom, `E` Select; `Y` explicitly omitted/unchanged) so `P` stamps and moves an intact clip on empty drag instead of stretching slivers, `B` tiles consecutive grid-aligned copies on drag, `C` draws a multi-track slice line splitting all intersected clips on release, `D` and `T` sweep-erase/sweep-mute on left-drag, and `E`/`Z` start marquee selection/zoom even when dragging from over a clip.
- Align left-drag clip extending/contracting and placement ergonomics in `reaper.ini`, `reaper-mouse.ini`, `Scripts/FL_Workflow/fl_tools.lua`, and `Scripts/FL_Workflow/fl_place_clip_at_mouse.lua`: prevent top-corner fade handles from stealing edge drags, zero default split/overlap fades, keep `loopnewitems=0`, map `Shift+Edge` to time-stretch (`Move edge` / `Alt` unsnapped preserved), and cache the full active clip chunk in `ExtState` so Pen/Brush still stamp it after all timeline instances are deleted.

## Capabilities

### New Capabilities

- `arrange-clip-interaction`: FL Studio Playlist Arrange View clip manipulation covering single-RMB native context menu vs. RMB-drag continuous sweep-erase across all tools, full-height left-drag edge extend/contract without corner fade interference or split/overlap fades, `Shift+Edge` stretch, and chunk-cached active clip placement.
- `arrange-fl-tools`: One-key Arrange View tool activation (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`) coordinating SWELL `trackview` left-drag handlers (`P` stamp+move, `B` grid-tiled brush, `C` multi-track knife line, `D` sweep-erase, `T` sweep-mute, `S` slip, `Z` marquee zoom, `E` marquee select over clips) with `fl_tools.lua` and `ExtState`.

### Modified Capabilities

<!-- None: openspec/specs/ is currently empty. -->

## Impact

- **New native extension & source**: C++ plugin source/build files in-repo producing gitignored binary `/home/choomaque/.config/REAPER/UserPlugins/reaper_fl_playlist.so` (replaces empty `UserPlugins/` constraint from the prior change while preserving zero third-party binary downloads and zero Wayland breakage).
- **REAPER configuration & Lua scripts**: Updates to `reaper.ini`, `reaper-mouse.ini`, `reaper-kb.ini` (if needed for any displaced/new Arrange bindings), `Scripts/FL_Workflow/fl_tools.lua`, `Scripts/FL_Workflow/fl_place_clip_at_mouse.lua`, and `Scripts/FL_Workflow/README.md`.
- **Preserved behavior**: All existing Piano Roll (`32060`) interactions, mousewheel scroll/zoom bindings, `Shift`/`Alt`/`Ctrl` modifiers, middle-drag 2D pan, and untouched `Y` key remain intact.
