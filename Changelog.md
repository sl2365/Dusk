# Dusk Changelog

## 1.34.4 — Template v0.1.91 hard steps and zero-time Gate — 31 December 2026

- Bypass generic parameter ramps for active sequencer targets with nonzero target depth when SQ ATT and SQ REL are zero or Step/Env Step is selected. Keep ordinary ramps and intrinsic engine transitions intact.
- Gate ATT/REL now span 0–100 ms (0.1 ms increments, default 2 ms). Zero gives a true instantaneous opening or closing edge; retain existing two-stage envelopes for nonzero times and route independence.
- Use the exact Template v0.1.91 helpers, adapting canonical target aliases for Dusk. Preserve parameter IDs, preset schema, existing timing and interface geometry.

## 1.34.3 — Windows compilation fix — 31 December 2026

- Prevent Windows min/max macro expansion in the new sequencer timing calculation and shared trigger helper (MSVC C2589). No DSP, UI, preset or parameter changes.

## 1.34.2 — Sequencer Direction Modes — 31 December 2026

- Split triggering from traversal: add independently selectable Env Played, Env Step, Normal, Played and Step modes per bank. Keep Forward, Reverse, Bounce, Random and Once in the direction menu.
- Played runs from the beginning of the selected traversal until release; Step advances once per MIDI phrase and holds until the next phrase. ENV variants trigger from the shared follower with 50% rising / 45% falling hysteresis. Count chord phrases once, retain Gate independence and per-target phase/polarity.
- Preserve legacy direction indices for host automation; migrate old Played presets/projects to Forward + Played. Default new mode Normal; retain all target IDs and existing preset completion.
- Same shared trigger logic in Dusk and Template. Detector edge timing is one audio block delayed to avoid cyclic ENV/SEQ control dependencies; parameter modulation remains block-rate. Standalone phrase, ENV threshold, step traversal and existing sequencer/Gate tests passed; Windows and host verification outstanding.


## 1.34.1 — ENV layout, view recall and CPU efficiency — 30 December 2026

- Match the ENV rotary size to the Gate controls, enlarge the graph and enclose the display and controls in a themed border. Move both waveform menus 5 px left.
- Remember ENV/SEQ view, expanded state and selected bank per instance across editor recreation and host project recall; presets remain independent.
- Smooth non-linear rotary travel without endpoint catches, preserving parameter ranges, automation, midpoint, legal increments, the existing bipolar centre detent and Shift precision. Animate using the matching display mapping.
- Cache unchanged detector coefficients, batch GUI target ownership lookups, skip unneeded animation scans, suspend hidden editor visual work and repaint the ENV graph only when its contents/status change. No filter DSP or modulation algorithms changed.
- Standalone numeric checks passed; Windows build and PHI visual/audio/CPU testing remain outstanding.

## 1.34.0 — Envelope follower and sidechain — 30 December 2026

- Add an independent INT/EXT envelope follower with optional mono/stereo sidechain input, Sensitivity, Attack, Release, detection HP/LP and bipolar global Depth. External input is detected only and never mixed into the main output.
- Add a read-only, dual-trace live graph and 16 independent effect destinations with bipolar per-target Depth. Sequence ENV controls and power/source buttons without creating feedback paths; apply ENV after sequencers. Preserve all three banks and Gate while changing views.
- Reorder the lower-panel header: ENV power/radio to the right of existing bank selectors; Host Sync and Animate vertically below; WAVEFORM and USER stacked. ENV replaces just the 554 × 136 grid, leaving existing sequencer target and timing positions unchanged.
- Add two theme roles, MIDI Learn/automation, preset recall and factory off state. Append eight sequencer target IDs and upgrade to schema 30, retaining older mappings. SWAP exchanges filter-specific ENV targets too.
- Standalone detector and sequencer/Gate numeric regression tests passed; full JUCE/Windows build, host routing, audio audition and all-zoom visual verification remain outstanding.

## 1.33.13 — Template v0.1.86 Link and sequencer power targets — 30 December 2026

- Port the circular Start/End Link glyph, themed paint, hit test and MIDI Learn outline directly from Template v0.1.86.
- Make both filter power LEDs and the main Power button draggable sequencer targets. Use Afterglow v1.98.8 mirrored power polarity for Bypass, preserving the host parameter and existing audio crossfades. ANIMATE displays effective LED states without writing parameters.
- Keep LED halos concentric and within their paint bounds at every GUI zoom. Retain the existing LED sizes and layout.
- Preserve existing target IDs and accept schema 27 and 28 presets; append the three new power targets in schema 29. Retain the Template v0.1.85 preset completion, detents and selector logic unchanged.
- Windows build and PHI visual/audio tests remain outstanding.

## 1.33.12 — Template v0.1.85 preset, detent and selector parity — 30 December 2026

- Complete missing preset parameters from immutable factory defaults; preserve stable Dusk target choices and validate malformed values. Save completed current state on the next preset save.
- Apply the exact Template v0.1.85 mirrored selector response to bool and choice targets in all three sequencer polarities, with thresholding of the shaped step before target depth. Cache selector counts outside the audio callback. New assignments start at full target depth.
- Use the shared centre detent slider for all bipolar controls, including fine drag and wheel crossings. Remove former endpoint snapping and unipolar catches. Preserve explicit 50% MIX detents.
- Windows build and PHI audio/visual verification outstanding.

## 1.33.11 — Theme project and preset recall — 16 December 2026

- Save and restore the selected theme path and Hide Bar in each DAW/PHI instance state; load the theme file when restoring a project and retain the stored bar state. Refresh open editor after state restoration.
- Save and restore THEME position in both theme XML and effect presets; generated INIT restores 50%. A preset changes only the artwork/gradient blend, retaining the instance’s selected theme and Hide Bar. Legacy presets without a saved blend retain the current position.
- Windows build and live PHI restart remain to be verified.

## 1.33.10 — Template v0.1.80 sequencer/Gate and theme recall — 16 December 2026

- Port the actual Template three-bank sequencer, per-target Phase, exclusive target ownership and independent Gate with GT ATT/GT REL, final-sample markers and two-stage route envelopes. Preserve all Dusk filter engines, dynamic target positions, stable target IDs, swap and routing.
- Apply approved preset/DAW schema completion, bank-local MIDI actions and theme bank colours, with independent shared Gate controls and exact shared panel geometry. Retain six sunset colours, compact dropdowns and existing INIT creation.
- Save and restore Hide Bar and THEME artwork/gradient position in theme XML, including Save, Save As and Set as Default. Older colour files without a knob value retain the current blend until resaved. Reset all restores visible bar and 50% blend.
- Update the separately supplied README and development instructions. Header-level numeric tests against Template passed; Windows build and host visual/audio verification remain outstanding.

## v1.33.9

- Removed five unused parameter names from the dropdown renderer override to resolve MSVC C4100 warnings without changing its signature or rendering.

## 1.33.8 — Six-colour right gradient — 16 December 2026

- Restore the four intermediate sunset colour roles with their original XML keys, factory colours and gradient stops. Preserve artwork fade, independent outline-free colour bar and Hide Bar. Existing themes missing these roles use factory colours. No DSP or sequencer changes. Windows build and host visuals remain unverified.

## 1.33.7 — Theme, Dropdown and INIT candidate — 16 December 2026

- Port Template artwork-to-gradient surround, outline-free bar, Hide Bar and compatible theme XML loading, retaining Dusk gradient endpoints.
- Apply compact Template dropdown rendering throughout Dusk. Create Default/INIT.duskpreset from initial parameters when absent.
- Partial integration only: existing single-bank sequencer, Gate and sound-state compatibility remain unchanged. Windows build and host tests outstanding.

## 1.33.6 — Filter Swap and Reverse Routing — 12 December 2026

- Add a monochrome two-arrow 26 x 26 px SWAP button between FILTER/DESIGNER and Routing, with Routing moved right 24 px. Exchange every paired filter parameter, including inactive architectures, power and distortion, and remap filter-specific sequencer target choices without changing their slot depths or enable states. Keep global values, MIDI mappings and automation identities fixed.
- Append `2 > 1` serial routing, preserving existing raw routing choices and existing filter algorithms. The normalised routing automation range changes with the fifth choice. Graph and engine activation support both serial orders. Live engine history is not swapped; in-host transitions and Windows build remain unverified.

## 1.33.5 — Template Sequencer Depth and Wheel Direction — 12 December 2026

- Copy Template v0.1.57 applyDepthOffset exactly: positive DEPTH interpolates every step towards full magnitude, including neutral steps, without rewriting the stored pattern. Centre and negative arithmetic is unchanged. Existing positive DEPTH settings intentionally change their modulation shape.
- Match Template DEPTH/OFFSET bounds exactly, lowering both labels and rotaries 5 px with their 68 px spacing and sizes preserved. Copy the updated DEPTH tooltip.
- Copy Template step wheel direction handling exactly: up moves the bar edge upwards and down moves it downwards in all three polarities, including Shift fine adjustment. No changes to other controls, filter DSP, Gate, parameter IDs or preset formats. Windows build and host visual/interaction verification outstanding.

## 1.33.4 — Designer Heading Refinements — 12 December 2026

- Rename OTA CELL to CELL DR, Sallen-Key C VAR to CMP VAR, Spectral Bank CNTR to CONTRST, and all SPRD captions to SPREAD in both Designers. Keep full tooltips, natural 10.5 px bold text, drag markers, control geometry and DSP unchanged.

## 1.33.3 — Designer Heading Abbreviations — 12 December 2026

- Apply the requested readable abbreviations to both filters' Designer headings, including resonance, limit, core, loop, stage, decay, gain, diode, inharmonicity, LPG level, bass loss, chip drive and feedback clip. Retain full tooltip names, natural 10.5 px bold headings, geometry, readouts and DSP.

## 1.33.2 — Designer Readouts and Headings — 12 December 2026

- Display actual DSP-derived units for nine Designer parameter types on both filters: Formant Spread, Phaser Spread/Stereo, Vactrol Rise/Fall, Korg-35 Feedback Tone and Spectral Bank Width/Pattern/Shift. Fall displays the base time constant before signal-dependent Memory. Raw ranges, defaults, automation and DSP remain unchanged.
- Increase all Designer captions to 10.5 px bold, abbreviate long captions and draw without horizontal fitting. Keep full parameter names in label/knob help and preserve the drag markers, cell geometry and knob sizes.

## 1.33.1 — Preset Browser Alignment — 12 December 2026

- Matched Template v0.1.52 preset-list and heading widths, narrowing both by 16 px to leave an 11 px gap before the widened SEQ button. No other controls or DSP changed.

## 1.33.0 — Template v0.1.52 Sequencer and MIDI Learn — 12 December 2026

- Port Template step scrolling, original help plus live step values, arrow cursor, shared Shift precision for rotaries, steps and target depths, and smaller bipolar DEPTH/OFFSET rotaries with 0% centre readout.
- Match the signed MIX display, top-bar geometry, independent 8 px green SEQ LED in the 46 px button, green panel ON and orange HOST SYNC. Preserve existing parameter values and Dusk-specific layout.
- Add note-triggered ONCE and alphabetically sorted direction menu; retain original raw choice IDs. The extra choice changes the normalised direction range. Preserve the other direction algorithms and Dusk-specific target handling.
- Use Template per-instance DAW MIDI mapping persistence and geometric hover hit testing. Ignore the old global file; keep presets separate, old action IDs, lock-free capture and editor-closed use.
- Use shared CMake 4.5.1. Filter model source, identities, Resources and the ordinary sound parameter ranges remain unchanged. Windows compilation and in-host interaction still require verification.

