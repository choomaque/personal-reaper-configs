# Spec Delta

## Purpose

Defines unified FL Studio-style drag modifiers, marquee selection, snap-bypass behavior, middle-drag panning, and mousewheel scroll and zoom bindings across Arrange View and the MIDI Editor.

## ADDED Requirements

### Requirement: FL-aligned drag and snap-bypass modifiers
The system SHALL assign move, copy, marquee selection, and snap-bypass modifier roles consistently across Arrange View items and MIDI Editor notes.

#### Scenario: Shift-drag duplicates without modifying original
- **WHEN** the user holds `Shift` and left-drags an existing note or media item
- **THEN** the editor SHALL create an independent copy at the drop position while snapping to the grid

#### Scenario: Alt-drag bypasses grid snapping
- **WHEN** the user holds `Alt` and left-drags to move, draw, or resize a note or media item
- **THEN** the editor SHALL ignore grid snapping during the drag operation

#### Scenario: Shift-Alt-drag copies while bypassing snap
- **WHEN** the user holds `Shift+Alt` and left-drags a note or media item
- **THEN** the editor SHALL create an independent copy positioned freely without grid snapping

#### Scenario: Ctrl-drag performs marquee selection
- **WHEN** the user holds `Ctrl` and left-drags across empty space or content in Arrange View or the MIDI Editor
- **THEN** the editor SHALL draw a marquee selection box selecting touched notes or items

#### Scenario: Ctrl-Shift-drag adds to marquee selection
- **WHEN** the user holds `Ctrl+Shift` and left-drags a marquee box
- **THEN** the editor SHALL add touched notes or items to the existing selection without clearing prior selections

### Requirement: Middle-mouse 2D hand panning
The system SHALL allow continuous two-dimensional panning via middle-mouse drag in both Arrange View and the MIDI Editor.

#### Scenario: Middle-drag pans viewport
- **WHEN** the user middle-drags anywhere inside Arrange View or the MIDI Editor piano roll
- **THEN** the viewport SHALL scroll smoothly in both horizontal and vertical directions following cursor motion

### Requirement: Unified mousewheel scroll and zoom bindings
The system SHALL use identical mousewheel modifier bindings for vertical scroll, horizontal scroll, horizontal zoom, and vertical zoom in both Arrange View and the MIDI Editor.

#### Scenario: Plain wheel scrolls vertically
- **WHEN** the user rotates the mousewheel without modifiers in Arrange View or the MIDI Editor
- **THEN** the viewport SHALL scroll vertically

#### Scenario: Shift-wheel scrolls horizontally
- **WHEN** the user holds `Shift` and rotates the mousewheel in Arrange View or the MIDI Editor
- **THEN** the viewport SHALL scroll horizontally

#### Scenario: Ctrl-wheel zooms horizontally
- **WHEN** the user holds `Ctrl` and rotates the mousewheel in Arrange View or the MIDI Editor
- **THEN** the viewport SHALL zoom horizontally around the view/cursor anchor

#### Scenario: Alt-wheel zooms vertically
- **WHEN** the user holds `Alt` and rotates the mousewheel in Arrange View or the MIDI Editor
- **THEN** the viewport SHALL zoom vertically
