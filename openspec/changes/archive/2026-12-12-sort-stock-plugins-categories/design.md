# Design

## Context

See `proposal.md` for motivation and scope, and `specs/fx-browser-folders/spec.md` for normative requirements.

Inspection of `/opt/REAPER/reaper` (REAPER 7.86), `/home/choomaque/.config/REAPER/reaper-fxfolders.ini`, `/home/choomaque/.config/REAPER/reaper-fxtags.ini`, `/home/choomaque/.config/REAPER/reaper-vstplugins64.ini`, and `/home/choomaque/.config/REAPER/reaper-jsfx.ini` establishes four technical rules for sorting REAPER stock plugins:
1. **Stock plugin inventory (248 total)**:
   - **23 Cockos VST2 plugins** (`rea*.vst.so` in `/opt/REAPER/Plugins/FX/`, indexed in `reaper-vstplugins64.ini`).
   - **224 stock JSFX** in `/home/choomaque/.config/REAPER/Effects/` (diff-identical to `/opt/REAPER/InstallData/Effects/` and indexed in `reaper-jsfx.ini`).
   - **1 built-in `Video processor`** (`/opt/REAPER/Plugins/reaper_video.so`), a programmable video FX compositor and audio-reactive visualizer.
2. **`reaper-fxfolders.ini` (`My Folders`) item types & keys**:
   - Cockos VST2: `Type=3`, `Item=<basename>` (e.g., `reacomp.vst.so`). REAPER matches `Type=3` basenames case-insensitively.
   - Stock JSFX: `Type=2`, `Item=<relative-Effects-path>` (e.g., `analysis/gain_reduction_scope`, `IX/MIDI_Tool II`, `Till/Auto-Wideness v1.0` — unquoted in INI values). REAPER matches `Type=2` items case-insensitively via `strcasecmp`.
   - Built-in `Video processor`: `Type=6`, `Item=Video processor`.
3. **`reaper-fxtags.ini` (`Categories` `[category]`) key normalization & multi-category syntax**:
   - Cockos VST2 (`Type=3`) uses the sanitized `.vst.so` basename (already stored as `rea*.vst.so`).
   - Stock JSFX (`Type=2`) keys strip everything up to and including the last `/`, strip leading whitespace/`[`, strip trailing whitespace, and replace `=` with `_` (internal spaces are preserved, e.g., `MIDI_Tool II`, `Auto-Wideness v1.0`). Keys in `reaper-fxtags.ini` are matched case-insensitively.
   - Two case-insensitive JSFX basename collisions exist across stock directories: `guitar/chorus` + `sstillwell/chorus` (`chorus` -> `FX: 06 Modulation`) and `loser/Exciter` + `sstillwell/exciter` (`Exciter` -> `FX: 09 Enrichers`). Because each pair shares the same target category, there are 222 unique case-insensitive stock JSFX keys with zero tag conflict.
   - Multiple categories in `[category]` are delimited by `|` (pipe, e.g. `reafir.vst.so=FX: 01 EQ|FX: 02 Dynamics|FX: 97 Visualizers & Monitoring`).
   - REAPER does not load `reaper-fxtags.ini` `[category]` for `Type=6` (`Video processor`), so `Video processor` lives in `reaper-fxfolders.ini` only.
4. **Live REAPER safety**: Confirm no `/opt/REAPER/reaper` process is running before editing INI files, and keep existing 58 third-party plugin entries in both files intact.

## Goals / Non-Goals

**Goals:**
- Sort all 248 REAPER stock plugins into the existing 34 `FX: ...` and `GEN: ...` folders (`Id0`..`Id33`) in `reaper-fxfolders.ini`.
- Mirror all 23 Cockos VST2 and 224 stock JSFX assignments into `reaper-fxtags.ini` `[category]` (with `|` delimiters for multi-category items) while leaving all `[developer]` entries intact.
- Reserve `FX: 14 Generators` for endless-sound FX generators, assign `Video processor` + `misc/video_sample_peeker` to `FX: 00 Utility`, and quarantine the 6 explicitly deprecated/superseded/demo stock JSFX into `FX: 98 Junk`.

