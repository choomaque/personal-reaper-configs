# Spec Delta

## Purpose

Defines FL Studio-style tactile clip interaction in Arrange View, including non-looping clip defaults, independent clip duplication, single-click clip placement, and single-click clip removal.

## ADDED Requirements

### Requirement: Non-looping independent clip defaults
Newly created or recorded media items SHALL default to non-looped playback and independent (non-pooled) edits.

#### Scenario: Dragging item edge trims or extends without looping
- **WHEN** the user drags the right edge of a newly created MIDI item past its original end
- **THEN** the item length SHALL extend without repeating loop notches or duplicating internal events

#### Scenario: Editing a copied clip does not mutate its source
- **WHEN** the user duplicates an existing MIDI item via copy-drag or clip placement and edits notes inside the copy
- **THEN** the original item's MIDI content SHALL remain unchanged

### Requirement: Single-click clip placement on empty track space
In Draw or Paint mode, single left-clicking empty Arrange View track space SHALL place an independent copy of the active clip or create a new MIDI clip at the grid-snapped cursor position.

#### Scenario: Clicking empty track space stamps the selected clip
- **WHEN** a media item is selected (or remembered as last touched) and the user single left-clicks empty track space in Draw or Paint mode
- **THEN** an independent copy of that clip SHALL be placed on the clicked track snapped to the grid

#### Scenario: Clicking empty track space with no active clip creates a MIDI item
- **WHEN** no clip has been selected or remembered and the user single left-clicks empty track space in Draw or Paint mode
- **THEN** a new grid-aligned MIDI item SHALL be created on the clicked track

### Requirement: Direct clip removal workflows
Arrange View SHALL support single-click clip deletion in Delete mode and marquee box selection on right-drag for multi-clip deletion.

#### Scenario: Left-clicking a clip in Delete mode removes it
- **WHEN** Delete mode is active and the user left-clicks a media item
- **THEN** that media item SHALL be deleted immediately in a single undoable step without accidentally dragging or moving it

#### Scenario: Right-drag selects multiple clips for deletion
- **WHEN** the user right-drags across multiple clips in Arrange View and presses `Delete`
- **THEN** the marquee-selected clips SHALL be removed