## 1.32.2 — Gate Mode Alignment — 8 December 2026

- Moved the four Gate Mode radio rows down by four pixels to match Template's 12-pixel first-row position while retaining Dusk's horizontal placement.

## 1.32.1 — MIDI Learn Icon Colour — 8 December 2026

- Passed the shared theme-aware active icon colour into the MIDI glyph renderer, matching Template's selected icon styling. The inactive glyph and button behaviour are unchanged.

## 1.32.0 — Theme and Sequencer UI Consistency — 8 December 2026

- Matched Template v0.1.41's XML theme files, recursive Load menu, Save confirmation, zoom-scaled Theme Editor, and editable RGB hex preview with paste support.
- Matched the Template zoom menu sizing and showed the actual zoom percentage in its heading, including sizes set using the resize handle.
- Matched the selected MIDI Learn icon to the other theme-coloured header buttons.
- Reduced HOST SYNC, ANIMATE and polarity LED diameters and their clickable areas to the Template's smaller sequencer LED size; kept ON larger.
- Replaced the cycling Gate Mode control with four directly selectable amber radio LEDs for INPUT, EFFECT, OUTPUT and OFF, retaining parameter automation and MIDI Learn.

## 1.31.1 — Theme Editor Readability — 3 December 2026

- Matched Template v0.1.34's larger, bold component names, taller list rows, and centrally aligned swatches.
- Enlarged the colour selector's painted captions while retaining its native colour controls and editing behaviour.
- Updated the Theme window's popup font to the Template default and advanced the plugin version to 1.31.1.

## 1.31.0 — Component Theme Editor — 3 December 2026

- Added Template v0.1.32's exact 26-pixel vector Theme gear button and 590 x 420 floating component-colour editor, adapted to Dusk's header and component set.
- Added live editable roles for Dusk's window, panels, menus, controls, sequencer, MIDI Learn display and all six sunset-gradient colours. The upper colour bar and Sequencer Target Depth controls use the same editable sunset-top colour.
- Added per-colour reset, Reset All, colour Copy/Paste, Load, Save, Save As, overwrite confirmation and Set as Default. Defaults use `Dusk_Data/Settings/Theme.xml`; shareable `.theme` files use `Dusk_Data/Themes`.
- Kept component themes independent from effect presets and DAW instance state, and retained Dusk's existing THEME knob, fully opaque colour bar, sequencer HSL colour and Colour Lock behaviour.
- Removed HUE, SAT and LUM from MIDI Learn registration, overlays and restored CC assignments while preserving their automation, reset gestures and Colour Lock functions.
- Updated all version metadata to 1.31.0. Filter DSP, parameters, Models, preset schema, sequencer audio and Resources remain unchanged.

## 1.30.0 — Template Consistency and Preset Safety — 2 December 2026

- Matched Template v0.1.28's absolute MIDI Learn actions for the shared STEPS and GATE nudge arrow pairs. One signed CC position change now equals one circular sequencer-cell move, including exact larger changes, persistence and editor-closed operation; learning establishes the baseline without rotating the pattern.
- Changed Sequencer Target Depth rings and amount arcs to the same underlying indigo accent used by Dusk's Theme colour bar, independently of the sequencer HUE, SAT and LUM colour.
- Applied the shared restricted LED-and-label hit testing to Comb Mode, Placement, HOST SYNC, ON, polarity, ANIMATE and Gate Mode controls. Only the painted LED-to-label span is interactive while the existing layout bounds remain unchanged.
- Added the shared asynchronous Overwrite/Cancel warning before Save or Save As replaces an existing preset. Cancel, Escape and dialog dismissal leave the file, current selection and saved reset baseline unchanged.
- Changed the preset-list context menu to exactly Copy, Paste, separator and Delete. Delete uses its own confirmation and moves the selected preset to the system Recycle Bin or Trash, including correct Favourites and current-preset cleanup.
- Updated all version metadata to 1.30.0. Filter DSP, parameters, Models, sequencer playback, layouts and Resources remain unchanged.

## 1.29.1 — Transform-Style Radio Selectors — 28 November 2026

- Changed the Comb Mode and distortion Placement radio selectors to Transform's compact ring-and-dot design.
- Selected items now use a dark centre, amber outline, subtle amber glow and small amber centre dot; unselected items retain the matching grey ring.
- Matched Transform's 10-pixel radio diameter, LED column and compact bold label treatment while keeping Dusk's existing panel positions and spacing.
- Parameters, automation, MIDI Learn, presets, filter DSP, sequencer behavior and Resources remain unchanged.

## 1.29.0 — Instance Zoom, Colour Lock and Waveform MIDI Learn — 28 November 2026

- Matched Transform v1.43.25's instance-scoped GUI Zoom behavior: the current 75–300% zoom is saved in DAW state, while only the explicit `Set as Default` menu command changes the global default.
- Retained Dusk's compact `GUI Zoom` popup, 75-pixel minimum width, 19-pixel rows, Theme-coloured border, exact logo-width target, hand cursor, click-to-toggle behavior and focus-loss dismissal.
- Added one yellow/grey sequencer colour padlock beside LUM. Locking saves the current HUE, SAT and LUM as the global default and protects it from effect presets; moving away unlocks it and returning to the saved values relights it.
- Kept the saved colour outside presets while preserving each DAW instance's actual HSL values and explicit unlocked-at-default state.
- Extended MIDI Learn to the WAVEFORM and USER dropdowns with their existing rectangular outlines and bottom-centred CC badges.
- Mapped the full CC range across each selector, safely handled an empty or changing USER list, avoided duplicate loads and synchronized both dropdown text and the sequencer graph.
- Moved WAVEFORM generation, USER sequence loading and their host parameter notifications into the processor's message-thread MIDI drain so assignments work with the editor closed and no file or notification work occurs on the audio thread.
- Retained the shared one-item stepped mouse-wheel behavior and left filter DSP, parameter IDs, preset schema, Resources and unrelated GUI behavior unchanged.

## 1.28.31 — Sequencer Scrolling Build Fix — 28 November 2026

- Fixed the MSVC C3535/C2440 compilation failure caused by mixing stepped and standard ComboBox pointers in an implicitly typed initializer list.
- Used an explicitly typed ComboBox pointer array while retaining the v1.28.30 one-item WAVEFORM and USER scrolling behavior unchanged.
- DSP, parameters, presets and Resources remain unchanged.

## 1.28.30 — Sequencer Menu Scrolling — 28 November 2026

- Changed both WAVEFORM and USER to Dusk's existing one-step dropdown implementation so each accepted mouse-wheel movement advances exactly one item instead of skipping entries.
- Made the first downward wheel movement start at the first entry when either selector is still showing its placeholder; upward movement starts at the final entry.
- Retained the current selection between wheel movements and kept waveform generation, saved sequences, parameters, presets and DSP unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.29 — Comb Mode Radios and Sequencer Waveforms — 28 November 2026

- Replaced each Comb architecture's Comb Mode dropdown with three amber radio LEDs for Feedback, Feedforward and All-pass.
- Positioned the Comb Mode radio group immediately left of Placement with matching label, LED, row spacing and alignment.
- Normalised generated sequencer waveforms across their sampled range so their highest steps reach the full top value.
- Kept the selected waveform visible after application so mouse-wheel navigation continues from the current waveform instead of restarting at the first item.
- Kept the existing Comb Mode parameter IDs, values, automation, MIDI Learn, presets, state recall and DSP unchanged. Update archives continue to exclude Resources.

## 1.28.28 — Logo-Only GUI Zoom Click Area — 27 November 2026

- Restricted the GUI Zoom click target to the actual proportionally rendered Dusk logo instead of the full 280-pixel header area.
- The popup remains anchored to the logo and follows it correctly at every supported zoom setting.
- GUI-only change; DSP, parameters, presets, MIDI assignments and Resources are unchanged.

## 1.28.27 — 75% GUI Zoom Resize Fix — 27 November 2026

- Fixed the GUI being cut off at 75% by deriving the resize limits from Dusk's current collapsed or expanded design height instead of using stale hard-coded dimensions.
- Allowed correct integer-pixel rounding at the 75% minimum while retaining Dusk's fixed aspect ratio and 75–300% zoom range.
- Applied the same resize limits when the editor opens and whenever the sequencer is shown or hidden. DSP, controls, presets, MIDI assignments and Resources are unchanged.

## 1.28.26 — Final Filter Type Grid Alignment — 27 November 2026

- Moved both Filter Type grids another 3 pixels left while leaving the Placement radio controls unchanged.
- Kept the v1.28.25 icon order, parameter mapping, automation, MIDI assignments, presets and DSP unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.25 — Filter Type Grid Spacing and Order — 27 November 2026

- Moved both 3×3 Filter Type grids 7 pixels left while leaving the Placement radio buttons unchanged.
- Reordered the visible grid to LPF/BPF/HPF, Notch/Peak/Bell and LO SHELF/Tilt/HI SHELF.
- Kept every Type's original parameter value, icon, tooltip, automation, MIDI assignment, preset compatibility and DSP behaviour unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.24 — Direct Type and Placement Selectors — 27 November 2026

- Replaced each standard Filter Type dropdown with a direct 3×3 grid of nine vector response-curve buttons.
- Added distinct LPF, BPF, HPF, Notch, Peak, LO SHELF, HI SHELF, Bell and Tilt icons that remain sharp at every GUI zoom setting.
- Replaced each distortion Placement dropdown with amber PRE, INTERNAL and POST radio LEDs.
- Moved the remaining Architecture and Dist Type dropdowns upward while retaining Comb Mode where its architecture requires it.
- Kept the existing Type and Placement parameter IDs, values, automation, MIDI learn, presets, Models, state schema and DSP unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.23 — Fully Opaque Theme Bar — 27 November 2026

- Kept the upper indigo Theme bar fully opaque throughout the complete Theme range.
- Left the existing Filter and Sequencer panel-gradient colouring unchanged.
- Retained all v1.28.22 MIDI learn, reset gestures, popup styling and yellow active-button changes.
- Kept the filter DSP, CPU optimisations, parameters, Models, presets, sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.22 — Shared MIDI Learn and Interface Consistency — 27 November 2026

- Added the same MIDI-learn workflow used by Transform, Crusher and Afterglow, with a vector MIDI socket button immediately left of Random.
- MIDI Learn outlines every available parameter control, displays assigned CC numbers at the bottom-centre of each control and clears an assignment by right-clicking it.
- Saved MIDI mappings globally in `Dusk_Data/Settings/MidiLearn.ini`, independently of presets.
- Middle-click now restores an individual knob to its factory Init value. Left-button double-click restores the current preset's saved value; other mouse buttons cannot trigger the double-click reset.
- Matched the popup and GUI Zoom menus to Dusk's dropdown styling, added the `GUI Zoom` heading and used the Theme accent for every popup border.
- Changed the Theme strip so its opacity rises to full at 50% and fades away toward either end of the Theme range.
- Matched the active Preset Browser, Sequencer and linked Start/End buttons to the shared yellow button style while preserving their existing off state.
- Kept the filter DSP, CPU optimisations, parameter IDs, ranges, defaults, Models, preset format and sequencer audio behaviour unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.21 — Visually Centred Filter Dropdowns — 19 November 2026