**Non-Goals:**
- Adding, removing, renaming, or reordering any of the 34 `[Folders]` entries (`Name0`..`Name33`) in `reaper-fxfolders.ini`.
- Modifying `/opt/REAPER/`, `/home/choomaque/.config/REAPER/Effects/`, `reaper-jsfx.ini`, `reaper-vstplugins64.ini`, `reaper-clap-linux-x86_64.ini`, `reaper.ini`, `.gitignore`, or `[developer]` tags in `reaper-fxtags.ini`.
- Re-sorting or altering the 58 already-categorized third-party plugins.

## Decisions

### Decision 1: Dual Sync across `reaper-fxfolders.ini` and `reaper-fxtags.ini`
- **Rationale**: Mirrors the convention already used for the 58 third-party plugins so `My Folders` and `Categories` stay identical in REAPER's FX Browser (`userf_root=1` and `cat_root=1` in `reaper.ini`), while leaving `[developer]=Cockos` untouched.
- **Alternative considered**: Updating `reaper-fxfolders.ini` only and keeping Cockos's 13 default `[category]` labels (`Tools`, `External`, `Dynamics`, etc.) — rejected per user preference for unified `FX:` / `GEN:` categories across both views.

### Decision 2: `FX: 14 Generators` = endless-sound generators; `GEN:` for instruments, loopers, and MIDI generators
- **Rationale**: `FX: 14 Generators` collects FX plugins that emit continuous/endless sound (`tonegenerator`, `sine_sweep`, `pinknoisegen`, `WhiteNoise`, `gaussian_noise_generator`, `lorenzattractor`, `spectropaint`, `spectral_hold`), whereas `GEN:` categories hold playable instruments (`ReaSynth`, `ReaSynDr`, `ReaSamplOmatic5000`), live `loopsamplers/*`, and MIDI sequencers/generators (`GEN: 00 Utility`, mirroring `KV-Element` vs `KV-Element-FX`). Audio-gated or pitch-tracked synth FX (`tonegate`, `tonifier`, `tonifier2`) and MDCT sub-harmonic synthesis (`thunderkick`) stay in processing categories (`FX: 13 Gaters`, `FX: 13 Manglers Glitchers`, `FX: 09 Enrichers`).
- **Alternative considered**: Putting test noise/tone generators in `FX: 00 Utility` or `spectropaint`/`lorenzattractor` in `GEN: 05 Synth Experimental` — rejected because `FX: 14 Generators` was explicitly designated for endless-sound FX generators.

### Decision 3: Multi-category duplication with `|` and `FX: 98 Junk` quarantine
- **Rationale**: Plugins that legitimately span roles (e.g., `ReaFir`, `ReaTune`, `ReaVocode`, `ReaSamplOmatic5000`, `guitar/amp-model*`, `spectral_hold`, `eventhorizon*`, `soft_clipper`, `ozzifier`, `3x3*`/`4x4`, `delay_chorus`/`varlen`/`lowres`/`sustain`) are duplicated across each relevant `My Folders` entry and joined with `|` in `reaper-fxtags.ini` `[category]`. The 6 explicitly deprecated, superseded, or demo stock JSFX (`old_unsupported/dither`, `utility/volume`, `utility/volume_pan`, `Till/Transient-driven Auto-Pan v1.0 (Receiver)`, `Till/Transient-driven Auto-Pan v1.0 (Transmitter)`, and `analysis/zoomanalyzer`) go to `FX: 98 Junk` so legacy projects still load while keeping active folders clean.
- **Alternative considered**: Strict 1:1 categorization or dropping legacy JSFX from `My Folders` — rejected per user preference for multi-category discoverability and `FX: 98 Junk` cleanup.

### Decision 4: `Video processor` (`Type=6`) + `misc/video_sample_peeker` in `FX: 00 Utility`
- **Rationale**: Binary inspection of `/opt/REAPER/Plugins/reaper_video.so` confirms `Video processor` is a video FX/compositor/visualizer processor (`Type=6` in `reaper-fxfolders.ini`, unsupported in `reaper-fxtags.ini`) paired with `misc/video_sample_peeker` via `gmem`. Placing both in `FX: 00 Utility` keeps them together in `My Folders`.

