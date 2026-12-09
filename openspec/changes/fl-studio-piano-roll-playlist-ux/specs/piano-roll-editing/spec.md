# Spec Delta

## Purpose

Defines FL Studio-style tactile note creation, note length memory, item auto-extension, right-drag erase, visible-grid snapping, preview auditioning, and keyboard editing shortcuts in the MIDI Editor Piano Roll.

## ADDED Requirements

### Requirement: Single-click note insertion with length memory
The MIDI Editor SHALL insert a note on a single left-click in empty piano roll space using the length of the most recently drawn or selected note.

#### Scenario: Left-click inserts note using remembered length
- **WHEN** the user selects or resizes a note to a 1/2 note length and then single left-clicks empty space in Draw or Paint mode
- **THEN** the MIDI Editor SHALL insert a 1/2 note snapped to the grid at the clicked pitch and time

#### Scenario: Left-click and drag moves newly inserted note
- **WHEN** the user left-clicks and immediately drags in empty piano roll space while Draw mode is active
- **THEN** the MIDI Editor SHALL move the newly inserted note across pitch and time in real time

### Requirement: Automatic item extension without wrap-around looping
The MIDI Editor SHALL expand non-looped MIDI items automatically when notes are inserted or moved past the current item boundary.

#### Scenario: Drawing past item end extends the item
- **WHEN** the user inserts or drags a note beyond the current right boundary of a newly created MIDI item
- **THEN** the MIDI item boundary SHALL expand to accommodate the note instead of wrapping or hiding it

### Requirement: Right-drag sweep note deletion
The MIDI Editor SHALL erase notes swept by a right-mouse drag gesture without requiring selection first.

#### Scenario: Right-drag sweeps and erases touched notes
- **WHEN** the user holds the right mouse button and drags across one or more notes in the piano roll
- **THEN** every touched note SHALL be removed immediately

### Requirement: Zoom-adaptive snapping and note feedback
The MIDI Editor SHALL snap note edits to the visible grid, audition notes during insert/edit, and expose on-note velocity handles.

#### Scenario: Visible grid governs snap resolution
- **WHEN** grid snap is enabled and the user zooms horizontally to change visible grid divisions
- **THEN** note placement and resizing SHALL snap to the currently visible grid lines

#### Scenario: Velocity handles and auditioning stay enabled
- **WHEN** the user inserts, moves, or adjusts velocity on a note
- **THEN** the note SHALL display an interactive velocity handle and trigger note preview audio when preview is active

### Requirement: Single-window piano roll reuse and standard editing shortcuts
The MIDI Editor SHALL reuse a single project-wide editor window and support standard FL Studio keyboard editing actions.

#### Scenario: Opening multiple MIDI items reuses one window
- **WHEN** the user opens a second MIDI item from Arrange View
- **THEN** the existing MIDI Editor window SHALL switch focus to that item without spawning a duplicate window

#### Scenario: Standard Piano Roll keyboard shortcuts execute expected edits
- **WHEN** the user presses `Ctrl+D`, `Ctrl+B`, `Ctrl+Q`, `Ctrl+L`, `Ctrl+Up/Down`, or `Shift+Up/Down` in the MIDI Editor
- **THEN** the editor SHALL deselect all, duplicate selection rightward, quantize, apply legato, transpose by octave, or transpose by semitone respectively
