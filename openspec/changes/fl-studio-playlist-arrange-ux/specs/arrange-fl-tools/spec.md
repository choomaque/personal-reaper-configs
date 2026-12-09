# Spec Delta

## Purpose

Defines FL Studio Playlist-faithful Arrange View left-click and left-drag behavior for the single-letter modal tools (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`) synchronized with the existing FL tool switcher while leaving the `Y` key unbound.

## ADDED Requirements

### Requirement: One-key FL Playlist tool activation without Y override
Pressing `P`, `B`, `C`, `D`, `T`, `S`, `Z`, or `E` SHALL activate the corresponding tool across Arrange View and the MIDI Editor simultaneously while leaving `Y` unbound from any scrub or playback tool override.

#### Scenario: Single-letter keys switch Arrange View tools immediately
- **WHEN** the user presses `P`, `B`, `C`, `D`, `T`, `S`, `Z`, or `E` in Arrange View
- **THEN** Arrange View left-click and left-drag behavior SHALL switch immediately to Draw, Paint, Slice, Delete, Mute, Slip, Zoom, or Select respectively, while pressing `Y` SHALL not trigger a playback scrub mode

### Requirement: Pen (P) stamp-and-move empty-track drag
In Draw (`P`) mode, clicking or left-dragging on empty track space SHALL place an intact independent copy of the active clip rather than stretching a drag-sized sliver, and continuing to drag SHALL reposition that newly placed clip.

#### Scenario: Slightly dragging during an empty-track Pen click places an intact clip
- **WHEN** Draw (`P`) mode is active and the user left-clicks empty track space with slight pointer motion
- **THEN** an intact full-length copy of the active clip SHALL be placed at the grid position (ignoring snap if `Alt` is held) and dragged smoothly with the cursor across tracks and timeline positions until release

#### Scenario: Dragging a clip body or edge in Pen mode preserves move, copy, and resize
- **WHEN** Draw (`P`) mode is active and the user left-drags an existing clip body or edge
- **THEN** dragging the body SHALL move the clip (`Shift` to copy independently, `Alt` to ignore snap, `Ctrl` to marquee select) and dragging the edge SHALL extend or contract it

### Requirement: Paint (B) grid-tiled clip brushing
In Paint (`B`) mode, holding left-click and dragging across empty track space SHALL continuously tile consecutive independent copies of the active clip without overlapping one another along the horizontal grid.

#### Scenario: Left-dragging horizontally in Paint mode tiles consecutive clips
- **WHEN** Paint (`B`) mode is active and the user holds left-click on empty track space and drags across multiple clip-length or grid intervals
- **THEN** consecutive independent copies of the active clip SHALL be placed side-by-side along the dragged path in a single undoable step

#### Scenario: Dragging an existing clip body or edge in Paint mode moves or resizes it
- **WHEN** Paint (`B`) mode is active and the user left-drags an existing clip body or edge
- **THEN** the clip SHALL move (`Shift` to copy) or resize identically to Draw mode

### Requirement: Slice (C) knife cut line across one or multiple tracks
In Slice (`C`) mode, left-clicking a clip SHALL split it at the cursor, and left-dragging across tracks SHALL draw a slice line and split every intersected clip on release.

#### Scenario: Left-dragging in Slice mode cuts all intersected clips across tracks
- **WHEN** Slice (`C`) mode is active and the user left-drags from one point to another across multiple tracks and clips (holding `Alt` to ignore snap, or `Shift` to constrain vertically)
- **THEN** Arrange View SHALL preview the cut line during the drag and split every intersected clip at its exact intersection time in a single undoable step upon release

### Requirement: Delete (D) and Mute (T) left-drag sweeps
In Delete (`D`) and Mute (`T`) modes, holding left-click and dragging across clips—starting either on a clip or on empty track space—SHALL continuously erase or consistently mute/unmute every touched clip.

#### Scenario: Left-dragging across clips in Delete mode erases all touched clips
- **WHEN** Delete (`D`) mode is active and the user left-drags across multiple clips
- **THEN** every touched clip SHALL be deleted immediately in a single undoable step

#### Scenario: Left-dragging across clips in Mute mode applies a consistent mute state
- **WHEN** Mute (`T`) mode is active and the user left-clicks or left-drags across multiple clips
- **THEN** the first touched clip's mute state SHALL be toggled and every subsequent clip touched during that drag SHALL be set to that same mute state in a single undoable step

### Requirement: Select (E) and Zoom (Z) drag directly over clips
In Select (`E`) and Zoom (`Z`) modes, left-dragging anywhere in the track area—even when starting directly over a clip—SHALL draw a marquee selection box or marquee zoom region respectively, while Slip (`S`) continues slipping clip contents.

#### Scenario: Left-dragging starting over a clip in Select mode draws a marquee box
- **WHEN** Select (`E`) mode is active and the user left-drags starting on top of an existing clip
- **THEN** Arrange View SHALL draw a marquee selection box rather than moving that clip

#### Scenario: Left-dragging starting over a clip in Zoom mode marquee-zooms
- **WHEN** Zoom (`Z`) mode is active and the user left-drags starting on top of an existing clip
- **THEN** Arrange View SHALL perform a marquee zoom over the dragged region

### Requirement: Native Wayland session compatibility
All Arrange View extensions, scripts, and configuration updates SHALL operate without interfering with Wayland compositor pointer routing, focus management, or existing `.swell` session settings.

#### Scenario: Arrange editing runs without breaking Wayland pointer or window handling
- **WHEN** REAPER runs inside a Linux KDE Wayland session with the Arrange View customization installed
- **THEN** Arrange click, drag, context menus, tool switching, and Piano Roll interactions SHALL operate reliably without global X11 grabs, pointer freezes, or window focus regressions