### Complete Stock Plugin Mapping (248 Items)

#### A. Stock Cockos VST2 (`Type=3`, 23 plugins) & Built-in Video (`Type=6`, 1 plugin)

| Key (`reaper-fxfolders.ini` & `reaper-fxtags.ini`) | Type | Assigned Category / Categories |
|---|---:|---|
| `reacast.vst.so` | 3 | `FX: 00 Utility` |
| `reacomp.vst.so` | 3 | `FX: 02 Dynamics` |
| `reacontrolmidi.vst.so` | 3 | `FX: 00 Utility` |
| `readelay.vst.so` | 3 | `FX: 04 Delay` |
| `reaeq.vst.so` | 3 | `FX: 01 EQ` |
| `reafir.vst.so` | 3 | `FX: 01 EQ` \| `FX: 02 Dynamics` \| `FX: 97 Visualizers & Monitoring` |
| `reagate.vst.so` | 3 | `FX: 13 Gaters` |
| `reainsert.vst.so` | 3 | `FX: 00 Utility` |
| `realimit.vst.so` | 3 | `FX: 02 Dynamics` |
| `reaninjam.vst.so` | 3 | `FX: 00 Utility` |
| `reapitch.vst.so` | 3 | `FX: 12 Pitch Shifter` |
| `reasamplomatic.vst.so` | 3 | `GEN: 01 Sampler-Mangler` \| `GEN: 07 Everything Drum` |
| `reastream.vst.so` | 3 | `FX: 00 Utility` |
| `reasurround.vst.so` | 3 | `FX: 06 Stereo Panorama Spatial` |
| `reasurround2.vst.so` | 3 | `FX: 06 Stereo Panorama Spatial` |
| `reasyndr.vst.so` | 3 | `GEN: 07 Everything Drum` |
| `reasynth.vst.so` | 3 | `GEN: 03 Synth Classic` |
| `reatune.vst.so` | 3 | `FX: 12 Pitch Shifter` \| `FX: 97 Visualizers & Monitoring` |
| `reaverb.vst.so` | 3 | `FX: 03 Reverb` |
| `reaverbate.vst.so` | 3 | `FX: 03 Reverb` |
| `reavocode.vst.so` | 3 | `FX: 05 Filter` \| `FX: 13 Manglers Glitchers` |
| `reavoice.vst.so` | 3 | `FX: 12 Pitch Shifter` |
| `reaxcomp.vst.so` | 3 | `FX: 02 Dynamics` |
| `Video processor` | 6 | `FX: 00 Utility` (`My Folders` only) |

#### B. Stock JSFX (`Type=2`, 224 plugins)

*(In `reaper-fxtags.ini` `[category]`, each JSFX uses its case-insensitive normalized basename after `/`; `guitar/chorus` + `sstillwell/chorus` share key `chorus` = `FX: 06 Modulation` and `loser/Exciter` + `sstillwell/exciter` share key `Exciter` = `FX: 09 Enrichers`.)*