- Moved every Filter-tab dropdown and its label 6 pixels right in both panels.
- Centred the dropdowns against the visible left edge of the Cutoff rotary ring rather than the rotary component's larger invisible bounds.
- Kept all dropdown heights and vertical positions established in v1.28.20.
- Kept the filter DSP, CPU optimisations, parameters, Models, presets, Sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.20 — Centred Filter Dropdowns — 19 November 2026

- Centred each Filter-tab dropdown inside the empty gap between its panel's left edge and the Cutoff knob's left edge.
- Kept both Architecture rows at their existing vertical position.
- Moved Type, Dist Type and Placement up 3 pixels in both filter panels.
- Aligned the bottom edge of each Placement dropdown with the bottom edge of the lower knob value area at y224.
- Kept the filter DSP, CPU optimisations, parameters, Models, presets, Sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.19 — Matched Panel-edge Spacing — 19 November 2026

- Matched each Resonance knob's right-edge gap to the Mix knob's 3-pixel right-edge gap.
- Rebalanced Cutoff, Resonance and Mix to matching 70-pixel column intervals.
- Mirrored the revised columns across Filter 1 and Filter 2, including every architecture-specific Filter-tab control.
- Kept the Filter-tab dropdown positions established in v1.28.18.
- Kept the filter DSP, CPU optimisations, parameters, Models, presets, Sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.18 — Balanced Filter-tab Columns — 19 November 2026

- Spaced Filter 2 Cutoff, Resonance and Mix at matching 74-pixel intervals.
- Mirrored those control-column positions in Filter 1.
- Positioned both Resonance columns with the same 7-pixel gap from the right edge of their filter panels.
- Moved every Filter-tab dropdown and its label 10 pixels right in both panels.
- Kept the filter DSP, CPU optimisations, parameters, Models, presets, Sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.17 — Filter-tab Control Spacing — 19 November 2026

- Moved both Filter-tab knob columns slightly right and increased their horizontal separation from 65 to 70 pixels.
- Aligned each Architecture label vertically with its Cutoff label.
- Evenly redistributed the Architecture, Type and Dist Type rows above the unchanged Placement row.
- Applied the same geometry to Filter 1 and Filter 2, including every architecture-specific Filter-tab control.
- Kept the filter DSP, CPU optimisations, parameters, Models, presets, Sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.16 — Korg-35, Diode Ladder and audio-thread CPU — 19 November 2026

- Korg-35 evaluates its drive curve once per cell at zero resonance. At higher resonance it keeps all four feedback evaluations.
- Diode Ladder stops iterating when the next solver step produces the exact same value. Both filters take their low-pass output directly from the existing stages when LPF is selected.
- Both stereo channels share one set of coefficients per filter. Steady controls are checked once per block. Moving controls still update at sample rate.
- All architectures now read just their own controls. The sequencer resolves target assignments once per block and skips per-sample gate position calculations for a run of identical Off or Rest steps spanning the selected range.

## 1.28.15 — Lossless Diode Ladder and Korg-35 CPU Caching — 19 November 2026

- Reduced Diode Ladder and Korg-35 audio-thread work by caching parameter-derived coefficients per filter engine and reusing identical results across the left and right channels.
- Split each cache by dependency so Cutoff, Resonance and Designer modulation recalculate only the maths affected by that changing control.
- Cached Diode Ladder stage coefficients, feedback/feedthrough terms, saturation thresholds, response band scaling and fixed binomial coefficients.
- Cached Korg-35 cutoff, feedback-tone, bass and DC coefficients together with its drive, feedback, Type and Slope calculations.
- Preserved every nonlinear curve, four-iteration solver, filter state update, active stage, internal distortion path and parameter smoothing operation; this is an efficiency change rather than an Eco-quality mode.
- Kept all parameter IDs, ranges, defaults, Models, presets and the state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.14 — Dusk_Data Folder Migration — 18 November 2026

- Renamed Dusk's portable data folder from `Dusk` to `Dusk_Data`.
- Existing `Dusk` folders beside the plugin are automatically renamed to `Dusk_Data` on startup, preserving Settings, Presets, Sequences and Models.
- All subsequent portable data access uses `Dusk_Data`.
- Kept the DSP, parameters, presets, Models, Sequencer behaviour and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.13 — Distinct Sequencer Gate Paths — 18 November 2026

- Fixed the Sequencer Gate mode routing so the four choices no longer collapse into similar full-signal gating behaviour.
- INPUT now gates only the dry input contribution while leaving the processed filter signal audible.
- EFFECT gates only the processed filter signal while leaving the dry input audible.
- OUTPUT gates the complete dry/wet result, while OFF applies no gate gain to either path.
- Updated the Gate Mode contextual help to describe the corrected INPUT behaviour.
- Updated the README header to use the current orange Release badge, dual creative-filter description and separate `Resources/Dusk1.jpg` and `Resources/Dusk2.jpg` screenshots.
- Kept the filter DSP, Sequencer parameter modulation, gate-step timing, smoothing, parameter IDs, ranges, defaults and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.12 — Editable Inactive Filters and Response Preview — 17 November 2026

- Revised the inactive-filter presentation so Filter and Designer controls are visually greyed but remain fully interactive, adjustable, automatable and available for live-performance preparation.
- Kept Sequencer animation visible on inactive filter targets so their modulation can be prepared before bringing the filter into the audio path.
- Kept each inactive filter's individual response curve visible at reduced intensity while the white OUT curve continues to represent the filters that are actually active in the selected Routing.
- Kept the numbered power LEDs, audio bypass behaviour, DSP, position-based targets, dynamic target names, parameter IDs, ranges, defaults, Models and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.11 — Disabled Filter Control Visuals — 17 November 2026

- Disabled and greyed out every Filter-tab and Designer-tab control belonging to Filter 1 or Filter 2 when that filter's numbered amber power LED is off.
- Kept each numbered power LED active so its filter can always be switched back on, without affecting the other filter or shared Mix, Output, Routing and Sequencer controls.
- Cleared the Sequencer animation overlay from disabled filter knobs so greyed controls remain visually still and display their underlying saved values.
- Kept the filter DSP, position-based targets, dynamic target names, parameter IDs, ranges, defaults, Models and state schema unchanged.
- Update archives continue to exclude the Resources folder.

## 1.28.10 — Bypassed Target Knob Display Fix — 17 November 2026

- Fixed assigned target knobs retaining the Sequencer's animated graphic position while global Dusk processing was switched off, even though their editable value had changed.
- The animation overlay now disengages while Dusk is bypassed, allowing each knob graphic and value readout to follow manual adjustments together; normal target animation resumes when processing is switched back on.
- Kept the position-based routing, dynamic target names, DSP, parameter IDs, ranges, defaults, Models and state schema unchanged.
- Distribution note: update archives no longer include the Resources folder, preventing existing screenshots and artwork from being overwritten during extraction.

## 1.28.9 — Dynamic Sequencer Target Names — 17 November 2026

- Kept the position-based Sequencer routing from 1.28.8 while changing each target row to show the name of the control currently occupying that numbered position.
- Target names now update automatically when either filter's Architecture or standard filter Type changes, including Cutoff, Comb Frequency, Phaser Frequency, Slope and Filter Gain transitions.
- Designer targets likewise follow the currently visible architecture-specific control names; positions unavailable in a smaller Designer display their numbered position with N/A instead of implying that an old parameter is still active.
- Kept the active-stage CPU optimisation, parameter IDs, target assignments, Depth values, Models and state schema unchanged.

## 1.28.8 — Position-Based Sequencer Targets — 17 November 2026

- Changed filter and Designer Sequencer assignments from architecture-specific parameter targets to stable numbered knob positions for each filter panel.
- Filter Knobs 1–4 now remain modulated when an Architecture change places a different parameter in the same Filter-tab position.
- Designer Knobs 1–8 now follow their reading-order positions across Architectures. A position remains temporarily inactive only when the selected Architecture has fewer Designer knobs than that number.
- Updated target names, duplicate-assignment checks, animated knob highlighting and per-target Depth lookup to use the same position-based identity.
- Moved both numbered amber filter power LEDs four pixels left so their glow has equal clearance from the panel's top and left edges.
- Kept the 1.28.6 active-stage CPU optimisation, parameter ranges, defaults, Models and state schema unchanged.

## 1.28.7 — Numbered Filter Power LEDs and Target Drag Fix — 17 November 2026

- Fixed the top-left control in each filter panel being unable to start a Sequencer target drag because the former wide FILTER 1/2 title labels intercepted that area.
- Removed the FILTER 1/2 text labels, moved the amber filter power LEDs to the left edge of their panels, enlarged them and placed 1 or 2 inside each LED.
- Kept both numbered power LEDs available on the Filter and Designer tabs so either filter can be switched on or off from either view.
- Kept the 1.28.6 active-stage CPU optimisation, DSP behaviour, parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged.

## 1.28.6 — Active-Stage CPU Trial — 17 November 2026

- Changed Clean SVF, Ladder, OTA, Diode Ladder, Sallen-Key, Steiner-Parker, Vactrol/LPG and Korg-35/MS-20 to process only the stages or cells required by the current Slope, plus one inaudible look-ahead stage that remains warm for smooth upward movement.
- Changed Phaser to process the selected all-pass tap plus one complete look-ahead pair instead of always running all twelve stages. Maximum Stages still runs the complete twelve-stage cascade.
- Changed Modal Resonator to process the audible resonators plus one inaudible look-ahead mode instead of always running all eight modes. Maximum Modes still runs all eight resonators.
- Changed Comb to run only its selected Mode in steady state and both the previous and current Modes during the existing crossfade, instead of permanently processing all three structures.
- Left Spectral Bank's existing zero-weight band skips and eight-sample coefficient cache unchanged.
- Kept the steady-state equations, parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged. This build is intentionally isolated as a reversible CPU trial so transition behaviour can be compared directly with 1.28.5.

## 1.28.5 — Whole-Plugin CPU Optimisation — 17 November 2026

- Stopped advancing every inactive Architecture's Designer smoothing ramps on every audio sample. Inactive controls now advance once per block while the selected Architecture, and the outgoing Architecture during its short crossfade, retain their existing sample-by-sample smoothing.
- Applied the same dormant-work skip to filter engines excluded by the current Routing and to engines that are fully switched off, without changing their values when they are next activated.
- Cached the expensive Formant, Phaser and Modal Resonator coefficient calculations. Stable controls now reuse their exact coefficients instead of repeating trigonometric, exponential and power calculations for every sample; changing or automated controls still refresh the coefficients whenever their smoothed values change.
- Calculated the standard filter/EQ output gains once per processing call instead of once per internal stage or cell, with a zero-gain fast path that avoids three power functions at the default setting.
- Kept the active DSP equations, nonlinear behaviour, parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged.

## 1.28.4 — Sequencer LED and Gate Mode Help — 16 November 2026

- Added drawing margin around the Sequencer ON LED so its existing 10-pixel amber core and full-strength glow render as a complete circle without changing its text position or function.
- Made the Sequencer Gate Mode tooltip follow its selected Input, Effect, Output or Off state, with a direct description of where gating is applied; clicking while hovered also refreshes the fixed contextual-help area immediately.
- Kept all parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged.

