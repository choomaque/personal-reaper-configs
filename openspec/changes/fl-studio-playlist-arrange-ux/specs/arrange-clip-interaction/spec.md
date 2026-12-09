# Spec Delta

## Purpose

Defines FL Studio Playlist-aligned clip interaction in Arrange View, including consistent right-click context menu vs. right-drag sweep erase, full-height clip extending and contracting via left-drag, and persistent active-clip placement memory.

## ADDED Requirements

### Requirement: Consistent right-click menu vs. right-drag clip erase
Regardless of which editing tool is currently active, an unmodified stationary right-click in Arrange View SHALL open the usual context menu, while holding and dragging the right mouse button SHALL suppress menus and marquees and continuously erase every clip touched along the drag path.

#### Scenario: Stationary right-click on a clip opens the clip context menu
- **WHEN** the user presses and releases the right mouse button on a clip without moving past the drag threshold
- **THEN** the clip SHALL remain intact and REAPER SHALL open the normal media item context menu

#### Scenario: Stationary right-click on empty track space opens the track context menu
- **WHEN** the user presses and releases the right mouse button on empty track space without moving past the drag threshold
- **THEN** REAPER SHALL open the normal Arrange/track context menu

#### Scenario: Right-click-drag erases all touched clips in one undoable step
- **WHEN** the user holds the right mouse button and drags across one or more clips (including a drag starting on a clip and moving off it)
- **THEN** no context menu or marquee selection box SHALL appear, every clip crossed along the drag path SHALL be deleted immediately, and releasing the right mouse button SHALL commit all deletions as a single undoable action

#### Scenario: Right-click-drag over empty space creates no undo entry
- **WHEN** the user holds and drags the right mouse button solely over empty track space without touching any clip
- **THEN** no marquee selection box SHALL remain and no empty undo history entry SHALL be created

#### Scenario: Modified right-mouse gestures preserve REAPER modifier behavior
- **WHEN** the user holds `Ctrl`, `Shift`, or `Alt` while right-clicking or right-dragging in Arrange View
- **THEN** the gesture SHALL pass through to REAPER's configured modifier behavior rather than triggering sweep erase

### Requirement: Full-height left-drag clip extending and contracting
Left-dragging the left or right edge of a clip SHALL extend or contract the clip cleanly across its full vertical height without corner fade handles stealing drags or introducing unwanted split/overlap fades.

#### Scenario: Extending or contracting a clip near its top corner resizes the edge
- **WHEN** the user left-drags near the top-left or top-right corner of a clip
- **THEN** Arrange View SHALL extend or contract the clip edge (snapped to grid, or unsnapped while holding `Alt`) without pulling a fade handle

#### Scenario: Extending a clip reveals empty tail without looping or crossfades
- **WHEN** the user left-drags the right edge of a clip past its original end or overlaps adjacent clips
- **THEN** the clip SHALL extend without repeating loop notches and without automatically creating split or overlap crossfades

#### Scenario: Shift-dragging a clip edge time-stretches the clip
- **WHEN** the user holds `Shift` and left-drags a clip edge (`Shift+Alt` to ignore snap)
- **THEN** the clip SHALL time-stretch smoothly to the dragged boundary

### Requirement: Persistent active-clip memory for placement
Arrange View SHALL remember the last selected or placed clip even if all timeline instances of that clip are deleted, and every newly placed copy SHALL remain independent (non-pooled).

#### Scenario: Placing a clip after deleting its last timeline copy
- **WHEN** the user selects or places a clip, deletes all visible instances of it from the timeline, and then clicks empty track space in Draw (`P`) or Paint (`B`) mode
- **THEN** Arrange View SHALL place an independent copy of that remembered clip at the grid-snapped position rather than reverting to an empty default item
