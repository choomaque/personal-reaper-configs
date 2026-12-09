# Spec Delta

## Purpose

Defines a unified modal editing tool switcher activated by FL Studio single-letter keys (`P`, `B`, `C`, `D`, `T`, `S`, `Z`, `E`) across both Arrange View and the MIDI Editor.

## ADDED Requirements

### Requirement: Single-letter FL tool shortcuts in both editors
Pressing `P`, `B`, `C`, `D`, `T`, `S`, `Z`, or `E` in either Arrange View or the MIDI Editor SHALL activate the corresponding FL Studio tool mode across both editors simultaneously.

#### Scenario: Switching tool from MIDI Editor updates Arrange View too
- **WHEN** the user presses `D` while the MIDI Editor has focus and then switches focus to Arrange View
- **THEN** both editors SHALL operate in Delete mode without needing to re-press `D`

### Requirement: Tool-specific left-click and left-drag behaviors
Each tool mode SHALL map left-click and left-drag actions to its expected FL Studio behavior in Arrange View and the MIDI Editor while preserving `Shift`/`Ctrl`/`Alt` modifier overrides.

#### Scenario: Draw (P) and Paint (B) modes
- **WHEN** Draw (`P`) or Paint (`B`) mode is active
- **THEN** Piano Roll left-click inserts a note and left-drag inserts+moves (`P`) or paints notes (`B`), while Arrange empty-track click/drag places or draws independent copies of the active clip

#### Scenario: Slice (C) mode
- **WHEN** Slice (`C`) mode is active and the user left-clicks a note or media item
- **THEN** the clicked note or media item SHALL split at the cursor position

#### Scenario: Delete (D) mode
- **WHEN** Delete (`D`) mode is active
- **THEN** left-clicking or left-dragging notes in the Piano Roll SHALL erase notes, and left-clicking a media item in Arrange View SHALL delete that item

#### Scenario: Mute (T) mode
- **WHEN** Mute (`T`) mode is active and the user left-clicks a note or media item
- **THEN** the clicked note or media item SHALL toggle its mute state

#### Scenario: Slip (S) and Zoom (Z) and Select (E) modes
- **WHEN** Slip (`S`), Zoom (`Z`), or Select (`E`) mode is active in Arrange View
- **THEN** left-dragging an item SHALL slip its internal contents (`S`), left-dragging SHALL marquee-zoom (`Z`), or left-dragging SHALL marquee-select (`E`)

### Requirement: Startup default and active-tool feedback
The tool switcher SHALL initialize to Draw (`P`) mode at startup and update toggle states so toolbars reflect the currently active tool.

#### Scenario: Startup initializes to Draw mode
- **WHEN** REAPER launches with the FL workflow scripts installed
- **THEN** the active tool state SHALL default to Draw (`P`) with matching toolbar toggle state active