## 1.28.3 — 300% Zoom, Filter Spacing and LED Glow — 16 November 2026

- Increased the maximum GUI zoom from 200% to 300% for both free resizing and the logo menu. Added fixed 225%, 250%, 275% and 300% menu choices while retaining every existing option, with each menu entry showing only its percentage.
- Extended portable `ScalePercent` loading and saving, sequencer-open size preservation and editor resize constraints to the complete 75–300% range.
- Left both Architecture labels and dropdowns unchanged, moved Type and Comb Mode upward by one pixel, Dist Type upward by two pixels and Placement upward by three pixels in both filter sections.
- Created an additional three pixels of clearance beneath each Placement dropdown without changing any control size, horizontal alignment or DSP behaviour.
- Added drawing margin around the FILTER/DESIGNER and per-filter Power LEDs so their existing 10-pixel cores and full-strength glows render as complete circles instead of being clipped at their component edges.
- Corrected the build script's prerequisite check to validate the current `dusk_logo.png` resource instead of the retired SVG filename.
- Kept all parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged.

## 1.28.2 — Release GUI Alignment and Logo Zoom Menu — 16 November 2026

- Added the release major version while retaining the established development numbering, producing version 1.28.2, and centred its visible label directly above the global power/bypass button.
- Moved the combined FILTER/DESIGNER selector down by two pixels to centre it vertically within the top section.
- Centred ROUTING horizontally between the view selector and preset display, leaving matching visual gaps on both sides.
- Moved the top two FILTER-view knobs for every Architecture upward to align with the MIX knob, while leaving the lower control row unchanged for evaluation.
- Made the Dusk logo a full-area GUI Zoom control. Its conventional popup menu offers 75% minimum, 100%, 125%, 150%, 175% and 200% maximum, marks the current fixed choice and saves the selected size in portable `Settings.ini`.
- Kept all DSP, parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged.

## 0.28.1 — View Selector and Designer Layout Correction — 16 November 2026

- Combined the existing FILTER and DESIGNER LED rows into one outlined selector. The two LEDs still show the active view, while clicking anywhere inside the complete outlined area now swaps views.
- Removed the redundant `stages` and `modes` suffixes from Designer value readouts. STAGES, MODES and BANDS remain identified by their knob labels, while their numeric values now fit without truncation or wider controls.
- Lowered both Model selectors and their `...` buttons by three pixels so their top edges no longer overlap the Designer panel border.
- Kept all DSP, parameter IDs, ranges, defaults, Models, sequencer target numbers and state schema unchanged.

## 0.28.0 — Spectral Bank Architecture — 16 November 2026

- Added Spectral Bank as a thirteenth genuine per-filter DSP Architecture: eight parallel topology-preserving band-pass analysis filters with no FFT, transform blocks or added latency.
- Added Frequency, Span and Depth controls to FILTER. Spectral Bank hides the unrelated standard Type, Cutoff, Resonance and Slope/Gain controls while retaining Drive and distortion controls.
- Added six context-sensitive Designer controls per filter: continuously faded Bands, Width, Pattern, bipolar Shift, Contrast and bipolar Tilt.
- Added the exact linear Spectral Bank response to the permanent display using the same band activation, frequencies, damping, weights, normalisation and Depth blend as the audio path.
- Added Flat Bank, Spectral Peaks, Odd-Even Bank, Shifted Glass and Dark Bank Factory Models plus Spectral Bank User Model save/load whitelisting.
- Added an isolated Spectral Bank Internal distortion state bank and appended 18 F1/F2 sequencer targets for all three FILTER controls and six Designer controls after every existing target number.
- Cached band coefficients and weights for both channels and refreshes them at an eight-sample control rate under the existing 50 ms smoothing, substantially reducing trigonometric work while retaining smooth movement and preserving the recent audio-thread CPU improvement.
- Added 50 ms smoothing, bounded randomisation and matching double-click defaults for all nine new controls. Advanced the pre-release state schema to version 27 without changing any existing parameter ID or target number.

## 0.27.0 — Korg-35/MS-20 Architecture — 16 November 2026

- Added Korg-35/MS-20 as a twelfth genuine per-filter DSP Architecture, using cascaded topology-preserving one-pole pairs inside an iterated nonlinear resonance solve rather than reusing the existing SVF, Ladder or Sallen-Key engines.
- Kept Type, Cutoff, Resonance, continuous 6–48 dB/octave Slope or EQ Gain and Drive on FILTER. A true one-pole path supplies the 6 dB endpoint; one to four continuously blended two-pole cells provide 12–48 dB/octave operation.
- Added six context-sensitive Designer controls per filter: Chip Drive, Feedback Clip, bipolar Bias, Feedback Tone, Bass Loss and Resonance Compensation.
- Implemented independent nonlinear cell drive and feedback clipping, an asymmetric bias path with 5 Hz DC protection, feedback high-pass colouring, resonance-linked bass loss and independent output compensation.
- Added the matching small-signal response to the permanent graph, including Feedback Tone, Bass Loss and Resonance Compensation. Nonlinear Chip Drive, Feedback Clip, Bias and selectable distortion remain outside the fixed level-independent curve.
- Added Clean K35, Classic MS-20, Acid K35, Dirty K35 and Dark MS-20 Factory Models plus Korg-35/MS-20 User Model save/load whitelisting.
- Added an isolated Korg-35/MS-20 Internal distortion state bank and appended 12 F1/F2 Designer sequencer targets after every existing target number.
- Added 50 ms smoothing, bounded randomisation and matching double-click defaults for all six new controls. Advanced the pre-release state schema to version 26 without changing any existing parameter ID or target number.

## 0.26.0 — Vactrol/LPG Architecture — 15 November 2026

- Added Vactrol/LPG as an eleventh genuine per-filter DSP Architecture with four continuously running two-pole cells, a true one-pole 6 dB endpoint and continuous 6–48 dB/octave operation.
- Added six context-sensitive Designer controls per filter: Rise, Fall, signal-dependent Memory, LPG Level coupling, Warmth and closed-gate Bleed.
- Implemented independent log-frequency vactrol state for both filters and channels. Rise maps from approximately 0.5–80 ms; Fall maps from approximately 5–1500 ms and Memory extends closure according to recent signal energy.
- Added low-pass-gate amplitude coupling derived from the effective dynamic Cutoff. Setting LPG Level to 0% leaves only the dynamic filter response; Bleed determines the residual level at low Cutoff when coupling is active.
- Added Clean Vactrol, Classic LPG, Plucky LPG, Slow Bloom and Warm Vactrol Factory Models plus Vactrol/LPG User Model save/load whitelisting.
- Added Vactrol/LPG to the permanent response display. The graph includes the static filter response and LPG Level/Bleed attenuation; time-dependent Rise/Fall/Memory and nonlinear Warmth remain outside the static curve.
- Added an isolated Vactrol/LPG Internal distortion state bank and appended 12 F1/F2 Designer sequencer targets after every existing target number.
- Renamed the visible Type entries `LOW SHELF` and `HIGH SHELF` to `LO SHELF` and `HI SHELF`. Their parameter indices, DSP, automation and preset compatibility are unchanged.
- Added 50 ms smoothing, bounded randomisation and matching double-click defaults for all six new controls. Advanced the pre-release state schema to version 25 without changing any existing parameter ID or target number.

## 0.25.0 — Steiner-Parker, EQ Types and Audio-Thread Optimisation — 15 November 2026

- Fixed the principal audio-thread CPU fault: each sample previously ran Clean SVF, Ladder, OTA and Comb even when another Architecture was selected, while a previous Architecture could remain active after its transition. Steady-state processing now runs only the selected Architecture; two engines run only during the 50 ms Architecture crossfade.
- Added immediate DSP skips for fully disabled filter engines and a steady-state early return when Dusk's main Power is bypassed. Existing smooth power transitions remain intact.
- Added Steiner-Parker as a tenth genuine per-filter DSP Architecture: a nonlinear diode multimode state-variable core with continuously blended 6–48 dB/octave operation and independent state for both filters/channels.
- Added six context-sensitive Steiner-Parker Designer controls per filter: Diode Drive, Feedback Clip, bipolar Bias, bipolar Pole Spread, bipolar Resonance Curve and Resonance Compensation.
- Added Clean Steiner, Classic Steiner, Acid Multimode, Wide Steiner and Hot Steiner Factory Models plus Steiner-Parker User Model save/load whitelisting.
- Added four standard Types to Clean SVF, Ladder, Diode Ladder, Steiner-Parker, OTA and Sallen-Key: Low Shelf, High Shelf, a true gain-controlled Bell and Tilt.
- Added a -18 to +18 dB Gain control per filter. For the four EQ Types it occupies the FILTER view's Slope position; the five existing Types continue to show the unchanged continuous 6–48 dB/octave Slope control.
- Fixed EQ Types to each Architecture's 12 dB/two-pole core so a hidden Slope value cannot silently alter their response. Gain, Resonance and all applicable Architecture character controls remain editable and visible in the permanent response display.
- Added an isolated Steiner-Parker Internal distortion state bank, 14 F1/F2 Gain/Designer sequencer targets after every existing target number, 50 ms parameter smoothing, bounded randomisation and matching double-click defaults.
- Advanced the pre-release state schema to version 24 for the 14 new automatable parameters. Existing parameter IDs and sequencer target numbers remain unchanged; new entries are appended.

## 0.24.0 — Diode Ladder Architecture — 15 November 2026

- Added Diode Ladder as a ninth genuine per-filter DSP Architecture, separate from the existing Ladder rather than presented as another Model.
- Kept Type, Cutoff, Resonance, continuous 6–48 dB/octave Slope and Drive on FILTER. The eight continuously running ladder stages use a direct Architecture crossfade without clearing their state.
- Added six context-sensitive Designer controls per filter: Diode Saturation, Feedback Clip, bipolar Bias, bipolar Stage Tilt, Resonance Loss and Resonance Compensation.
- Implemented asymmetric diode thresholds with unity small-signal slope, a bounded four-iteration delay-free feedback solve, resonance-dependent feedback loss and a gentle 5 Hz DC blocker.
- Added Diode Ladder's small-signal response to the permanent graph, including Stage Tilt, Resonance Loss, Resonance Compensation and DC protection. Nonlinear Diode Saturation, Feedback Clip, Bias and selectable distortion remain outside the level-independent curve.
- Added Clean Diode, Classic Diode, Acid Diode, Dark Diode and Hot Diode Factory Models plus Diode Ladder User Model save/load whitelisting.
- Added an isolated Diode Ladder Internal distortion state bank and appended 12 F1/F2 Designer sequencer targets after every existing target number.
- Added 50 ms smoothing for all six new controls, bounded randomisation and matching double-click defaults without changing any existing parameter ID or target number.
- Advanced the pre-release state schema to version 23 for the 12 new automatable parameters.

## 0.23.1 — Top Bar Sunset Integration — 15 November 2026

- Changed the fixed top colour bar from a Filter 1-to-Filter 2 gradient to one solid indigo sampled from the upper edge of the supplied sunset reference.
- Kept the bar fully opaque and completely independent of the Theme control.
- Extended the sunset background's upper indigo stop beneath the bar. At maximum Theme both colours are identical, so the bar blends naturally into the panel without transparency, fading or any change to the bar itself.
- Kept the Sallen-Key DSP, parameter IDs, defaults, Factory Models, sequencer target numbers and state schema unchanged.