| JSFX Path (`reaper-fxfolders.ini` `Item`) | Assigned Category / Categories |
|---|---|
| `analysis/gain_reduction_scope` | `FX: 97 Visualizers & Monitoring` |
| `analysis/gfxanalyzer` | `FX: 97 Visualizers & Monitoring` |
| `analysis/gfxscope` | `FX: 97 Visualizers & Monitoring` |
| `analysis/gfxspectrograph` | `FX: 97 Visualizers & Monitoring` |
| `analysis/loudness_meter` | `FX: 97 Visualizers & Monitoring` |
| `analysis/spectropaint` | `FX: 14 Generators` |
| `analysis/WigMCVUMeter` | `FX: 97 Visualizers & Monitoring` |
| `analysis/zoomanalyzer` | `FX: 98 Junk` |
| `delay/delay` | `FX: 04 Delay` |
| `delay/delay_chfun` | `FX: 04 Delay` \| `FX: 06 Stereo Panorama Spatial` |
| `delay/delay_chorus` | `FX: 04 Delay` \| `FX: 06 Modulation` |
| `delay/delay_lowres` | `FX: 04 Delay` \| `FX: 09 Lo-Fi` |
| `delay/delay_sustain` | `FX: 04 Delay` \| `FX: 02 Dynamics` |
| `delay/delay_tone` | `FX: 04 Delay` |
| `delay/delay_varlen` | `FX: 04 Delay` \| `FX: 06 Modulation` |
| `delay/time_adjustment` | `FX: 00 Utility` \| `FX: 04 Delay` |
| `dynamics/general_dynamics` | `FX: 02 Dynamics` |
| `filters/autopeakfilter` | `FX: 05 Filter` \| `FX: 01 EQ` |
| `filters/dc_remove` | `FX: 00 Utility` \| `FX: 05 Filter` |
| `filters/mdct-filter` | `FX: 05 Filter` |
| `filters/mdct-volsweep` | `FX: 05 Filter` \| `FX: 06 Modulation` |
| `filters/resonantlowpass` | `FX: 05 Filter` |
| `filters/spectro_filter_paint` | `FX: 05 Filter` \| `FX: 13 Manglers Glitchers` |
| `filters/sweepinglowpass` | `FX: 05 Filter` \| `FX: 06 Modulation` |
| `guitar/amp-model` | `FX: 96 Guitar FX Amps` \| `FX: 96 Guitar FX Cabs` |
| `guitar/amp-model-dual` | `FX: 96 Guitar FX Amps` \| `FX: 96 Guitar FX Cabs` |
| `guitar/chorus` | `FX: 06 Modulation` |
| `guitar/distort-fuzz` | `FX: 96 Guitar FX Pedals` |
| `guitar/distortion` | `FX: 96 Guitar FX Pedals` |
| `guitar/flanger` | `FX: 06 Modulation` |
| `guitar/phaser` | `FX: 06 Modulation` |
| `guitar/tremolo` | `FX: 06 Modulation` |
| `guitar/wah` | `FX: 06 Modulation` |
| `IX/MIDI_CCRider` | `GEN: 00 Utility` \| `FX: 00 Utility` |
| `IX/MIDI_DuplicateFilter` | `FX: 00 Utility` |
| `IX/MIDI_KeyMap` | `FX: 00 Utility` |
| `IX/MIDI_KeySnap` | `FX: 00 Utility` |
| `IX/MIDI_Router` | `FX: 00 Utility` |
| `IX/MIDI_Tool` | `FX: 00 Utility` |
| `IX/MIDI_Tool II` | `FX: 00 Utility` |
| `IX/MIDI_Variant` | `GEN: 00 Utility` \| `FX: 00 Utility` |
| `IX/MIDI_Velocifier II` | `GEN: 00 Utility` \| `FX: 00 Utility` |
| `IX/MIDI_Wobulator` | `GEN: 00 Utility` |
| `IX/Mixer_8xM-1xS` | `FX: 00 Utility` |
| `IX/Mixer_8xS-1xS` | `FX: 00 Utility` |
| `IX/PhaseAdjustingRouter` | `FX: 00 Utility` |
| `IX/StereoPhaseInvert` | `FX: 00 Utility` |
| `IX/Switcher2` | `FX: 00 Utility` |
| `IX/SwixMitch` | `FX: 00 Utility` |
| `Liteon/3bandpeakfilter` | `FX: 01 EQ` \| `FX: 05 Filter` |
| `Liteon/applefilter12db` | `FX: 05 Filter` |
| `Liteon/applefilter72db` | `FX: 05 Filter` |
| `Liteon/bassmanager` | `FX: 09 Enrichers` \| `FX: 05 Filter` |
| `Liteon/butterworth24db` | `FX: 05 Filter` |
| `Liteon/cheby24db` | `FX: 05 Filter` |
| `Liteon/deesser` | `FX: 02 Dynamics` \| `FX: 05 Filter` |
| `Liteon/lorenzattractor` | `FX: 14 Generators` |
| `Liteon/moog24db` | `FX: 05 Filter` |
| `Liteon/nonlinear` | `FX: 08 Distortion Others` |
| `Liteon/np1136peaklimiter` | `FX: 02 Dynamics` |
| `Liteon/pinknoisegen` | `FX: 14 Generators` |
| `Liteon/presenceeq` | `FX: 01 EQ` |
| `Liteon/pseudostereo` | `FX: 06 Stereo Panorama Spatial` |
| `Liteon/rbjstereofilter12db` | `FX: 05 Filter` \| `FX: 06 Stereo Panorama Spatial` |
| `Liteon/ringmodulator` | `FX: 06 Modulation` \| `FX: 13 Manglers Glitchers` |
| `Liteon/shelvingfilter` | `FX: 01 EQ` \| `FX: 05 Filter` |
| `Liteon/simplelp6db` | `FX: 05 Filter` |
| `Liteon/statevariable` | `FX: 05 Filter` |
| `Liteon/tilteq` | `FX: 01 EQ` |
| `Liteon/vumetergfx` | `FX: 97 Visualizers & Monitoring` |
| `Liteon/vumetergfxsum` | `FX: 97 Visualizers & Monitoring` |
| `Liteon/waveshapermulti` | `FX: 08 Distortion Others` |
| `loopsamplers/autoloop` | `GEN: 01 Sampler-Mangler` |
| `loopsamplers/loopsampler-granul` | `GEN: 01 Sampler-Mangler` \| `FX: 13 Manglers Glitchers` |
| `loopsamplers/loopsampler-m2` | `GEN: 01 Sampler-Mangler` |
| `loopsamplers/loopsampler-m2-midi` | `GEN: 01 Sampler-Mangler` |
| `loopsamplers/super8` | `GEN: 01 Sampler-Mangler` |
| `loser/3BandEQ` | `FX: 01 EQ` |
| `loser/3BandJoiner` | `FX: 00 Utility` |
| `loser/3BandSplitter` | `FX: 00 Utility` |
| `loser/4BandEQ` | `FX: 01 EQ` |
| `loser/4BandJoiner` | `FX: 00 Utility` |
| `loser/4BandSplitter` | `FX: 00 Utility` |
| `loser/50HzKicker` | `FX: 09 Enrichers` |
| `loser/5BandJoiner` | `FX: 00 Utility` |
| `loser/5BandSplitter` | `FX: 00 Utility` |
| `loser/amplitudeModulator` | `FX: 06 Modulation` |
| `loser/CenterCanceler` | `FX: 06 Stereo Panorama Spatial` |
| `loser/Compciter` | `FX: 09 Enrichers` \| `FX: 08 Distortion Others` |
| `loser/DDC` | `FX: 02 Dynamics` |
| `loser/DVC2JS` | `FX: 02 Dynamics` |
| `loser/DVCJS` | `FX: 02 Dynamics` |
| `loser/Exciter` | `FX: 09 Enrichers` |
| `loser/gfxGoniometer` | `FX: 97 Visualizers & Monitoring` |
| `loser/masterLimiter` | `FX: 02 Dynamics` |
| `loser/MGA_JSLimiter` | `FX: 02 Dynamics` |
| `loser/MGA_JSLimiterST` | `FX: 02 Dynamics` |
| `loser/MIDI_EQ_Ducker` | `FX: 02 Dynamics` \| `FX: 01 EQ` |
| `loser/phaseMeter` | `FX: 97 Visualizers & Monitoring` |
| `loser/ppp` | `FX: 06 Stereo Panorama Spatial` \| `FX: 06 Modulation` |
| `loser/Saturation` | `FX: 08 Distortion Others` |
| `loser/SP1LimiterJS` | `FX: 02 Dynamics` |
| `loser/stereo` | `FX: 06 Stereo Panorama Spatial` |
| `loser/stereoEnhancer` | `FX: 06 Stereo Panorama Spatial` |
| `loser/StereoField` | `FX: 06 Stereo Panorama Spatial` |
| `loser/TimeDelayer` | `FX: 06 Stereo Panorama Spatial` \| `FX: 04 Delay` |
| `loser/timeDifferencePan` | `FX: 06 Stereo Panorama Spatial` |
| `loser/TransientController` | `FX: 02 Dynamics` |
| `loser/TransientKiller` | `FX: 02 Dynamics` |
| `loser/UpwardExpander` | `FX: 02 Dynamics` |
| `loser/waveShapingDstr` | `FX: 08 Distortion Others` |
| `loser/WhiteNoise` | `FX: 14 Generators` |
| `loser/ZeroCrossingMaximizer` | `FX: 02 Dynamics` |
| `meters/bit_meter` | `FX: 97 Visualizers & Monitoring` |
| `meters/dynamics_meter` | `FX: 97 Visualizers & Monitoring` |
| `midi/drumtrigger` | `FX: 00 Utility` |
| `midi/midi_arp` | `GEN: 00 Utility` \| `FX: 00 Utility` |
| `midi/midi_CC_mapper` | `FX: 00 Utility` |
| `midi/midi_choke` | `FX: 00 Utility` |
| `midi/midi_choke_group` | `FX: 00 Utility` |
| `midi/midi_chorderizer` | `FX: 00 Utility` |
| `midi/midi_chordkey` | `FX: 00 Utility` |
| `midi/midi_delay` | `FX: 00 Utility` \| `FX: 04 Delay` |
| `midi/midi_logger` | `FX: 00 Utility` \| `FX: 97 Visualizers & Monitoring` |
| `midi/midi_maptokey` | `FX: 00 Utility` |
| `midi/midi_note2channel` | `FX: 00 Utility` |
| `midi/midi_note_filter` | `FX: 00 Utility` |
| `midi/midi_note_hold` | `FX: 00 Utility` |
| `midi/midi_note_repeater` | `FX: 00 Utility` |
| `midi/midi_note_sanitizer` | `FX: 00 Utility` |
| `midi/midi_transpose` | `FX: 00 Utility` |
| `midi/midi_velocitycontrol` | `FX: 00 Utility` |
| `midi/midinoteondelay` | `FX: 00 Utility` \| `FX: 04 Delay` |
| `midi/mtc_logger` | `FX: 00 Utility` \| `FX: 97 Visualizers & Monitoring` |
| `midi/program_bank_onload` | `GEN: 00 Utility` \| `FX: 00 Utility` |
| `midi/sequencer_baby` | `GEN: 00 Utility` |
| `midi/sequencer_baby_v2` | `GEN: 00 Utility` |
| `midi/sequencer_megababy` | `GEN: 00 Utility` |
| `misc/adpcm_simulator` | `FX: 09 Lo-Fi` |
| `misc/reverseness` | `FX: 04 Delay` \| `FX: 13 Manglers Glitchers` |
| `misc/tonifier` | `FX: 13 Manglers Glitchers` \| `FX: 12 Pitch Shifter` |
| `misc/tonifier2` | `FX: 13 Manglers Glitchers` \| `FX: 12 Pitch Shifter` |
| `misc/video_sample_peeker` | `FX: 00 Utility` |
| `old_unsupported/dither` | `FX: 98 Junk` |
| `pitch/mdct-shift` | `FX: 12 Pitch Shifter` \| `FX: 13 Manglers Glitchers` |
| `pitch/octavedown` | `FX: 12 Pitch Shifter` |
| `pitch/octaveup` | `FX: 12 Pitch Shifter` |
| `pitch/pitch2` | `FX: 12 Pitch Shifter` |
| `pitch/pitchdown` | `FX: 12 Pitch Shifter` |
| `pitch/superpitch` | `FX: 12 Pitch Shifter` |
| `remaincalm_org/avocado_glitch` | `FX: 13 Manglers Glitchers` |
| `remaincalm_org/floaty_delay` | `FX: 04 Delay` \| `FX: 06 Modulation` |
| `remaincalm_org/paranoia_mangler` | `FX: 13 Manglers Glitchers` \| `FX: 09 Lo-Fi` \| `FX: 08 Distortion Others` |
| `remaincalm_org/tonegate` | `FX: 13 Gaters` \| `FX: 13 Manglers Glitchers` |
| `schwa/audio_statistics` | `FX: 97 Visualizers & Monitoring` |
| `schwa/fft_splitter` | `FX: 00 Utility` |
| `schwa/gaussian_noise_generator` | `FX: 14 Generators` |
| `schwa/midi_examine` | `FX: 00 Utility` \| `FX: 97 Visualizers & Monitoring` |
| `schwa/midi_humanizer` | `FX: 00 Utility` |
| `schwa/midi_modal_randomness` | `GEN: 00 Utility` |
| `schwa/soft_clipper` | `FX: 02 Dynamics` \| `FX: 08 Distortion Others` |
| `sstillwell/1175` | `FX: 02 Dynamics` |
| `sstillwell/3x3` | `FX: 01 EQ` \| `FX: 09 Enrichers` |
| `sstillwell/3x3_6dbSlope` | `FX: 01 EQ` \| `FX: 09 Enrichers` |
| `sstillwell/4x4` | `FX: 01 EQ` \| `FX: 09 Enrichers` |
| `sstillwell/autoexpand` | `FX: 02 Dynamics` |
| `sstillwell/badbussmojo` | `FX: 08 Distortion Others` |
| `sstillwell/badbussmojo_aa` | `FX: 08 Distortion Others` |
| `sstillwell/chorus` | `FX: 06 Modulation` |
| `sstillwell/chorus_stereo` | `FX: 06 Modulation` |
| `sstillwell/delay_pong` | `FX: 04 Delay` |
| `sstillwell/delay_tempo` | `FX: 04 Delay` |
| `sstillwell/dirtsqueeze` | `FX: 02 Dynamics` |
| `sstillwell/eventhorizon` | `FX: 02 Dynamics` \| `FX: 08 Distortion Others` |
| `sstillwell/eventhorizon2` | `FX: 02 Dynamics` \| `FX: 08 Distortion Others` |
| `sstillwell/exciter` | `FX: 09 Enrichers` |
| `sstillwell/expander` | `FX: 02 Dynamics` |
| `sstillwell/expressbus` | `FX: 02 Dynamics` |
| `sstillwell/fairlychildish` | `FX: 02 Dynamics` |
| `sstillwell/fairlychildish2` | `FX: 02 Dynamics` |
| `sstillwell/flangebaby` | `FX: 06 Modulation` |
| `sstillwell/hpflpf` | `FX: 05 Filter` |
| `sstillwell/hugebooty` | `FX: 09 Enrichers` |
| `sstillwell/louderizer` | `FX: 02 Dynamics` \| `FX: 09 Enrichers` |
| `sstillwell/louderizer_lpf` | `FX: 02 Dynamics` \| `FX: 09 Enrichers` |
| `sstillwell/majortom` | `FX: 02 Dynamics` |
| `sstillwell/mastertom` | `FX: 02 Dynamics` |
| `sstillwell/ozzifier` | `FX: 06 Modulation` \| `FX: 04 Delay` \| `FX: 12 Pitch Shifter` |
| `sstillwell/randomizer` | `GEN: 00 Utility` \| `FX: 00 Utility` |
| `sstillwell/rbj1073` | `FX: 01 EQ` \| `FX: 09 Enrichers` |
| `sstillwell/rbj4eq` | `FX: 01 EQ` |
| `sstillwell/rbj7eq` | `FX: 01 EQ` |
| `sstillwell/realoud` | `FX: 02 Dynamics` \| `FX: 09 Enrichers` |
| `sstillwell/realoud_lpf` | `FX: 02 Dynamics` \| `FX: 09 Enrichers` |
| `sstillwell/stereowidth` | `FX: 06 Stereo Panorama Spatial` |
| `sstillwell/thunderkick` | `FX: 09 Enrichers` |
| `sstillwell/volscale` | `FX: 00 Utility` |
| `sstillwell/width` | `FX: 06 Stereo Panorama Spatial` |
| `synthesis/sine_sweep` | `FX: 14 Generators` |
| `synthesis/spectral_hold` | `FX: 14 Generators` \| `FX: 13 Manglers Glitchers` |
| `synthesis/tonegenerator` | `FX: 14 Generators` |
| `Teej/rbj12eq-teej` | `FX: 01 EQ` |
| `Teej/rbj4eq-teej` | `FX: 01 EQ` |
| `Teej/rbj4notch-teej` | `FX: 05 Filter` \| `FX: 01 EQ` |
| `Till/Auto-Wideness v1.0` | `FX: 06 Stereo Panorama Spatial` |
| `Till/Transient-driven Auto-Pan v1.0 (Receiver)` | `FX: 98 Junk` |
| `Till/Transient-driven Auto-Pan v1.0 (Transmitter)` | `FX: 98 Junk` |
| `Till/Transient-driven Auto-Pan v1.1 (Receiver)` | `FX: 06 Modulation` \| `FX: 06 Stereo Panorama Spatial` |
| `Till/Transient-driven Auto-Pan v1.1 (Transmitter)` | `FX: 06 Modulation` \| `FX: 06 Stereo Panorama Spatial` |
| `utility/chanmix2` | `FX: 00 Utility` \| `FX: 06 Stereo Panorama Spatial` |
| `utility/channel_mapper` | `FX: 00 Utility` |
| `utility/channelmixer` | `FX: 00 Utility` \| `FX: 06 Stereo Panorama Spatial` |
| `utility/dither_psycho` | `FX: 00 Utility` \| `FX: 09 Lo-Fi` |
| `utility/KanakaMS5` | `FX: 00 Utility` \| `FX: 06 Stereo Panorama Spatial` |
| `utility/KanakaMSEncoder1` | `FX: 00 Utility` \| `FX: 06 Stereo Panorama Spatial` |
| `utility/phase_adjust` | `FX: 00 Utility` |
| `utility/smpte_ltc_reader` | `FX: 00 Utility` \| `FX: 97 Visualizers & Monitoring` |
| `utility/vca_follow` | `FX: 00 Utility` |
| `utility/vca_lead` | `FX: 00 Utility` |
| `utility/volume` | `FX: 98 Junk` |
| `utility/volume_pan` | `FX: 98 Junk` |
| `utility/volume_pan_sample_accurate_auto` | `FX: 00 Utility` |
| `waveshapers/graphdist` | `FX: 08 Distortion Others` |
| `waveshapers/graphdist-dyn` | `FX: 08 Distortion Others` \| `FX: 02 Dynamics` |

