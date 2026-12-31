# Dusk

<div align="center">

[![Release](https://img.shields.io/github/v/release/sl2365/Dusk?style=for-the-badge-square&logo=github&logoColor=white&color=orange)](https://github.com/sl2365/Dusk/releases/latest/download/Dusk.rar)
[![Release Date](https://img.shields.io/github/release-date/sl2365/Dusk?style=for-the-badge-square&logo=github&logoColor=white&color=yellow)](https://github.com/sl2365/Dusk/releases)
[![Latest Asset Downloads](https://img.shields.io/github/downloads/sl2365/Dusk/latest/Dusk.rar?style=for-the-badge-square&logo=github&logoColor=white&label=downloads-latest&displayAssetName=false&color=blue)](https://github.com/sl2365/Dusk/releases/latest)
[![Total Downloads](https://img.shields.io/github/downloads/sl2365/Dusk/total?style=for-the-badge-square&logo=github&logoColor=white&label=downloads-total&color=blue)](https://github.com/sl2365/Dusk/releases)

</div>

![Dusk](Resources/Dusk1.jpg)

![Dusk](Resources/Dusk2.jpg)

# Introduction

Dusk is a dual creative-filter VST3 by Dead Channel Audio. Each filter combines standard response controls with a selectable DSP architecture, editable architecture-specific Designer settings, its own distortion stage, sequencer modulation and an independent input/sidechain envelope follower.

Credits: Many thanks to Artvera for the logo and background graphics.

## Requirements

- Windows x64
- A 64-bit VST3 host
- A writable VST3 folder if Dusk's portable settings, presets, sequences and Models are to remain beside the plugin

## Usage

### Contents

| Getting started | Sound design | Modulation and workflow |
|---|---|---|
| [Installation](#installation) | [FILTER view](#filter-view) | [Sequencer](#sequencer) |
| [Quick start](#quick-start) | [Architectures](#architectures) | [Presets and global controls](#presets-and-global-controls) |
| [Signal routing](#signal-routing) | [DESIGNER view](#designer-view) | [Portable files](#portable-files) |
| | [Filter Models](#filter-models) · [Distortion](#distortion) | [Build](#build) · [Testing](#testing) |

### Installation

1. Extract `Dusk.vst3` from the release archive.
2. Copy it into a folder scanned by the host for VST3 plugins.
3. Rescan plugins in the host and load Dusk as an audio effect.

Dusk creates a portable `Dusk_Data` folder beside the installed plugin. Existing `Dusk` folders are renamed automatically. If the chosen VST3 folder is protected by Windows, give the current account write access or use another scanned folder that is writable.

### Quick start

1. Select `Filter 1`, `Filter 2`, `1 > 2`, `2 > 1` or `1 + 2` from Routing.
2. Use each amber filter LED to switch that filter on or off. Lit means on.
3. Choose an Architecture for each active filter. Clean SVF, Ladder, Diode Ladder, Steiner-Parker, Vactrol/LPG, Korg-35/MS-20, OTA and Sallen-Key use the standard Type control; Comb, Formant, Phaser, Modal Resonator and Spectral Bank provide their own main controls.
4. Choose a response Type and adjust Cutoff, Resonance and Slope or Gain. For specialised architectures, use their contextual controls (see [FILTER view](#filter-view)).
5. Add Drive, choose a distortion Type, then use the amber PRE, INTERNAL or POST radio selection to place it in the signal path.
6. Click anywhere inside the outlined FILTER/DESIGNER selector to swap views, then use DESIGNER to change the controls belonging to the selected Architecture or recall a Model.
7. Use MIX and OUT to set the final wet balance and level.

Hover any control or its label to see its matching description in the fixed help strip.

### Signal routing

Choose a single filter, connect both in series, or blend them in parallel.

```mermaid
flowchart LR
    subgraph Single[Single filter]
        A[Input] --> B[Filter 1 or Filter 2] --> C[Wet signal]
    end
    subgraph Series[Series]
        D[Input] --> E[First filter] --> F[Second filter] --> G[Wet signal]
    end
    subgraph Parallel[Parallel]
        H[Input] --> I[Filter 1]
        H --> J[Filter 2]
        I --> K[Compensated mix]
        J --> K
    end
```

| Routing | Signal path |
|---|---|
| Filter 1 | Filter 1 only |
| Filter 2 | Filter 2 only |
| 1 > 2 | Filter 1 feeds Filter 2 in series |
| 2 > 1 | Filter 2 feeds Filter 1 in series |
| 1 + 2 | Both filters process the input in parallel and are gain-compensated before mixing |

The SWAP button exchanges both filters’ settings, including inactive Designer parameters, power, distortion and filter-specific sequencer assignments. Routing, global settings, MIDI Learn and host automation identities stay unchanged.

Use `2 > 1` to reverse serial processing without exchanging settings. Live DSP history stays with each engine. Both serial orders have the same small-signal response.

The response display shows the small-signal response of the selected architectures and applicable controls. Nonlinear saturation, high-level limiting and time-dependent behaviour cannot be represented by a single static curve. Comb Stereo Spread and Phaser Stereo are excluded from the centre-tuned mono display.

Modal Resonator displays active modes, decay and Body blend; Spectral Bank displays active bands and their weighting. The graph includes linear Designer settings and applicable DC protection, but excludes nonlinear drive, clipping, bias and saturation. Vactrol/LPG includes static Level and Bleed, not Rise, Fall or Memory.

### FILTER view

Each side controls one independent filter engine.

| Control | Function |
|---|---|
| Architecture | Selects the genuine DSP structure: Clean SVF, Ladder, Diode Ladder, Steiner-Parker, Vactrol/LPG, Korg-35/MS-20, OTA, Comb, Formant, Phaser, Modal Resonator, Sallen-Key or Spectral Bank |
| Type | Nine direct response-curve buttons select LPF, BPF, HPF, NOTCH, PEAK, LO SHELF, HI SHELF, BELL or TILT for standard architectures |
| Cutoff | For standard architectures, sets the principal or pivot frequency from 20 Hz to 20 kHz |
| Resonance | For standard architectures, emphasises the response around Cutoff and sets the Bell width/character |
| Slope | For LPF, BPF, HPF, NOTCH and PEAK, continuously changes the response from 6 to 48 dB/octave |
| Gain | For LO SHELF, HI SHELF, BELL and TILT, replaces Slope and sets -18 to +18 dB of boost/cut |
| Comb Mode | For Comb, selects Feedback, Feedforward or All-pass |
| Frequency | For Comb, sets the fundamental delay frequency from 20 Hz to 8 kHz |
| Feedback | For Comb, sets the amount and strength of the delayed branch |
| Damping | For Comb, darkens the delayed branch and shortens bright ringing |
| Vowel | For Formant, morphs continuously through A, E, I, O and U |
| Shift | For Formant, moves all three vocal bands together by plus or minus 24 semitones |
| Focus | For Formant, changes the three vocal bands from broad and gentle to sharp and prominent |
| Frequency | For Phaser, moves the complete phase-cancellation pattern from 20 Hz to 20 kHz |
| Feedback | For Phaser, sets positive or negative bounded feedback around the all-pass cascade |
| Depth | For Phaser, changes the internal dry/all-pass blend from transparent to deep notches |
| Frequency | For Modal Resonator, sets the fundamental mode from 20 Hz to 4 kHz |
| Decay | For Modal Resonator, sets the fundamental ringing time from 20 ms to 5 seconds |
| Body | For Modal Resonator, blends from the direct signal to the resonant body |
| Frequency | For Spectral Bank, sets the logarithmic centre of the complete band pattern from 40 Hz to 8 kHz |
| Span | For Spectral Bank, spreads the analysis bands across 0.5 to 6 octaves |
| Depth | For Spectral Bank, blends continuously from the direct signal to the weighted band bank |
| Drive | Sets the amount sent to the selected distortion model |
| Dist Type | Selects one of the 17 distortion models |
| Placement | PRE, INTERNAL and POST radio LEDs place distortion before, inside or after the filter |
| Amber LED | Powers the individual filter on or off; lit is on |

PEAK remains the selected architecture's resonant peak response. BELL is the separate parametric response with its own Gain control. The four EQ Types use a fixed 12 dB/two-pole architecture core so hidden Slope settings cannot silently alter their shape.

### Architectures

Use this overview to choose a starting point before exploring the detailed architecture descriptions and Designer controls below.

| Architecture | Character / suggested use |
|---|---|
| Clean SVF | General-purpose filtering and flexible resonance |
| Ladder | Cascaded nonlinear filtering |
| Diode Ladder | Sharper, aggressive diode colour |
| Steiner-Parker | Direct multimode resonance |
| Vactrol/LPG | Organic plucks and slow blooms |
| Korg-35/MS-20 | Aggressive resonant filtering |
| OTA | Transconductance-style nonlinear filtering |
| Comb | Pitched ringing and metallic colour |
| Formant | Morphing vowel sounds |
| Phaser | Moving phase cancellations |
| Modal Resonator | Tuned physical-body resonance |
| Sallen-Key | Active-cell filtering with adjustable character |
| Spectral Bank | Configurable multi-band spectral patterns |

Architecture chooses how the filter is actually calculated. Changing Architecture also changes the controls shown on the DESIGNER view.

#### Clean SVF

A topology-preserving state-variable core with continuously blended one-pole and cascaded-stage responses. It provides the widest general-purpose Designer set and an additional bounded feedback return.

#### Ladder

A nonlinear cascaded-pole filter with one to eight continuously blended poles. The 24 dB position uses four poles. Resonance is handled by a delay-free feedback solution rather than by relabelling the Clean SVF.

#### Diode Ladder

A diode-coupled cascade with one to eight continuously blended stages. Asymmetric diode thresholds and clipped feedback give it a sharper character than Ladder.

Stage saturation and feedback clipping are independent. The delay-free iterative feedback solution includes bounded output and 5 Hz DC protection; all eight stages remain live during architecture crossfades.

#### Steiner-Parker

A diode multimode state-variable core with continuous 6–48 dB/octave operation. Each two-pole cell produces low-pass, band-pass and high-pass outputs simultaneously, giving a direct multimode character.

Independent diode drive, feedback clipping and bias shape the nonlinear response, with 5 Hz DC protection.

#### Vactrol/LPG

A dynamic optocoupler-inspired filter and low-pass gate. It keeps the standard Type, Cutoff, Resonance and continuous 6–48 dB/octave Slope or EQ Gain workflow, but the effective Cutoff follows control movement with independently adjustable opening and closing times. This produces rounded plucks, slow blooms and organic asymmetric movement that a static filter cannot provide.

LPG Level couples low Cutoff settings to amplitude reduction, while Bleed sets how much signal remains when the gate is closed. Memory extends the closing response according to recent signal energy, and Warmth adds bounded optical-circuit colour. Set LPG Level to 0% for a dynamic filter without low-pass-gate attenuation.

#### Korg-35/MS-20

An aggressive nonlinear feedback architecture. Each cell uses two cascaded topology-preserving one-pole stages inside an iterated resonance solve. The first cell supplies the main resonance character; later cells provide continuous 12–48 dB/octave slopes, with a true one-pole path at 6 dB/octave.

Chip Drive and Feedback Clip independently colour the signal and resonance return. A 5 Hz DC blocker protects strongly biased settings.

#### OTA

A nonlinear cascade of one to eight transconductance-style cells with a damped bounded feedback return. The 24 dB position uses four cells.

#### Comb

A fractional-delay filter with three independent structures: Feedback creates resonant ringing, Feedforward creates non-recurring peaks and notches, and All-pass changes phase with nominally flat magnitude. Mode changes crossfade the live engines.

Frequency movement is perceptually smoothed. Magnitude-preserving fractional delay retains high-frequency detail. Separate feedback and audible branch curves keep the loop below unity while maintaining audible colour. At high Feedback and low Frequency, automatic low-cut protection restrains sub-bass accumulation and is included in the response display.

The Comb Architecture is a complete filter engine, separate from the short resonant Comb distortion model.

#### Formant

Three independent topology-preserving band-pass filters produce vocal resonances. Vowel morphs logarithmically through A, E, I, O and U. Shift moves the complete spectrum; Focus changes prominence and sharpness, while Designer Width adjusts bandwidth independently.

Formant has no standard Type selector. Its complete linear response is displayed.

#### Phaser

Twelve continuously running first-order all-pass stages blend between 2, 4, 6, 8, 10 and 12 stages. An automatic loop-gain guard restrains excess Stage Sat gain in the feedback return without reducing its audible colour.

There is no fixed internal LFO. Move or automate Frequency, or assign it to the sequencer for repeating sweeps. The response graph excludes Stage Saturation, Stereo and distortion.

#### Modal Resonator

Eight parallel two-pole resonators turn transients and sustained sounds into tuned physical-body colour. Bounded energy compensation keeps long rings audible, while a high-level guard restrains excessive sustained resonance.

Modes fade in continuously. Internal distortion processes each mode independently. There is no standard Type selector; the response graph follows the actual mode frequencies, radii, normalisation and Body blend.

#### Sallen-Key

Four continuously running active two-pole cells provide standard Type, Cutoff, Resonance and continuous 6–48 dB/octave Slope. A true one-pole path at 6 dB blends into the first cell at 12 dB, then through two, three and four cells at 24, 36 and 48 dB/octave. Designer controls shape the active cells themselves.

#### Spectral Bank

Eight parallel topology-preserving band-pass filters form a zero-latency time-domain analysis bank, not an FFT process. Bands fade in from the centre outward.

Unlike Formant’s vocal resonances, Spectral Bank creates configurable spectral patterns. Unlike Modal Resonator, it reshapes the current signal rather than generating long pitched ringing.

### DESIGNER view

Designer controls edit the selected Architecture’s character. The main controls remain architecture-specific (see [FILTER view](#filter-view)); Drive is available for every Architecture.

Designer headings use compact abbreviations; hovering over either the heading or knob shows the full parameter name and description in the information strip.

Designer controls with meaningful physical units show those units rather than an arbitrary percentage: Formant Spread in semitones per outer band, Phaser Spread in nominal octaves and Stereo in semitones per channel, Vactrol Rise (0.5–80 ms) and base Fall (5 ms–1.5 s before Memory), Korg-35 Feedback Tone (20 Hz–2 kHz), and Spectral Bank Width (Q 0.55–10), Pattern (0.5–4 nominal cycles across the full bank) and Shift (−180° to 180°).

Other controls retain their existing units or percentage scales where the setting represents an amount or morph.

#### Clean SVF Designer

| Control | Function |
|---|---|
| RS SHP | Changes how quickly the Resonance control builds from restrained to aggressive |
| RS LMT | Limits the maximum effective resonance |
| BS LOSS | Adds resonance-linked low-frequency thinning |
| CR SAT | Saturates the completed filter core; 0% is transparent |
| ASYM | Biases Core Sat toward one polarity for even-harmonic character; it requires Core Sat |
| POLES | Separates applicable cascaded stages; it is inactive at 12 dB/octave and below |
| FDBK | Returns the completed filter output through a bounded one-sample loop |
| FB LMT | Sets how tightly the Designer Feedback return is constrained; it requires Feedback |

#### Ladder Designer

| Control | Function |
|---|---|
| STG SAT | Changes the nonlinearity inside every active Ladder stage |
| FB Sat | Saturates the Ladder resonance return inside its delay-free solve |
| RS CMP | Restores level as Resonance rises |

#### Diode Ladder Designer

| Control | Function |
|---|---|
| DLD SAT | Adds nonlinear diode compression inside every ladder stage |
| FB CLIP | Clips and colours the resonance feedback path independently from stage saturation |
| Bias | Changes the positive and negative diode thresholds in opposite directions; 0% is symmetrical |
| STG TLT | Spreads the stage frequencies around Cutoff; opposite settings reverse the internal tilt |
| RES LS | Reduces available feedback progressively as Resonance rises |
| RS CMP | Restores level as Resonance rises |

#### Steiner-Parker Designer

| Control | Function |
|---|---|
| DIO DRV | Drives and colours every Steiner-Parker cell |
| FB CLIP | Clips the local resonance returns for sharper nonlinear peaks |
| Bias | Changes the positive and negative diode thresholds in opposite directions |
| POLES | Spreads the cascaded cell frequencies around Cutoff |
| RS CRV | Reshapes how quickly the Resonance knob reaches high-Q behaviour |
| RS CMP | Restores level progressively as Resonance rises |

#### Vactrol/LPG Designer

| Control | Function |
|---|---|
| Rise | Sets the virtual vactrol opening time from near-instant to a soft optical swell |
| Fall | Sets the closing time from tight plucks to long organic tails |
| MEM | Lengthens closing according to recent signal energy |
| LEVEL | Couples Cutoff to amplitude so the filter also behaves as a low-pass gate |
| WARM | Adds smooth bounded optical-circuit saturation |
| Bleed | Sets the residual signal level when the low-pass gate is closed |

#### Korg-35/MS-20 Designer

| Control | Function |
|---|---|
| CHIP DR | Drives every nonlinear two-pole cell from clean to strongly compressed |
| FB CLIP | Clips and hardens the resonance feedback return independently from Chip Drive |
| Bias | Shifts the nonlinear drive and feedback curves toward either polarity |
| FB TN | Removes progressively more low frequency from the feedback return for thinner, more cutting resonance |
| BS LOSS | Sets the amount of resonance-linked low-frequency thinning |
| RS CMP | Restores output level progressively as Resonance rises |

#### OTA Designer

| Control | Function |
|---|---|
| CELL DR | Changes the nonlinearity inside every active OTA cell |
| FB DMP | Low-pass damps and restrains the OTA resonance return |
| RS CMP | Restores level as Resonance rises |

#### Comb Designer

| Control | Function |
|---|---|
| FINE | Offsets the Comb frequency by plus or minus 100 cents |
| POLAR | Moves continuously between negative and positive delayed polarity; 0% removes the delayed branch |
| Stereo | Detunes the left and right delay frequencies in opposite directions by up to 100 cents |
| DISP | Adds all-pass phase dispersion inside the delayed branch |
| LP SAT | Saturates and compresses the delayed branch at higher levels |
| FB LMT | Sets the high-level ceiling used to restrain ringing |

#### Formant Designer

| Control | Function |
|---|---|
| F1 LVL | Sets the lowest vocal resonance from silent to twice its natural level |
| F2 LVL | Sets the middle resonance that carries much of the vowel identity |
| F3 LVL | Sets the highest resonance controlling presence and articulation |
| Width | Scales all three vowel bandwidths from 50% to 200% |
| SPREAD | Compresses or expands the outer formants around the middle band by up to half an octave |
| Tilt | Rebalances the formants continuously from low and throaty to high and bright |

#### Phaser Designer

| Control | Function |
|---|---|
| Stages | Continuously blends from 2 to 12 active all-pass stages; more stages create more notches |
| SPREAD | Expands the paired stage frequencies from a tight cluster to a broad six-octave pattern |
| Skew | Redistributes the stage frequencies around the centre without moving Frequency |
| FB DMP | Low-pass damps the Phaser feedback return |
| STG SAT | Strongly saturates every all-pass stage, producing cumulative colour and level interaction as Stages increases; the protected feedback return prevents runaway resonance |
| Stereo | Moves the left and right stage patterns in opposite directions by up to three quarters of an octave |

#### Modal Resonator Designer

| Control | Function |
|---|---|
| Modes | Continuously fades from one to eight active resonant modes |
| Ratio | Morphs the mode spacing from harmonic to irregular metallic ratios |
| INHARM | Compresses or stretches upper-mode ratios while retaining the fundamental |
| DCY TILT | Tilts the upper modes toward shorter or longer decay times |
| Damp | Progressively shortens high-mode ringing without shortening the fundamental |
| Excite | Tilts the modal energy from darker lower modes to brighter upper modes |

#### Sallen-Key Designer

| Control | Function |
|---|---|
| Q CRV | Reshapes how the Resonance knob builds active-cell Q |
| CELL GN | Raises the active-cell positive-feedback character and available Q |
| STG CPL | Distributes resonance from the first cell into the later cells |
| CMP VAR | Spreads the cell frequencies in either direction to model component-ratio variation |
| Op Sat | Adds bounded op-amp-style saturation after every active cell |
| HF DMP | Reduces later-cell Q and gently lowers their frequency to soften bright buildup |

#### Spectral Bank Designer

| Control | Function |
|---|---|
| Bands | Continuously fades from two to eight active analysis bands, adding them from the centre outward |
| Width | Changes every band's Q from broad overlapping colour to narrow spectral peaks |
| PTRN | Sets how many weighting peaks and troughs repeat across the active bands |
| Shift | Rotates the spectral pattern across the bank without moving the band frequencies |
| CONTRST | Changes the weighting from an even bank to strongly separated peaks and troughs |
| Tilt | Rebalances the bank continuously from darker low bands to brighter high bands |

### Filter Models

A Model is an editable configuration of one Architecture and its supported Designer controls. It is not another filter Type and it does not change Type, Cutoff, Resonance, Slope, Gain, Drive, routing, sequencer settings or the other filter.

Factory Models cover all 13 architectures. Spectral Bank includes Flat Bank, Spectral Peaks, Odd-Even Bank, Shifted Glass and Dark Bank. After recalling a Model, editing any included Designer control changes its name to `CUSTOM` without undoing the recalled values.

Use the `...` button beside either Model selector to:

- save that filter's current Architecture and Designer settings as a User Model;
- refresh the shared User Model list; or
- open the portable Models folder.

A User Model saved from Filter 1 can be recalled by Filter 2 and vice versa. User Models use `.duskmodel`; full-plugin presets use `.duskpreset`.

### Distortion

Each filter has an independent distortion model, Drive amount and Placement. Available models are:

`Amp`, `Asym`, `Bumpy`, `Comb`, `Crackle`, `Fresh`, `Fuzz`, `Hard Clip`, `Lightning`, `Pixelated`, `Razor`, `Rectify`, `Samurai`, `Saturation`, `Soft Clip`, `Stressed` and `Tube`.

The list is naturally sorted; each visible name remains mapped to its own DSP algorithm.

| Placement | Function |
|---|---|
| Pre | Distorts the signal before it enters the filter core |
| Internal | Distorts an architecture-specific feedback return inside the filter |
| Post | Distorts the completed filter output |

Internal behaves according to the selected Architecture:

- Clean SVF shapes the bounded Designer Feedback return, so it requires the Clean SVF `Feedback` control to be above 0%.
- Ladder shapes the stored resonance feedback component before the protected delay-free solve, so it requires `Resonance`.
- Diode Ladder shapes the stored resonance feedback component before its clipped delay-free solve, with a dedicated state bank isolated from the ordinary Ladder.
- Steiner-Parker shapes its first cell's clipped local resonance return using a dedicated state bank.
- Vactrol/LPG shapes the completed dynamic filter before LPG level coupling, using its own dedicated state bank.
- Korg-35/MS-20 shapes the completed nonlinear cell cascade using its own dedicated state bank.
- OTA shapes the damped bounded resonance return before it is subtracted from the input, so it requires `Resonance`.
- Comb shapes each Mode's delayed branch before its loop saturation, limiting and output/write calculation. Its three Modes keep separate internal distortion memory.
- Formant shapes each of its three vocal bands independently before their level, Tilt and final summing stages. Every band keeps separate internal distortion memory.
- Phaser shapes the selected all-pass output inside its bounded feedback return. The direct phase-cancellation path remains separate, and the Phaser has its own distortion-state memory.
- Modal Resonator shapes each of its eight resonant modes separately before their weighted sum. Every mode has independent distortion-state memory.
- Sallen-Key shapes the completed active-cell cascade using its own isolated internal distortion-state bank.
- Spectral Bank shapes the completed weighted analysis bank using its own isolated internal distortion-state bank.

The external Pre/Post path and each Architecture's Internal path use separate state memory. Stateful models such as Comb therefore cannot carry external-placement history into an Architecture's feedback path, or internal history from one Architecture into another.

### Sequencer

Press the text on `SEQ` to show or hide the sequencer. Its green master LED enables or disables modulation without opening the panel. SEQ 1, SEQ 2 and SEQ 3 each have 32 steps and 16 target slots; the radio selects which bank to edit, while its own green LED controls whether that bank plays. The master and SEQ 1 start on; SEQ 2 and SEQ 3 start off. All three begin with a Sine pattern. HOST SYNC uses an orange LED.

#### Creating a pattern

- Draw steps by clicking or dragging vertically, or scroll to adjust them. The help strip shows the step number and value. Hold Shift for one-fifth adjustment; Shift-drag edits one step relative to its current value. Scroll up raises the bar and down lowers it in every polarity mode.
- Use WAVEFORM to replace the grid with a generated shape, or USER to recall a saved `.duskseq` pattern.
- Set Start and End to restrict the active range; enable the circular chain-link button to move that range without changing its length.
- **Direction Mode:** Env Played, Env Step, Normal (default), Played and Step, independently per bank.
  - Normal uses the existing host/free-running timing; Normal + Once retains MIDI-triggered one-shot playback.
  - Played restarts the selected direction on the first MIDI note of a phrase and runs until all held keys are released. Step starts at the first position in that direction, advances once per new phrase and holds its value between phrases (including note-off). Chords and overlapping/legato notes count as a single phrase; release all keys to rearm.
  - Env Played/Env Step do the same using the enabled ENV follower (INT or EXT). Trigger at 50%, rearm/release at 45% to prevent chatter. The shared follower's edge summary is consumed by the next audio block to avoid a feedback dependency when ENV controls are sequenced.
  - Forward, Reverse, Bounce, Random and Once remain available in all five modes. Step + Once stops advancing at the last step; switching modes/direction or disabling the clock resets the stepped traversal. Step modes hold the exact shaped step value; existing effect ramps still smooth the output. Gate Short/Long pulse lengths follow RATE; in triggered continuous modes HOST SYNC supplies tempo rather than locking position to host PPQ.
- Enable Host Sync for tempo-locked rates, or disable it for the free/played behaviour.
- SQ ATT and SQ REL smooth rising and falling modulation changes. With both at zero (or in Step/Env Step mode), assigned targets at nonzero depth bypass the additional generic parameter ramps for hard steps; intrinsic filter/engine transitions remain intact.
- **DEPTH:** -100% contracts steps to neutral, 0% restores the original curve and 100% expands them to full magnitude. Bipolar steps retain their sign (neutral steps expand positive). OFFSET shifts the transformed pattern without changing stored steps.
- Cycle the polarity LED through Unipolar +, Bipolar and Unipolar - to choose how modulation moves its targets.
- Set the three step colours with the Sequencer 1, Sequencer 2 and Sequencer 3 entries in the Theme Editor. Disabled modulation banks dim their grids and controls.

#### Assigning targets

Drag a parameter label marked `::`, either filter power LED or the main Power button onto one of the selected bank's 16 target slots. The main Power target is named Bypass; its sequenced response follows the visible Power LED (at or beyond ±50% enables processing), without reversing the internal host Bypass parameter. The left knob sets individual modulation Depth; the right knob sets Phase from 0 to 360 degrees (360 is equivalent to 0). Their indicators use the Right gradient top / colour bar colour, and the LED enables or disables that assignment. Switches and radio/choice targets respond to the visible step magnitude in Unipolar +, Unipolar - and Bipolar; at full target depth, values at or beyond ±50% turn binary switches on. The sequencer DEPTH shape is applied before this threshold. Each parameter or shared filter knob position can belong to only one slot across all banks. When dragging an assigned target into another bank, Keep leaves it in place; Move transfers its Depth, Phase and enabled state. `ANIMATE` displays the resulting control movement without replacing stored parameter values.

#### Envelope follower (ENV)

ENV uses the existing step-grid area, without enlarging the interface. The ENV radio changes the view only; its separate green LED enables processing. All three sequencers and Gate can continue running while ENV is displayed or the lower panel is closed. Select a sequencer bank to edit its own targets, and click ENV again to return to the step grid. The selected ENV/SEQ view, selected bank and expanded/collapsed panel are remembered independently by each plugin instance, including after closing and reopening the interface or restoring a saved DAW project. Sound presets do not change this view.

- **INT / EXT:** Detect Dusk's main input or an optional mono/stereo sidechain input routed by the host. External audio is never mixed into Dusk's output. With no external bus enabled, ENV does not modulate its targets.
- **SENS:** Detector gain, -24 to +24 dB.
- **ATT / REL:** Envelope time constants, 1–500 ms and 1–2000 ms, respectively.
- **HP / LP:** Detection-only high/low-pass filters; HP at 20 Hz and LP at 20 kHz bypass their respective filters.
- **DEPTH:** Bipolar overall modulation strength. The 16 ENV TARGETS have independent bipolar Depth knobs, with 0% centre detents; negative depth moves continuous controls toward their lower endpoint, positive toward their upper endpoint as the envelope rises. Negative global and target depths together reverse twice.
- The bordered ENV section contains Gate-sized controls and a taller read-only scrolling graph. The graph shows the detected level and resulting smoothed envelope in independent theme colours (Envelope detector input and Envelope follower / targets). No drawing is required.
- Drag effect knob headers or power buttons to ENV TARGETS. ENV controls and its power/source buttons can be dragged to the selected sequencer's TARGETS. ENV cannot target itself, sequencer timing, or Gate, avoiding modulation feedback. One ENV slot per physical Dusk knob position; sequencer ownership is independent, with ENV applied after sequencer modulation. At adequate bipolar target/global depth (absolute combined depth ≥50%), power targets follow the 50% envelope threshold; negative depth inverts that response.
- ENV modulation uses the current block's smoothed detector level and the existing effect ramps. ANIMATE displays effective values without overwriting stored settings. ENV settings, slots and depths are recalled in presets and DAW state; MIDI Learn remains per-instance. Older presets default ENV to off.

#### Gate steps

The single shared Gate pattern uses SEQ 1 timing and operates even with all modulation banks or the master SEQ off. Each step can be Off, Short, Long or Rest. SHORT and LONG set the open duration; GT ATT and GT REL set independent 0–100 ms opening and closing times (Init 2 ms); zero gives an instantaneous edge, while nonzero times use the two-stage envelope. Gate Mode selects OFF, INPUT (effect input), EFFECT (processed wet signal) or OUTPUT (combined output). Changing routes returns the previous one to unity using GT ATT (instantly at zero). Gate cells use the Sequencer 1 colour and dim when Gate is off.

User sequences are stored as `.duskseq` files in the portable Sequences folder.

### Presets and global controls

- Open the preset browser with the list button. Dusk creates `Presets/Default/INIT.duskpreset` when absent and never overwrites an existing INIT; loading it restores the factory sound settings and 50% THEME position. Older presets with missing controls use factory values; saving writes a complete current-format preset.
- Use Save to update the current preset or Save As to create a new `.duskpreset`. Dusk asks for explicit confirmation before either action overwrites an existing file.
- Use the arrow buttons, keyboard Left/Right keys or mouse wheel over the preset name to step through presets.
- Right-click a preset in the browser list for Copy, Paste and Delete. Delete asks for confirmation and moves the preset to the Windows Recycle Bin rather than permanently removing it.
- MIX LOCK keeps the current MIX value when another preset is loaded. Main and browser MIX use the signed dry/wet scale (-100% dry, 0% balanced, 100% wet), without changing stored values. Hold Shift before dragging or scrolling a rotary or target-depth knob for finer adjustment. Bipolar knobs have a small zero-centre detent; unipolar knobs have no endpoint catch. Non-linear rotary travel is smooth through the full range, retaining the original endpoints, midpoint, legal increments and host automation mapping.
- The global Power LED bypasses or enables Dusk processing.
- Middle-click a knob to restore its factory Init value. Left-button double-click restores the value saved in the current preset; double-clicks with other mouse buttons are ignored.
- **MIDI Learn:** Click the MIDI socket, select an outlined control and move a MIDI CC controller. Right-click to clear an assignment. WAVEFORM selects generated shapes; USER selects saved sequences. Phase, Depth and Gate envelope controls can also be learned. Bank-specific actions belong to their respective banks; Gate actions are shared.
- **MIDI nudges:** Learn either STEPS or GATE arrow pair using absolute 0–127 MIDI CC. Each signed position change rotates the corresponding 32-cell pattern by the same number of cells.
- **MIDI storage:** Assignments work with the editor closed and are saved only in the individual DAW instance, never in effect presets or global settings. New instances and older projects without a saved map start unassigned; the former `MidiLearn.ini` is ignored.
- THEME fades from `Resources/background.png` at 0% to Dusk's six-colour sunset gradient at 100%. If the PNG is absent, `Resources/background.jpg` is used; without valid artwork, the gradient remains visible. The separate colour bar uses Right gradient top at every knob position and can be hidden in the Theme Editor.
- **Theme Editor:** Click the gear to edit component, panel, menu, sequencer and sunset colours live. Right gradient top / colour bar includes a Hide Bar checkbox. Click a colour preview to enter an RGB hex code. Load lists `.xml` themes and subfolders; Save, Save As and Set as Default store colours, Hide Bar and THEME position together. Loading a theme restores them. A DAW project also remembers the selected theme file, Hide Bar and THEME position for this instance; effect presets store THEME position but do not change theme selection or Hide Bar. Older themes without a saved position leave the current knob unchanged.
- Drag the resize handle to scale this plugin instance from 75% to 300%, or click the Dusk logo and choose a fixed 25% step in the GUI Zoom menu. Use `Set as Default` when the current size should become the starting zoom for new instances; ordinary resizing does not change that global default.
- The randomise button changes supported filter and Designer controls within bounded ranges while leaving Architecture, routing, filter power, Placement, MIX, global Power and sequencer state unchanged.

### Portable files

Dusk keeps its user data beside `Dusk.vst3`:

```text
Dusk_Data/
├── Settings/
│   ├── Settings.ini
│   └── Theme.xml
├── Themes/
│   └── *.xml (including subfolders)
├── Presets/
│   ├── Default/INIT.duskpreset
│   └── *.duskpreset
├── Sequences/
│   └── *.duskseq
└── Models/
    └── *.duskmodel
```

Back up this folder with the plugin to preserve all user content and interface settings. MIDI Learn mappings are stored in the DAW project, not in this folder.

## Build

### Building from source

Place the project at `_Projects\Dusk` beside `_Projects\_Tools`, then double-click `- Build.bat`.

The supplied build script expects:

- CMake at `_Projects\_Tools\cmake\_4.5.1\bin\cmake.exe`;
- JUCE 9.0.4 at `_Projects\_Tools\JUCE\_9.0.4`; and
- Visual Studio Community 2026 with the x64 C++ toolchain.

The script closes `PolyHostInterface.exe` before compiling, so save any work open in PHI first. It configures and builds the Release VST3, validates the output as Windows x64 and writes `dist\Dusk.vst3`. It does not install the plugin automatically.

If the build fails, read or supply the generated `Results.log`; it contains the complete configuration and compiler output.

### Project identity

| Field | Value |
|---|---|
| Manufacturer | `sl23` |
| Manufacturer code | `sl23` |
| Plugin code | `dsk1` |
| Bundle ID | `com.sl23.dusk` |
| VST3 category | `Fx Filter` |

## Testing

After building, load `dist/Dusk.vst3` in a Windows x64 VST3 host and check the following:

- [ ] Test both filters independently, both serial orders and parallel routing. Check SWAP exchanges filter settings and filter-specific sequencer assignments without changing routing.
- [ ] Exercise all 13 architectures and their contextual FILTER and DESIGNER controls. Check all nine standard response types, continuous slope and EQ gain where applicable.
- [ ] Compare the response graph with low-level audio measurements; remember that nonlinear and time-dependent behaviour is not fully represented by the static curve.
- [ ] Test all 17 distortion models in PRE, INTERNAL and POST placements, including the feedback requirements described above.
- [ ] Save and recall User Models on both filters; verify unrelated filter settings remain unchanged.
- [ ] Test ENV with INT, an empty external bus, mono/stereo external signals, simultaneous sequencer/Gate modulation, preset recall, target resets and graph appearance at every zoom.
- [ ] Test all three 32-step sequencers and their 16 target slots, exclusive target moves, Phase, timing, polarity, ONCE retriggering, independent Gate routes and Gate Attack/Release.
- [ ] Save and reload presets and sequences; verify MIX LOCK, control resets and portable storage.
- [ ] Learn MIDI CCs, close the editor, and verify control operation. Save and reopen the DAW project and confirm mappings remain instance-specific.
- [ ] Check theme editing, Hide Bar and THEME position after theme loading, preset recall and a PHI project restart. Check zoom, resizing, context help and control-label visibility across supported sizes.
- [ ] Listen for unwanted clicks, instability or excessive CPU use when automating controls and switching architectures.

These are recommended validation steps, not a report of completed tests. If compilation fails, inspect `Results.log`.

Release history and implementation changes are documented in [Changelog.md](Changelog.md).