## 0.23.0 — Sallen-Key Architecture and Dusk Sunset Theme — 15 November 2026

- Added Sallen-Key as an eighth genuine per-filter DSP Architecture, using four continuously running active two-pole cells plus a true one-pole 6 dB endpoint.
- Kept Type, Cutoff, Resonance, Slope and Drive on FILTER and added six context-sensitive Designer controls per filter: Q Curve, Cell Gain, Stage Coupling, bipolar Component Variation, Op-Amp Saturation and HF Damping.
- Added a continuous 6–48 dB/octave Sallen-Key path: one pole at 6 dB, one active cell at 12 dB and smoothly blended cell counts through 24, 36 and 48 dB.
- Added Sallen-Key's exact small-signal response to the permanent graph using the same cell Q, coupling, component spread, damping and slope interpolation as the audio path. Nonlinear Op Sat and selectable distortion remain outside the level-independent graph.
- Added Clean Sallen-Key, Butterworth, Resonant Key, Vintage Key and Hot Sallen-Key Factory Models plus Sallen-Key User Model save/load whitelisting.
- Added 12 F1/F2 Sallen-Key Designer sequencer targets, appended after all existing target numbers so every previous assignment retains its number.
- Added 50 ms smoothing for every Sallen-Key coefficient-driving control and isolated its Internal distortion state from every other Architecture and the external Pre/Post path.
- Forced the Model selector into two columns so the growing Factory and User Model library remains on-screen. Section headings retain the same font size, row height and spacing as ordinary entries.
- Replaced the single-colour outer surrounds with one continuous six-stop Dusk sunset palette sampled from the supplied reference: indigo and violet above, mauve and pink through the middle, then orange below. FILTER and Sequencer remain separate rounded panels and the Theme knob still fades the complete palette to charcoal.
- Fixed MSVC C4244 warnings in the Ladder feedback feedthrough calculation with explicit double-to-float conversion after `std::pow`.
- Fixed MSVC C4458 warnings by renaming the `processFilterArchitecture` Comb mode arguments so they no longer hide the processor's mode-state members.
- Kept all existing parameter IDs, ranges, defaults, Models and sequencer target numbers unchanged; new parameters and targets are appended. Advanced the pre-release state schema to version 22.

## 0.22.0 — Modal Resonator Architecture and New Logo — 15 November 2026

- Added Modal Resonator as a seventh genuine per-filter DSP Architecture, built from eight independently stateful two-pole resonators with bounded energy-compensated excitation and smooth high-level output protection.
- Added Frequency, Decay and Body controls on FILTER. Modal Resonator hides the unrelated standard Type, Cutoff, Resonance and Slope controls while retaining Drive and distortion controls.
- Added six context-sensitive Modal Designer controls per filter: continuously faded Modes, harmonic-to-metallic Ratio, bipolar Inharmonicity, bipolar Decay Tilt, high-mode Damping and bipolar Excitation balance.
- Added the exact linear Modal response to the permanent display using the same mode frequencies, pole radii, weights, normalisation and Body blend as the audio path.
- Inserted Internal distortion into every resonant mode with eight separate distortion-state banks, isolated from other Architectures and the external Pre/Post path.
- Added Bell, Plate, Tube, String and Wooden Body Factory Models plus Modal User Model save/load whitelisting.
- Added 18 F1/F2 Modal sequencer targets for all three FILTER controls and all six Designer controls, appended after every existing target number.
- Added 50 ms smoothing for all Modal coefficient-driving controls and multiplicative smoothing for Frequency. Fractional Modes fade the next resonator continuously.
- Reported a ten-second processing tail to the host so long Modal decays and serial resonator combinations are not treated as tail-less effects during rendering.
- Replaced the embedded header SVG with the supplied transparent 700×115 `Resources/dusk_logo.png`, retaining the existing logo bounds and safe gap before the FILTER/DESIGNER selectors.
- Kept the accepted 0.21.5 Phaser DSP unchanged.
- Advanced the pre-release state schema to version 21 for the 18 new automatable Modal parameters; all existing parameter IDs and sequencer target numbers remain unchanged and the new entries are appended.

## 0.21.5 — Phaser Feedback Squeal Correction — 14 November 2026

- Identified the sustained squeal as a feedback-loop fault rather than excessive Stage Sat output. The restored per-stage saturation makeup could multiply the small-signal loop gain above unity as Stages increased.
- Kept the strong 0.21.4 Stage Sat curve and direct Phaser output unchanged.
- Added a smooth loop-gain guard that begins only when the calculated cumulative stage gain would push the feedback return beyond the stable margin. It leaves values below the knee unchanged and asymptotically limits the effective loop gain to 0.90.
- Retained the existing final soft limiter as a second protection layer, but no longer relies on amplitude limiting to stop an already-sustained oscillation.
- Verified that the previously persistent reference state now decays to silence after excitation, including the 5.8–6-stage region, while the strong output-side Stage Sat and Stages interaction remains.
- Kept all parameter IDs, ranges, defaults, Models and sequencer target numbers unchanged; state schema remains version 20.

## 0.21.4 — Phaser Strength Restoration — 14 November 2026

- Restored Phaser Stage Sat to a strong cumulative per-stage curve, reducing the original maximum drive only modestly from nine-times to eight-times rather than making it gain-neutral.
- Restored maximum Phaser feedback from the over-restrained 0.82 to 0.86, close to the original 0.88, with no stage-dependent attenuation.
- Retained the separate smooth feedback safety limiter from 0.21.3. It acts on excessive loop level rather than weakening Stages or Stage Sat throughout their normal ranges.
- Measured Stage Sat and the four-to-eight-stage interaction within approximately 1–3 dB of the original Phaser behaviour in the reference test, instead of the 8–16 dB reduction in 0.21.3.
- Retained the corrected Model heading font calculation from 0.21.3 and kept all parameter IDs, ranges, defaults, Models and sequencer target numbers unchanged.

## 0.21.3 — Model Heading and Phaser Control Correction — 14 November 2026

- Matched Model section-heading glyph height to the exact ordinary-entry calculation, including the two-pixel text-area reduction used by JUCE's entry renderer. Headings retain bold weight and colour but are no longer visually larger.
- Restored most of the Phaser's original feedback strength instead of reducing it progressively with Stages, so moving Stages again produces an obvious change in notch density and character.
- Replaced the stage-dependent feedback reduction with a smooth, gain-preserving soft limiter inside the feedback return. Normal levels retain their character while excessive resonance can no longer run away around the six-stage transition.
- Strengthened Stage Sat's drive and wet curve substantially while retaining unity small-signal gain. It is clearly audible again without reinstating the previous gain multiplication through every stage.
- Kept all parameter IDs, ranges, defaults, Models and sequencer target numbers unchanged; state schema remains version 20.

## 0.21.2 — Model Heading Size and Phaser Restraint — 14 November 2026

- Corrected the actual Model section-heading glyph size. Headings now use the identical height cap used by ordinary popup entries, while retaining the requested bold weight and existing colour.
- Retained the ordinary one-row heading height with no added spacing above or below the title text.
- Reworked Phaser Stage Sat to preserve unity small-signal gain. Saturation no longer multiplies gain through every active all-pass stage or becomes disproportionately loud above six stages.
- Reduced the Stage Sat drive curve from an extreme nine-times maximum to a controlled four-times maximum while preserving progressive nonlinear colour.
- Reduced maximum Phaser feedback and added smooth stage-count compensation. Feedback strength now falls gradually as the cascade approaches twelve stages, preventing the loud resonance jump around 5.8–6 stages.
- Updated the exact Phaser response display for the compensated feedback law and retained continuous stage interpolation, 50 ms parameter smoothing and independent state memory.
- Kept all parameter IDs, displayed ranges, defaults, Models and sequencer target numbers unchanged; state schema remains version 20.

## 0.21.1 — Comb Presence and Upper-Range Correction — 14 November 2026

- Increased the audible delayed-branch level in Feedback and Feedforward Modes without raising the recirculating loop above its existing stable 0.98 limit.
- Replaced the short-delay linear interpolator with a magnitude-preserving first-order all-pass fractional delay, restoring high-frequency Comb strength and keeping the calculated response matched to the audio path.
- Reshaped Damping so ordinary positions retain substantially more high-frequency energy; 35% now reaches roughly 10 kHz instead of rolling the delayed branch down near 4 kHz.
- Focused Comb Frequency on 20 Hz–8 kHz. The complete control travel now produces useful audible teeth instead of placing the final portion above the range where a repeated Comb pattern can exist below Nyquist.
- Updated the exact Feedback and Feedforward response calculations for the stronger audible branch while retaining the All-pass Mode's unity-magnitude linear structure.
- Kept the established 85 ms multiplicative Frequency smoothing, high-feedback sub-bass protection, Designer controls, parameter IDs, Models and sequencer target numbers unchanged.
- Kept state schema version 20 because no parameter IDs or stored-state structure changed during this pre-release correction.

## 0.21.0 — Phaser Architecture and Compact Model Headings — 14 November 2026

- Added Phaser as a sixth genuine per-filter DSP Architecture, built from twelve continuously running first-order all-pass stages rather than a relabelled preset.
- Added Frequency, bipolar Feedback and Depth controls on FILTER. Phaser hides the unrelated standard Type, Cutoff, Resonance and Slope controls while retaining shared Drive and distortion controls.
- Added six context-sensitive Phaser Designer controls per filter: continuously blended 2–12 Stages, Spread, Skew, feedback Damping, per-stage Saturation and Stereo offset.
- Added the exact linear Phaser response to the permanent display, including the continuously interpolated stage taps and bounded damped feedback loop. Nonlinear Stage Saturation, Stereo and selectable distortion remain outside the mono small-signal curve.
- Inserted Internal distortion into the Phaser feedback return with its own state-memory bank, separate from every existing Architecture and the external Pre/Post path.
- Added Clean Phaser, Classic Phaser, Deep Cascade and Wide Phaser Factory Models plus Phaser User Model save/load whitelisting.
- Added 18 F1/F2 Phaser sequencer targets for all three continuous FILTER controls and all six Designer controls, appended after the existing target numbers.
- Removed the PopupMenu framework's extra 50% section-heading height. Factory and User Model headings now use exactly the same font size and row height as ordinary entries while retaining their colour and bold style.
- Added bounded Phaser randomisation, 50 ms coefficient smoothing and direct architecture crossfading without resetting all-pass state.
- Advanced the pre-release state schema to version 20 for the 18 new automatable Phaser parameters.

## 0.20.0 — Formant Architecture — 14 November 2026

