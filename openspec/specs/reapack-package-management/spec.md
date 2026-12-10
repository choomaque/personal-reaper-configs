# reapack-package-management Specification

## Purpose

Defines ReaPack extension installation, repository registration, and non-destructive package management on REAPER 7.86 Linux `x86_64` while keeping existing FL Studio configs and git tracking boundaries intact.

## Requirements

### Requirement: Linux x86_64 ReaPack extension loads alongside existing plugins
REAPER SHALL load the Linux `x86_64` ReaPack plugin cleanly alongside the existing Arrange extension without missing shared-library dependencies or Wayland/XWayland regressions.

#### Scenario: REAPER starts with both ReaPack and the FL Arrange extension loaded
- **WHEN** REAPER 7.86 launches with ReaPack and `reaper_fl_playlist.so` present in `UserPlugins/`
- **THEN** REAPER SHALL register ReaPack actions and menu entries (`ReaPack: Synchronize packages`, `ReaPack: Browse packages...`, `ReaPack: Manage repositories...`) without loader warnings, while `reaper_fl_playlist.so` continues attaching to Arrange View cleanly

### Requirement: External repository registration and package synchronization
ReaPack SHALL register the `Fleeesch` repository (`https://github.com/Fleeesch/ReaPack-Fleeesch/raw/master/index.xml`) and synchronize its packages into REAPER's standard resource directories and Action List.

#### Scenario: Fleeesch repository sync installs package assets cleanly
- **WHEN** the `Fleeesch` repository is enabled and synchronized in ReaPack
- **THEN** ReaPack SHALL place theme archives under `ColorThemes/`, scripts under `Scripts/Fleeesch/themes/`, and splash data under `Data/`, and SHALL record the installed package state in ReaPack's registry

### Requirement: Non-destructive preservation of mouse, keyboard, and INI configurations
Installing ReaPack and synchronizing repositories SHALL NOT overwrite, delete, or modify existing mouse modifier mappings, keyboard shortcuts, or FL Studio INI preferences.

#### Scenario: Mouse modifiers and keyboard shortcuts survive ReaPack sync
- **WHEN** ReaPack registers `main` scripts from synchronized packages
- **THEN** `reaper-kb.ini` SHALL retain all existing `KEY` bindings and `FL_Workflow` `SCR` entries unchanged (with `Y` remaining unbound), `reaper-mouse.ini` SHALL retain all FL modifier mappings unchanged (aside from `Scripts/__startup.lua`'s own `Draw (P)` initialization setting `MM_CTX_MIDI_PIANOROLL` `mm_0`/`mm_4` to `12 m`/`17 m`), and `reaper.ini` FL/Wayland settings SHALL remain intact

### Requirement: Volatile ReaPack runtime files and third-party downloads stay gitignored
Repository tracking rules SHALL exclude ReaPack binaries, runtime state, caches, and ReaPack-installed third-party payloads from dirtying version control.

#### Scenario: Git status remains clean after ReaPack installation and sync
- **WHEN** ReaPack is installed, configured, and synchronized with `Fleeesch`
- **THEN** `git status` SHALL NOT show untracked ReaPack binaries (`UserPlugins/*.so`), ReaPack config/cache (`reapack.ini`, `ReaPack/`), or ReaPack-installed `paRt` themes, scripts, and splash assets