## Risks / Trade-offs

- **Running REAPER instance overwrites INI files on exit** → Verify `pgrep -x reaper` returns no running REAPER process before writing `reaper-fxfolders.ini` and `reaper-fxtags.ini`.
- **JSFX basename collisions in `reaper-fxtags.ini` (`chorus`, `Exciter`)** → `guitar/chorus` + `sstillwell/chorus` share `chorus` (`FX: 06 Modulation`) and `loser/Exciter` + `sstillwell/exciter` share `Exciter` (`FX: 09 Enrichers`); keeping each pair in the same category avoids any tag conflict across the 222 case-insensitive JSFX keys.
- **`Video processor` asymmetry between `My Folders` and `Categories`** → REAPER only supports `Type=6` in `reaper-fxfolders.ini` and ignores `[category]` tags for it, so `Video processor` appears in `My Folders` (`FX: 00 Utility`) only.
- **Line-ending preservation in `reaper-fxfolders.ini` / `reaper-fxtags.ini`** → Existing INI files use LF (`\n`); preserve INI formatting cleanly so REAPER loads and re-saves without spurious diffs.

## Migration Plan

1. Confirm REAPER is closed (`pgrep -x reaper` returns no REAPER PID).
2. Back up current `reaper-fxfolders.ini` and `reaper-fxtags.ini` temporarily in memory/verify existing 58 third-party mappings and `[developer]` section.
3. Update `reaper-fxfolders.ini` (`Folder0`..`Folder33`, appending `Type=3` / `Type=2` / `Type=6` entries while preserving existing third-party items and `NbFolders=34`) and `reaper-fxtags.ini` `[category]` (updating the 23 `rea*.vst.so` entries and adding the 222 unique case-insensitive normalized JSFX keys with `|`-joined multi-category values).
4. Validate counts, uniqueness per folder, exact folder name parity across both files, `[developer]` preservation, and `git status` boundaries.
5. Launch REAPER and verify `My Folders` and `Categories` in the FX Browser display all 248 stock plugins (plus the 58 third-party plugins) under their expected folders.
6. **Rollback**: Restore `reaper-fxfolders.ini` via `git checkout -- reaper-fxfolders.ini` and restore the pre-change `reaper-fxtags.ini` backup while REAPER is closed.