- Added Formant as a fifth genuine per-filter DSP Architecture beside Clean SVF, Ladder, OTA and Comb.
- Added continuous Vowel morphing through A, E, I, O and U plus two-octave Shift and broad/gentle-to-sharp/prominent Focus controls on FILTER. Formant hides the unrelated standard Type, Cutoff, Resonance and Slope controls.
- Built the audio path from three independently stateful topology-preserving band-pass filters. Vowel centre frequencies interpolate logarithmically and every coefficient-driving control uses 50 ms smoothing.
- Added six context-sensitive Formant Designer controls per filter: F1 Level, F2 Level, F3 Level, Width, Spread and Tilt.
- Added the exact linear three-band Formant response to the permanent display, including Vowel, Shift, Focus and every Designer setting.
- Made Internal distortion process the three Formant bands separately before their level, Tilt and summing stages, with independent state memory for each band.
- Added Natural Formant, Bright Formant, Deep Formant and Nasal Formant Factory Models plus Formant User Model save/load whitelisting.
- Added 18 F1/F2 Formant sequencer targets for all continuous FILTER and Designer controls, appended after the existing target numbers.
- Advanced the pre-release state schema to version 19 for the 18 new automatable Formant parameters.

## 0.19.1 — Comb Frequency Smoothing and Interface Refinement — 14 November 2026

- Changed Comb Frequency from 20 ms linear-Hz smoothing to 85 ms multiplicative smoothing, giving perceptually even movement and substantially smoother delay-time changes in the low-frequency range.
- Added a gentle feedback-dependent low-cut inside every live Comb delayed branch. It begins only above 70% Feedback, progressively targets frequencies below 320 Hz and blends up to 45% of a 45 Hz high-pass, restraining sub-bass buildup without removing the established Comb character.
- Included the new linear low-frequency protection in the calculated Comb response so the permanent graph remains accurate.
- Shortened the Comb FILTER captions from `FREQUENCY` and `FEEDBACK` to `FREQ` and `FDBK` without changing parameter names, IDs, ranges or automation.
- Reduced Factory/User Model dropdown section headings to the same visual text size as the menu items while retaining bold emphasis.
- Changed the FILTER tab selector LED to aqua and the DESIGNER selector LED to the Sequencer's established Bipolar red.
- Kept state schema version 18 because no parameter, range, default, model format or sequencer-target mapping changed.

## 0.19.0 — Comb Filter Architecture — 14 November 2026

- Added `Comb` as a fourth genuine per-filter DSP Architecture beside Clean SVF, Ladder and OTA, using independent fractional-delay state for both filters and channels.
- Made the FILTER view context-sensitive: Comb replaces Type, Cutoff, Resonance and Slope with Mode, Frequency, Feedback and Damping while retaining the shared Drive and distortion controls.
- Added independently running Feedback, Feedforward and All-pass Comb Modes. Mode changes use a direct 50 ms crossfade between live engines rather than coefficient interpolation or state resets.
- Added six Comb Designer controls per filter: Fine Tune, Polarity, Stereo Spread, Dispersion, Loop Saturation and Feedback Limit.
- Added the exact linear Comb response to the permanent graph, including fractional delay, Damping, Dispersion, Fine Tune, Polarity and Mode. Stereo Spread and nonlinear Loop Saturation, Feedback Limit and selectable distortion remain outside the mono small-signal curve.
- Inserted `Internal` distortion into each Comb Mode's delayed branch and allocated separate distortion-state memory for all three live Modes.
- Added Clean Comb, Metallic Comb, Hollow Comb and Wide Stereo Comb Factory Models plus Comb-specific User Model save/load whitelisting.
- Added 18 F1/F2 Comb sequencer targets for the three continuous FILTER controls and six Designer controls, appended after all existing target numbers. Mode remains a deliberate dropdown choice rather than a continuously modulated target.
- Included all Comb controls in bounded randomisation and retained natural, uncondensed control labels throughout the context-sensitive layout.
- Advanced the pre-release state schema to version 18 for the 20 new automatable Comb parameters.

## 0.18.0 — Internal Distortion Placement — 13 November 2026

- Enabled the existing per-filter `Internal` distortion Placement for all three implemented filter Architectures and removed the former unavailable label and disabled menu item.
- Inserted the selected distortion into the Clean SVF's bounded Designer Feedback return, the Ladder's stored resonance-feedback component before its protected delay-free solve, and the OTA's damped bounded resonance return.
- Kept the Ladder's arbitrary selectable distortion outside its numerical iteration, so stateful and discontinuous models cannot invalidate the derivative used by the nonlinear feedback solver.
- Added independent distortion memory banks for the external Pre/Post path and for each Architecture's Internal path, preventing stateful distortion history from leaking between unrelated signal positions or Architectures.
- Retained the existing Drive, Dist Type and Placement parameter IDs, ranges, defaults and automation mappings; no new parameter or preset-state migration is required.
- Replaced the development-status README with a user manual covering installation, signal routing, every FILTER and DESIGNER control, Architectures, Models, distortion Placement, sequencer operation, portable files and source building.
- Preserved the repository badges and added `Resources/Dusk.jpg` so the manual's interface image resolves when the source is uploaded.
- Kept state schema version 17 because this stage changes DSP routing, interface availability and documentation without adding or changing stored parameters.

## 0.17.1 — Designer Character Revoicing — 13 November 2026

- Revoiced the existing Designer DSP ranges after extreme settings proved too subtle in listening tests; no parameter IDs, displayed ranges, defaults, model format, sequencer targets or state schema changed.
- Expanded Clean SVF Resonance Shape, doubled maximum Bass Loss to 24 dB, doubled maximum Pole Spread to ±3 octaves and widened Feedback Limit from 0.25–4.0 to 0.1–8.0.
- Lowered the maximum Core Saturation threshold fivefold and replaced the former bias-normalised Sat Asym curve with bounded independent positive/negative thresholds for much clearer even-harmonic character without destabilising filter memory.
- Increased Clean SVF maximum Feedback gain from 0.95 to 0.995 while retaining the bounded return and exact response calculation.
- Expanded Ladder Stage Saturation and Feedback Saturation drive from 8x to 32x at maximum, with a shaped upper-range response that keeps the lower half controllable.
- Expanded OTA Cell Drive from 10x to 40x at maximum and greatly widened Feedback Damping's bandwidth and resonance-restraint range.
- Increased Ladder and OTA Resonance Compensation from 2.5x/2.25x to 4x maximum input gain at full Resonance.
- Kept all 0% nonlinear settings exactly transparent and retained 50 ms smoothing, continuous live states and exact low-level response-graph tracking.
- Passed 21,600 Clean SVF graph-versus-audio response checks, 5,625 Core/Sat Asym static stress cases, 180 rapid nonlinear automation cases, 2,025 bounded-feedback stress cases, and 500,000-sample Ladder and OTA automation/stability suites.
- Retained state schema version 17 because this stage changes only DSP voicing and documentation.

## 0.17.0 — OTA Architecture — 13 November 2026

- Added `OTA` as a third genuine per-filter DSP architecture beside Clean SVF and Ladder, with its own eight-cell state, feedback return and standard LPF, BPF, HPF, NOTCH and PEAK outputs.
- Made the existing continuous 6–48 dB/octave Slope select and interpolate one through eight OTA cells without changing the basic FILTER-tab workflow.
- Added context-sensitive Cell Drive, Feedback Damping and Resonance Compensation controls to each OTA Designer panel, using 50 ms smoothing and sequencer-sized knob layout.
- Implemented unity-small-signal nonlinear transconductance-cell drive, a bounded below-unity one-sample resonance return, continuously variable feedback-path damping with phase-lag compensation, and resonance-linked input compensation.
- Added exact low-level OTA response calculation to the permanently visible response graph, including continuous cell depth, feedback delay, damping and compensation.
- Kept Clean SVF, Ladder and OTA engines live and changed Architecture switching to a direct 50 ms crossfade between the actual previous and selected engines; unrelated coefficients are never interpolated.
- Added Clean OTA, Punchy OTA, Hot OTA and Dark OTA Factory Models plus OTA-specific User Model save/load whitelisting.
- Added F1/F2 OTA Cell Drive, Feedback Damping and Resonance Compensation sequencer targets, appended after every existing target so prior target numbers remain unchanged.
- Passed 4,050 analytic-versus-impulse OTA response checks, 500,000 rapid nonlinear automation samples, rail-lock and silence-recovery checks, plus an explicit high-level Cell Drive difference test. Re-ran the complete Clean SVF, saturation, bounded-feedback and Ladder validators without regression.
- Advanced the pre-release state schema to version 17 for the six new automatable OTA Designer parameters.

## 0.16.1 — Designer Spacing and Factory Model Contrast — 13 November 2026

- Moved every Clean SVF and Ladder Designer knob down by 8 px, creating clear separation beneath the new Model header while retaining the existing horizontal alignment and sequencer-sized knobs.
- Revoiced all Factory Models except the neutral Clean SVF reference with substantially wider Designer-value differences.
- Made Warm SVF and Wide Resonance use much stronger Core Saturation, Feedback, resonance shaping and related character settings so they remain more readily distinguishable without changing standard FILTER controls.
- Made Clean Ladder fully linear and uncompensated, retained Classic Ladder as the moderate reference, pushed Acid Ladder to the strongest supported internal nonlinear settings, and separated Warm Vintage between those extremes.
- Kept Type, Cutoff, Resonance, Slope, Drive, distortion settings, routing, sequencer state and the other filter untouched when recalling a Model.
- Changed no DSP equations, parameters, parameter IDs, state schema or sequencer targets; the state schema remains version 16.

## 0.16.0 — Factory / User Filter Models — 13 November 2026

- Added independent Model selectors to the Filter 1 and Filter 2 Designer headers without displacing the permanently visible response display or the existing two-row Designer layouts.
- Added four editable Clean SVF Factory Models and four editable Ladder Factory Models, grouped by their genuine DSP Architecture rather than presented as opaque filter algorithms.
- Made Model recall change only the chosen filter's Architecture and the Designer parameters supported by that Architecture. Type, Cutoff, Resonance, Slope, Drive, distortion settings, routing, sequencer state and the other filter are deliberately untouched.
- Added a `CUSTOM` state which appears whenever the recalled Architecture or any included Designer control is edited, while preserving all recalled values.
- Added per-filter `...` menus to save the current Architecture-specific design as a User Model, refresh the shared User list or open the Models folder.
- Added naturally sorted, filter-neutral `.duskmodel` files under the portable `Dusk/Models` folder. A User Model saved from either filter can be recalled into either filter.
- Used atomic User Model writes, explicit format/version validation and Architecture-specific parameter whitelists. Unknown values are ignored and standard FILTER controls cannot be injected through a Model file.
- Kept Factory Models read-only and kept User Models separate from full-plugin `.duskpreset` files.
- Added no parameters and changed no audio-processing functions, parameter IDs, sequencer targets or state schema; the state schema remains version 16.

## 0.15.1 — Context Help Identity and Layout Fix — 13 November 2026

- Fixed dropdown hover help incorrectly displaying `DUSK` when JUCE reported a nameless internal ComboBox child beneath the pointer.
- Assigned one explicit contextual-help title and description to every main label/dropdown pair, so hovering `ROUTING`, Architecture, Type, Dist Type or Placement now produces identical help over both parts of the control.
- Removed the generic `DUSK` hover fallback entirely. An unnamed child now resolves its owning control; if no valid title exists, only that hovered component's own description is shown.
- Changed hover help from a title-only first line plus description to `CONTROL | description`, allowing the sentence to use both available lines.
- Expanded the fixed help strip from 670 x 28 px to the available 803 x 32 px area beside the bottom buttons.
- Disabled horizontal help-text compression so glyph proportions remain natural and consistent.
- Applied the same two-line formatting rule to knob/value changes and all Sequencer hover help, including target depth, scrolling and randomisation controls.
- Made no DSP, parameter, preset-schema or sequencer-target changes; the state schema remains version 16.

## 0.15.0 — Ladder Feedback Saturation — 13 November 2026

- Added independent 0–100% `FB SAT` controls to both context-sensitive Ladder Designer panels.
- Placed the new nonlinearity inside each Ladder resonance return rather than after the filter, keeping it distinct from Stage Saturation and the selectable Pre/Post distortion bank.
- Used a bounded four-iteration solve for the nonlinear delay-free feedback equation, preserving stable instantaneous feedback as the control is automated.
- Preserved the exact v0.14 Ladder equation at the 0% default and kept Feedback Saturation naturally inactive while Resonance is 0%.
- Kept a unity small-signal slope so the existing calculated response remains exact at normal graph level while the control changes loud resonance and self-oscillation character.
- Added 50 ms smoothing, safe randomisation, double-click reset and F1/F2 FB Sat sequencer targets without changing any existing target number.
- Expanded the Ladder Designer's first row to three naturally spaced sequencer-sized controls: Stage Sat, FB Sat and Res Comp.
- Passed 2,700 analytic-versus-impulse response checks across both Feedback Saturation endpoints, plus 500,000 rapid nonlinear automation samples, rail-lock detection, silence recovery and an explicit audible-difference check.
- Advanced the pre-release state schema to version 16 for the two new automatable parameters.

## 0.14.0 — Nonlinear Ladder Architecture — 13 November 2026

- Added `Ladder` as the first additional genuine per-filter DSP architecture beside the unchanged Clean SVF.
- Implemented an independent nonlinear cascaded-pole engine with persistent per-stage state, unity-small-signal stage saturation and an internally solved resonance feedback path.
- Made the existing 6–48 dB/octave Slope control continuously select one through eight Ladder poles, with the classic four-pole position at 24 dB/octave.
- Derived LPF, BPF, HPF, NOTCH and PEAK from the Ladder's own continuously running tap combinations; Type remains a standard FILTER-tab choice rather than an architecture or Model.
- Added 50 ms dual-engine Architecture crossfading. Clean SVF and Ladder remain live so Architecture automation never coefficient-interpolates unrelated algorithms or recalls stale state.
- Added context-sensitive per-filter `STAGE SAT` and `RES COMP` Designer controls, with separate automatable parameters, double-click defaults, randomisation and four new sequencer targets.
- Extended the response display with the exact Ladder low-level transfer including pole interpolation, resonance feedback and Resonance Compensation. Stage Saturation remains intentionally outside the small-signal graph because it is nonlinear.
- Kept the Clean SVF response and audio-processing function bodies byte-for-byte identical to v0.13.1; its default architecture path returns the same calculated output.
- Passed 1,350 Ladder analytic-versus-impulse response checks with a worst relative error below 0.0000004, plus 500,000 rapid nonlinear automation samples, rail-lock detection and silence recovery.
- Kept selectable `Internal (N/A)` distortion disabled; architecture-specific insertion and protection remain a separate stage.
- Advanced the pre-release state schema to version 15 for the four new Ladder Designer parameters and the expanded Architecture choice list.

## 0.13.1 — Architecture Selector Layout Correction — 12 November 2026

- Removed the redundant standalone ARCHITECTURE page and its third header LED, restoring the simpler FILTER / DESIGNER workflow.
- Moved each independent Architecture selector directly onto its corresponding FILTER panel, above Type, Dist Type and Placement.
- Matched the Architecture selectors to the established 90 x 20 px Sequencer-style dropdown size and retained natural, uncondensed text rendering.
- Kept the architecture registry, automatable per-filter parameters, DSP dispatch and response dispatch introduced in 0.13.0 unchanged.
- Kept DESIGNER context-sensitive: each side continues to follow its filter's selected genuine DSP architecture and will expose only that engine's supported design controls.
- Existing `MainView=Architecture` interface settings now naturally reopen on FILTER; audio state and the version-14 parameter schema are unchanged.
- Clarified that `Internal (N/A)` is reserved for inserting the selected distortion inside a supported architecture's bounded nonlinear feedback path. It will become `Internal` only where that routing is implemented and stability-tested.

## 0.13.0 — Context-Sensitive Architecture Foundation — 12 November 2026

- Added a third vertical `ARCHITECTURE` LED choice beside FILTER and DESIGNER in the clear header area to the right of the logo, preserving the vertical layout without covering the artwork.
- Added independent, automatable Filter 1 and Filter 2 Architecture parameters. `Clean SVF` is the first registered genuine DSP structure and remains the default for both filters.
- Introduced a central architecture descriptor registry with stable IDs, display names, Designer names and concise capability summaries for future DSP engines.
- Added an ARCHITECTURE view with independent per-filter selectors and architecture summaries while keeping the calculated Filter Response permanently visible in the centre.
- Routed both audio processing and response calculation through architecture dispatch functions. Clean SVF currently resolves to the unchanged v0.12 processing and graph implementations, so this structural stage does not alter its sound.
- Made each Designer heading follow its filter's selected architecture and made Designer control visibility architecture-specific. The current eight controls per side are now explicitly Clean SVF controls rather than speculative universal controls.
- Persisted FILTER / ARCHITECTURE / DESIGNER view selection in `Settings.ini` and retained natural, uncondensed label rendering.
- Kept Architecture separate from the future Factory / User Model layer: an architecture selects real DSP, while a Model will recall an editable configuration of that DSP and its Designer.
- Advanced the pre-release Dusk state schema to version 14 for the two new per-filter Architecture parameters.

## 0.12.0 — Bounded Feedback Designer — 12 November 2026

- Added independent 0–100% Feedback controls to both Mode Designer panels, returning each filter's previous completed output through a genuine one-sample internal loop.
- Mapped Feedback to a maximum loop gain of 0.95 so it can intensify resonance and become self-sustaining at suitable settings without an unbounded direct return.
- Added independent 0–100% Feedback Limit controls with a soft threshold spanning 0.25–4.0; lower values constrain high-level oscillation sooner while retaining unity low-level slope.
- Smoothed Feedback and Feedback Limit over 50 ms to protect manual, host-automation and sequencer movement through sensitive loop settings.
- Kept both controls exactly inactive at 0% Feedback and continuously updated the return state so enabling the loop never recalls stale audio.
- Extended the calculated response display with the exact low-level closed-loop transfer, including its one-sample delay, while honestly leaving the nonlinear Feedback Limit out of the high-level graph.
- Filled each Designer panel as two rows of four sequencer-sized knobs. Used a uniform natural 9 px Designer-label font and concise `POLE SPRD` caption so labels and complete draggable `::` markers fit without horizontal scaling.
- Added F1/F2 Feedback and F1/F2 FB Limit sequencer targets and included both control pairs in bounded randomisation.
- Kept selectable Internal distortion placement reserved for a later stage that explicitly inserts those distortion models into this new bounded return.
- Advanced the pre-release Dusk state schema to version 13 for the four new automatable parameters.

## 0.11.0 — Always-Visible Response and Pole Spread — 12 November 2026

- Kept the calculated Filter Response display permanently visible in the same centre panel on both FILTER and DESIGNER views.
- Rebuilt the Designer layout as two three-column rows per filter around the response display while leaving every FILTER-tab knob and control at its established size and position.
- Reduced only Designer knobs to the sequencer Attack / Release footprint of 52 x 49 px; retained natural label proportions and complete draggable `::` target markers.
- Added independent 0–100% Pole Spread controls for Filter 1 and Filter 2, offsetting cascaded pole stages by up to ±1.5 octaves above 12 dB/octave.
- Made 0% mathematically identical to the established aligned-pole response and kept Pole Spread naturally inactive at 12 dB/octave or below.
- Extended the calculated response display with the same Pole Spread geometry used by the audio path across LPF, BPF, HPF, Notch and Peak.
- Added F1 Pole Spread and F2 Pole Spread sequencer targets and included both in safe randomisation up to 75%.
- Advanced the pre-release Dusk state schema to version 12 for the two new automatable parameters.

## 0.10.1 — Memory-Safe Saturation Fix — 12 November 2026

- Fixed the severe clicks, audio dropouts and positive/negative full-scale rail locks exposed by moving Sat Asym and Core Sat in the v0.10.0 user recording.
- Stopped Core Saturation and Saturation Asymmetry from rewriting the one-pole, SVF, continuous-slope and Bass Loss integrator memories.
- Moved nonlinear shaping to the completed instantaneous filter-core signal before the Bass Loss shelf, preserving the intended per-filter character without destabilising stored filter state.
- DC-blocked only the asymmetric difference component at 5 Hz, leaving centred symmetric saturation and the established low-level response intact.
- Increased Core Sat and Sat Asym parameter smoothing from 20 ms to 50 ms for safer manual, host-automation and sequencer movement.
- Kept every parameter ID, range, default, sequencer target and state schema unchanged at version 11.

## 0.10.0 — Saturation Asymmetry Designer — 11 November 2026

- Added independent bipolar Saturation Asymmetry controls to both Mode Designer panels.
- Biased each filter's internal Core Saturation toward either signal polarity, creating continuously variable even-harmonic character without adding another external distortion stage.
- Kept the centred 0% position perfectly symmetrical and made Saturation Asymmetry exactly inactive whenever Core Saturation is 0%.
- Removed DC offset at the nonlinear centre and normalised its local slope, preserving zero output at zero input and the established unity small-signal response.
- Smoothed Saturation Asymmetry over 20 ms, added F1 Sat Asym and F2 Sat Asym sequencer targets, and included both in safe bipolar randomisation.
- Added the fifth Designer knob to each filter's existing aligned row without moving the FILTER-tab essentials or response display.
- Advanced the pre-release Dusk state schema to version 11 for the two new automatable parameters.

## 0.9.0 — Core Saturation Designer — 11 November 2026

- Added independent 0–100% Core Saturation controls to the two Mode Designer panels.
- Implemented Core Saturation as soft nonlinear limiting inside the one-pole and SVF integrator memories, rather than as another pre/post waveshaper.
- Kept 0% mathematically transparent and used a unity small-signal slope so low-level response remains consistent with the calculated graph.
- Applied the internal saturation consistently across LPF, BPF, HPF, Notch and Peak, including active continuous-slope stages.
- Smoothed Core Saturation over 20 ms, added F1 Core Sat and F2 Core Sat sequencer targets, and included both in safe randomisation up to 70%.
- Widened the Designer caption bounds without changing or horizontally scaling the font, leaving enough room for the complete draggable `::` markers on Resonance Shape, Bass Loss, Resonance Limit and Core Sat.
- Advanced the pre-release Dusk state schema to version 10 for the two new automatable parameters.

## 0.8.0 — Standard Filter Types and Resonance Limit — 11 November 2026

- Added independent FILTER-tab Type selectors for Filter 1 and Filter 2 with genuine LPF, BPF, HPF, NOTCH and PEAK state-variable responses.
- Kept standard response Type separate from Designer architecture and character: Comb remains a future topology, while Ladder remains a future architecture / Designer preset family.
- Smoothed Type changes over 20 ms by morphing between simultaneously available SVF outputs without resetting filter state.
- Mirrored the continuous 6–48 dB slope system for HPF, added progressively cascaded normalised band stages for BPF, and added same-cutoff stage progression for Notch and Peak.
- Extended the exact response display to calculate every new response type, including routing-aware serial and parallel combinations.
- Added independent 0–100% Resonance Limit controls to both Mode Designer panels, with 100% preserving the established full resonance range.
- Applied Resonance Shape, Resonance Limit and Bass Loss consistently across all five standard response types.
- Added F1 Resonance Limit and F2 Resonance Limit as sequencer targets and included Type and Resonance Limit in safe randomisation.
- Advanced the pre-release Dusk state schema to version 9 for four new automatable parameters.

## 0.7.0 — Resonance-Linked Bass Loss — 11 November 2026

- Added independent 0–100% Bass Loss controls to the Filter 1 and Filter 2 Mode Designer panels.
- Modelled classic resonance-linked low-end thinning with a smooth one-pole shelf two octaves below each filter's Cutoff.
- Scaled Bass Loss from 0 dB to a maximum -12 dB using the shaped effective resonance, so Resonance Shape genuinely influences the model behaviour.
- Made Bass Loss naturally fade out between 12 and 6 dB/octave, reaching exactly no loss at the true non-resonant one-pole endpoint.
- Kept 0% mathematically transparent and continuously ran the shelf state so automation and sequencer movement remain click-free.
- Extended the calculated response display with the exact same shelf transfer used by the audio path.
- Added F1 Bass Loss and F2 Bass Loss as sequencer targets and included both in safe randomisation up to 70%.
- Kept Bass Loss as an ordinary editable per-filter parameter so future Factory / User Designer presets can populate it without locking the filter to a fixed model.
- Advanced the pre-release Dusk state schema to version 8 for the two new automatable Designer parameters.

## 0.6.0 — Resonance Shape Designer — 11 November 2026

- Added the first dedicated character control to both Mode Designer panels: independent bipolar Resonance Shape knobs for Filter 1 and Filter 2.
- Made negative Resonance Shape values produce a more restrained, gradual resonance build and positive values produce an earlier, more aggressive peak.
- Kept the centred 0% position mathematically identical to the established Clean SVF response and added a centre detent plus double-click reset.
- Smoothed both new controls over 20 ms, reflected them in the exact response calculation and exposed them as independent sequencer targets.
- Added Resonance Shape to safe randomisation while limiting its random range to -75% through +75%.
- Aligned each filter's Drive and Slope bottom row directly beneath its Cutoff and Resonance top row.
- Matched both Dist Type and Placement selectors to the sequencer selector size of 90 x 20 px.
- Naturally sorted the Dist Type names alphabetically while preserving the correct DSP algorithm and contextual help behind every choice.
- Advanced the pre-release Dusk state schema to version 7 for the two new automatable parameters and reordered choice list.

## 0.5.1 — Basic 6–48 dB Slope — 11 November 2026

- Moved both Slope knobs from the advanced Designer view onto the FILTER tab beside Cutoff, Resonance and Drive.
- Expanded each independent Slope range from 12–24 to a continuous 6–48 dB/octave while retaining 12 dB/octave as the default.
- Added a true one-pole 6 dB endpoint that smoothly blends into the existing resonant two-pole core at 12 dB.
- Extended the upper range with three continuously introduced non-resonant TPT stages, reaching 24, 36 and 48 dB/octave without fixed slope switching.
- Kept every filter state running continuously and retained 20 ms parameter smoothing for click-free Slope movement and sequencer animation.
- Updated the response calculation to match the complete one-pole, resonant core and multi-stage cascade exactly.
- Extended the graph floor from -60 to -96 dB so the new 36 and 48 dB/octave responses remain visibly distinct.
- Kept F1 Slope and F2 Slope available as sequencer targets and expanded safe randomisation to the full 6–48 dB range.
- Advanced the pre-release Dusk state schema to version 6 because the parameter range and normalised automation mapping changed.

## 0.5.0 — Continuous Designer Slope — 11 November 2026

- Added the first real Mode Designer control independently to Filter 1 and Filter 2: continuously variable Slope from 12.0 to 24.0 dB/octave.
- Implemented Slope by continuously lowering a second non-resonant TPT stage from the top of the usable band to the main cutoff rather than switching between fixed slope buttons.
- Kept 12.0 dB/octave as the default so the established v0.4.0 Clean SVF sound remains unchanged until Slope is raised.
- Smoothed Slope changes in the audio path and kept the additional stage running continuously to prevent state-reset clicks while automating it.
- Extended the calculated response display with the exact same two-stage blend used by the audio path.
- Added F1 Slope and F2 Slope to the sequencer target system, including per-target Depth and animated knob/graph display.
- Included both Slope controls in safe randomisation and added the two live knobs to the FILTER 1 / FILTER 2 Mode Designer areas.
- Advanced the pre-release Dusk state schema to version 5 because the two new automatable parameters change the preset state.

## 0.4.0 — Calculated Response Display — 5 November 2026

- Replaced the temporary graph message with live Filter 1, Filter 2 and combined frequency-response curves calculated from the implemented Clean SVF state update.
- Made serial response use complex multiplication and parallel response use phase-correct complex summation.
- Made the graph follow Cutoff, Resonance, per-filter Power, routing and sequencer-animated Cutoff / Resonance values.
- Added a neutral OUT curve alongside the two filter-coloured curves and expanded the graph to a useful +30 dB to -60 dB range.
- Kept the graph honest for nonlinear processing: it shows the Clean SVF small-signal response and does not pretend selectable distortion has one fixed response.
- Restored both filter controls to ordinary small round LEDs while keeping their corrected amber lit-is-on Power behaviour and title-row positions.
- Kept state schema 4 because this stage adds no parameters or preset-format changes.

## 0.3.1 — Filter Power Controls — 5 November 2026

- Replaced the confusing per-filter Bypass switches with true Power parameters: lit means processing is on, and unlit means it is off.
- Changed both per-filter Power symbols to the existing amber LED colour.
- Removed the BYPASS text and moved each compact power symbol to the top-right of its filter panel, aligned with the FILTER 1 / FILTER 2 title.
- Removed the redundant one-choice Model dropdowns and their parameter IDs. The Clean SVF remains the internal architecture foundation for the Designer.
- Kept the confirmed working Cutoff, Resonance, distortion, routing and MIX audio behaviour unchanged.
- Advanced the pre-release Dusk state schema to version 4 without compatibility code.

## 0.3.0 — First Clean SVF Architecture — 5 November 2026

- Moved the vertical FILTER / DESIGNER LED selectors into the clear header space to the right of the Dusk logo so they no longer overlap the artwork.
- Added independent topology-preserving-transform State-Variable Filter low-pass cores for Filter 1 and Filter 2.
- Added independent 20 Hz–20 kHz Cutoff, Resonance and smoothly crossfaded Bypass controls for both filters.
- Made Pre and Post distortion placement genuinely distinct around each filter core while continuing to keep unsupported Internal placement unavailable.
- Added F1/F2 Cutoff and Resonance to the existing sequencer target system, including per-target Depth and animated destination display.
- Extended safe randomisation to both Cutoff and Resonance pairs.
- Updated the response display status to identify the active Clean SVF DSP without drawing unverified curves; calculated curves remain the next stage.
- Advanced the pre-release Dusk state schema to version 3 without legacy conversion.

## 0.2.0 — Dual-Filter Structure — 5 November 2026

- Added vertical FILTER and DESIGNER LED radio choices beside the Dusk logo and persisted the selected view in `Settings.ini`.
- Added equal Filter 1 and Filter 2 control areas with a centred 206 px response-display foundation; no decorative response curves are shown before real filter DSP exists.
- Added simultaneous Filter 1 and Filter 2 Mode Designer areas. Their controls remain intentionally empty until each architecture supplies meaningful parameters.
- Replaced the single global distortion ownership with independent Filter 1 and Filter 2 Distortion Type, Drive and Placement parameters and separate stateful distortion processing.
- Added Filter 1 only, Filter 2 only, serial Filter 1 into Filter 2, and unity-preserving parallel routing.
- Marked Internal distortion unavailable until a filter architecture provides a genuine nonlinear feedback path; Pre and Post remain structurally separate but sound identical while the filter cores are transparent.
- Replaced the sequencer's single Dist destination with independent F1 Drive and F2 Drive targets while retaining all target Depth behaviour.
- Advanced the clean Dusk state schema to version 2; no legacy conversion was added during this pre-release design phase.
- Kept MIX, OUT, Power, Mix Lock, presets, settings, randomisation, contextual help and the complete hide/show sequencer and Gate systems.

## 0.1.2 — Clean Compiler Output — 5 November 2026

- Renamed the local editor constrainer pointer so it no longer hides JUCE's inherited `AudioProcessorEditor::constrainer` member.
- Removed the resulting MSVC C4458 compiler warning without changing interface layout or behaviour.

## 0.1.1 — Original Interface Geometry Restored — 4 November 2026

- Restored the exact original upper-interface surround, colour strip and all nine control-panel rectangles.
- Restored the original header, preset navigation, Theme, Power, information-row and action-button positions.
- Restored the retained DIST, MIX and OUT knobs to their original 60×57 sizing and exact Afterglow positions.
- Left every removed delay-control position clean and empty for the future Dusk filter design instead of replacing the layout with newly designed filter panels.
- Restored the preset browser's original panel geometry and browser MIX control.
- Removed the additional outer border that had been added around the sequencer; the original sequencer's own styling remains unchanged.
- Kept the Dusk logo and all 0.1.0 processor, identity, preset and sequencer separation work unchanged.

## 0.1.0 — Independent Filter Template — 4 November 2026

### New project identity

- Created Dusk as a separate VST3 project with product code `dsk1`, bundle ID `com.sl23.dusk` and `Fx Filter` category.
- Started a new `DuskParameters` schema at version 1.
- Added independent `.duskpreset` and `.duskseq` formats.
- Moved portable settings, presets and user sequences to the separate `Dusk` data tree.

### Clean processor foundation

- Replaced the former effect engine with a transparent mono/stereo signal path.
- Removed all echo buffers, timing, repeat routing, freeze capture, multi-tap processing, delay modes, conversion and migration code.
- Retained the complete 17-model distortion bank, with 0% DIST exactly transparent.
- Retained smoothed MIX, OUT and bypass processing.
- Reserved distinct Filter 1 Type, Filter 2 Type and Serial / Parallel routing parameters without inventing filter DSP before the design is settled.
- Reserved pre-filter / post-filter distortion placement for the later filter stage.

### Interface and workflow retained

- Retained the scalable panel framework, logo resource loading, version label, Theme, fixed colour bar and contextual help.
- Reserved independent Filter 1 and Filter 2 parameters and separate type-colour hooks without replacing the original panel geometry.
- Retained preset folders, favourites, copy/paste, saving, Save As, quick selection and previous/next navigation.
- Retained portable interface settings, Power, MIX, OUT and Mix Lock.
- Updated randomisation to affect only the currently meaningful distortion controls and a safe OUT trim.

### Sequencer retained

- Retained the complete 32-step hide/show sequencer, waveform tools, saved user sequences, Host Sync, Played trigger, direction modes, polarity modes, Start / End, Attack / Release, Depth / Offset and animation.
- Retained all 16 target slots, enable state and individual target Depth.
- Rebuilt the target list around the new Dusk parameters only.
- Retained the complete per-step Gate editor and changed its routes to Input, Effect, Output and Off so no delay-feedback concept remains.
