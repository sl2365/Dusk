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

Dusk is a dual creative-filter VST3 by Dead Channel Audio. Each filter combines standard response controls with a selectable DSP architecture, editable architecture-specific Designer settings, its own distortion stage and sequencer modulation.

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
4. For standard architectures, select one of the nine response-curve icons, then set Cutoff and Resonance. LPF, BPF, HPF, Notch and Peak use the continuous 6–48 dB/octave Slope; LO SHELF, HI SHELF, Bell and Tilt replace Slope with a -18 to +18 dB Gain control. Comb uses Frequency, Feedback and Damping; Formant uses Vowel, Shift and Focus; Phaser uses Frequency, Feedback and Depth; Modal Resonator uses Frequency, Decay and Body; Spectral Bank uses Frequency, Span and Depth.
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

The two-arrow SWAP button exchanges all Filter 1 and Filter 2 settings, including inactive Designer parameters, filter power and distortion, and moves filter-specific sequencer assignments to the corresponding opposite filter. Routing, global settings, MIDI Learn and host automation parameter identities stay unchanged. Use `2 > 1` to reverse serial processing without exchanging any settings. Live DSP history remains with each engine; the response graph represents the small-signal response, for which both serial orders are equivalent.

The response display follows the selected architectures and their applicable FILTER and DESIGNER controls. It shows the exact small-signal filter response; nonlinear saturation, high-level limiting and selectable distortion cannot be represented by one fixed level-independent curve. Comb Stereo Spread and Phaser Stereo are excluded because the compact display represents the centre-tuned mono response. Modal Resonator shows every active mode, its decay envelope and the Body blend. Spectral Bank shows every active analysis band with its Width, Pattern, Shift, Contrast and Tilt weighting. Sallen-Key includes Q Curve, Cell Gain, Stage Coupling, Component Variation and HF Damping; Op Sat is nonlinear and therefore excluded. Diode Ladder includes Stage Tilt, Resonance Loss, Resonance Compensation and its 5 Hz DC protection. Steiner-Parker includes Pole Spread, Resonance Curve, Resonance Compensation and DC protection. Their diode drive, feedback clipping and Bias controls are nonlinear and are excluded from the level-independent curve. Vactrol/LPG includes its static LPG Level and Bleed attenuation; the time-dependent Rise, Fall and Memory controls and nonlinear Warmth are not representable by a static curve. Korg-35/MS-20 includes Feedback Tone, Bass Loss and Resonance Compensation; Chip Drive, Feedback Clip and Bias are nonlinear and are excluded.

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

A separate diode-coupled cascade with one to eight continuously blended stages. It keeps the familiar Type, Cutoff, Resonance and Slope workflow, but its stage nonlinearity, asymmetric diode thresholds and clipped feedback solve produce a sharper and more aggressive character than the existing Ladder.

Diode Sat controls nonlinear compression inside every stage. Feedback Clip shapes the resonance return separately, while Bias offsets the positive and negative diode thresholds without leaving a permanent DC offset. Stage Tilt spreads the eight internal stage frequencies around Cutoff. Resonance Loss progressively reduces available feedback as Resonance rises, and Resonance Compensation restores level independently. The engine uses a delay-free iterative feedback solution, bounded output and a gentle 5 Hz DC blocker; all eight stage states remain live during Architecture crossfades.

#### Steiner-Parker

A diode multimode state-variable core with continuously blended 6–48 dB/octave operation. Unlike the cascaded Ladder structures, each two-pole cell produces low-pass, band-pass and high-pass outputs simultaneously before the selected Type is formed, giving it a sharper and more direct multimode character.

Diode Drive colours each cell, Feedback Clip constrains and hardens the local resonance return, and Bias shifts the positive and negative diode thresholds in opposite directions. Pole Spread separates the cell frequencies, Resonance Curve changes where high-Q behaviour arrives across the Resonance knob, and Resonance Compensation restores level as resonance rises. Nonlinear controls retain independent state and a 5 Hz DC blocker protects strongly biased settings.

#### Vactrol/LPG

A dynamic optocoupler-inspired filter and low-pass gate. It keeps the standard Type, Cutoff, Resonance and continuous 6–48 dB/octave Slope or EQ Gain workflow, but the effective Cutoff follows control movement with independently adjustable opening and closing times. This produces rounded plucks, slow blooms and organic asymmetric movement that a static filter cannot provide.

LPG Level couples low Cutoff settings to amplitude reduction, while Bleed sets how much signal remains when the gate is closed. Memory extends the closing response according to recent signal energy, and Warmth adds bounded optical-circuit colour. Set LPG Level to 0% for a dynamic filter without low-pass-gate attenuation.

#### Korg-35/MS-20

A nonlinear two-pole feedback architecture inspired by the aggressive Korg-35/MS-20 family. Each cell uses two cascaded topology-preserving one-pole stages inside an iterated resonance solve rather than reusing the SVF or Ladder engines. The first cell carries the main resonance character; later cells remain active for continuous 12–48 dB/octave slopes, with a true one-pole path at 6 dB/octave.

Chip Drive colours the signal inside every cell, while Feedback Clip independently hardens the resonance return. Bias moves both nonlinear curves toward either polarity and a 5 Hz DC blocker protects strongly asymmetric settings. Feedback Tone progressively removes low frequency from the resonance path, Bass Loss controls resonance-linked low-end thinning and Resonance Compensation restores output level independently.

#### OTA

A nonlinear cascade of one to eight transconductance-style cells with a damped bounded feedback return. The 24 dB position uses four cells.

#### Comb

A fractional-delay filter with three independently running structures. Feedback recirculates the delayed branch for resonant ringing, Feedforward creates a non-recurring notch/peak pattern, and All-pass changes phase while retaining a nominally flat linear magnitude response. Changing Mode crossfades the live engines instead of interpolating incompatible coefficients or clearing their state.

Frequency movement uses perceptual smoothing so long, low-frequency delay times do not jump abruptly while the control is moved or automated. The 20 Hz–8 kHz range keeps meaningful repeated teeth available throughout the knob instead of spending its upper section above the useful audible Comb range. A magnitude-preserving fractional-delay stage retains much more of the delayed branch at high frequencies than linear interpolation.

Feedback and audible delayed-branch level use separate curves: the recirculating loop remains safely below unity while the output branch is strong enough to make low and moderate Feedback positions clearly audible. Damping uses a gentler shaped range, retaining substantially more brightness at ordinary settings while still becoming dark at its upper extreme. At very high Feedback and low Frequency, a gentle internal low-cut progressively restrains sub-bass accumulation while leaving the main pitched and metallic Comb character intact. This protection is included in the response display and requires no extra control.

The Comb Architecture and the `Comb` distortion model are separate. The Architecture is a complete filter engine with Frequency, Feedback, Damping and dedicated Designer controls; the distortion model is a short resonant colour available in the Dist Type list.

#### Formant

A three-band vocal resonator built from independent topology-preserving band-pass filters. Vowel morphs logarithmically through A, E, I, O and U rather than switching between fixed snapshots, so the intermediate positions remain usable sounds. Shift moves the complete vocal spectrum without changing its internal proportions, while Focus changes the prominence and sharpness of all three bands. Designer Width changes their bandwidth separately without changing peak emphasis.

Formant has no standard LPF/BPF/HPF Type because its three simultaneous vocal bands are the architecture. Its complete linear response, including every Designer level, Width, Spread and Tilt setting, is shown in the permanent response display.

#### Phaser

A cascade of twelve continuously running first-order all-pass stages. The Stages control blends between the outputs of 2, 4, 6, 8, 10 and 12 stages instead of clearing state or abruptly switching DSP. Frequency moves the complete stage pattern, positive or negative Feedback reshapes the notches, and Depth controls the internal cancellation blend. Stage Sat's cumulative gain remains in the audible output, while an automatic loop-gain guard removes only that excess gain from the feedback return when it would cross the stable margin. This prevents a sustained squeal without flattening Stages or Stage Sat.

Phaser has no fixed internal LFO. Move or automate Frequency directly, or assign it to Dusk's sequencer for rhythmic and continuously repeating sweeps. The permanent response display includes Frequency, Feedback, Depth, Stages, Spread, Skew and feedback Damping. Stage Saturation, Stereo and selectable distortion are intentionally excluded from the mono small-signal curve.

#### Modal Resonator

An eight-mode parallel resonator bank that turns transients, drums and sustained material into tuned physical-body colour. Frequency sets the fundamental, Decay controls its ringing time, and Body blends the direct signal with the resonant bank. Each mode uses a stable two-pole resonator with bounded energy compensation, keeping long rings audible instead of making high-Decay settings disappear. A smooth high-level guard restrains pathological sustained resonance without changing ordinary small-signal behaviour.

Modes fades the resonances in continuously instead of switching them abruptly. Ratio morphs from a harmonic series toward irregular metallic ratios, while Inharm changes how strongly the upper ratios compress or stretch. Decay Tilt can lengthen or shorten the upper modes; Damping progressively shortens high-mode ringing without shortening the fundamental; Excite tilts the energy from dark lower modes to bright upper modes.

Modal Resonator has no standard LPF/BPF/HPF Type because its bank of pitched modes is the architecture. Internal distortion processes every mode separately with independent state. The permanent response display uses the same frequencies, radii, normalisation and Body blend as the audio path.

#### Sallen-Key

A cascade of four continuously running active two-pole cells. It uses the standard Type, Cutoff, Resonance and continuous 6–48 dB/octave Slope controls, while the Designer changes the response of the active cells themselves. At 6 dB the output starts from a true one-pole path, blends into the first two-pole cell by 12 dB, then moves continuously through two, three and four cells at 24, 36 and 48 dB/octave.

Q Curve changes how the Resonance knob reaches the available cell Q. Cell Gain increases the active positive-feedback character and maximum Q. Stage Coupling determines how strongly later cells share that resonance, while Component Variation spreads the cells around Cutoff using a repeatable component-tolerance pattern. Op Sat adds bounded nonlinear colour after each cell without clearing its state. HF Damping progressively restrains and darkens the later cells.

#### Spectral Bank

An eight-band parallel analysis bank built from topology-preserving band-pass filters. It is a zero-latency time-domain architecture rather than an FFT process, so it adds neither transform latency nor fixed processing blocks. Frequency positions the centre of the complete pattern, Span controls its octave range and Depth blends the weighted bank with the direct signal.

Bands fades filters in from the centre outward instead of switching them abruptly. Width controls their Q, Pattern changes the repeated spectral weighting, Shift rotates that weighting across the bank, Contrast moves from a flat bank toward pronounced peaks and troughs, and Tilt rebalances low against high bands. Unlike Formant's three vocal resonances, Spectral Bank produces a configurable multi-band pattern; unlike Modal Resonator, its filters analyse and reshape the current signal rather than generating long pitched ringing.

### DESIGNER view

Designer controls edit the character of the selected Architecture. Clean SVF, Ladder, Diode Ladder, Steiner-Parker, Vactrol/LPG, Korg-35/MS-20, OTA and Sallen-Key keep the standard Type, Cutoff and Resonance controls on FILTER, plus Slope or Gain according to Type. Comb provides Mode, Frequency, Feedback and Damping; Formant provides Vowel, Shift and Focus; Phaser provides Frequency, Feedback and Depth; Modal Resonator provides Frequency, Decay and Body; Spectral Bank provides Frequency, Span and Depth. Drive remains available for every Architecture.

Designer headings use compact abbreviations; hovering over either the heading or knob shows the full parameter name and description in the information strip. Designer controls with meaningful physical units show those units rather than an arbitrary percentage: Formant Spread in semitones per outer band, Phaser Spread in nominal octaves and Stereo in semitones per channel, Vactrol Rise (0.5–80 ms) and base Fall (5 ms–1.5 s before Memory), Korg-35 Feedback Tone (20 Hz–2 kHz), and Spectral Bank Width (Q 0.55–10), Pattern (0.5–4 nominal cycles across the full bank) and Shift (−180° to 180°). Other controls retain their existing units or percentage scales where the setting represents an amount or morph.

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

Factory Models provide starting points for Clean SVF, Ladder, Diode Ladder, Steiner-Parker, Vactrol/LPG, Korg-35/MS-20, OTA, Comb, Formant, Phaser, Modal Resonator, Sallen-Key and Spectral Bank. Spectral Bank includes Flat Bank, Spectral Peaks, Odd-Even Bank, Shifted Glass and Dark Bank. The selector uses two columns so every factory group remains visible without growing beyond the screen. After recalling one, move any included Designer control to customise it; the Model display then changes to `CUSTOM` without undoing the recalled values.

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

Press the text on `SEQ` to show or hide the 32-step parameter sequencer. Click its green LED to enable or disable modulation without opening the sequencer; it mirrors the panel ON LED. HOST SYNC uses an orange LED.

#### Creating a pattern

- Click or drag vertically across the step grid to set values, or scroll over a step to adjust it. The information strip retains the original help and shows the hovered or edited step number and value. Hold Shift before dragging or scrolling for one-fifth normal adjustment; Shift-drag edits one step relative to its current value. Scroll up moves the visible bar edge up and scroll down moves it down in all three polarity modes.
- Use WAVEFORM to replace the grid with a generated shape, or USER to recall a saved `.duskseq` pattern.
- Set Start and End to restrict the active range; enable the link button to move that range without changing its length.
- Choose Bounce, Loop, Once, Played, Random or Reverse. ONCE starts at the selected Start step on each MIDI note-on, plays to End once, then stops modulation and opens Gate until another note-on. HOST SYNC uses the host tempo in ONCE without locking its position to the host timeline.
- Enable Host Sync for tempo-locked rates, or disable it for the free/played behaviour.
- Attack and Release smooth rising and falling changes.
- DEPTH moves all steps towards neutral at negative settings or full magnitude at positive settings, without changing the stored pattern. At 0%, DEPTH restores the original curve; at -100%, all steps are neutral, and at 100%, all steps reach full magnitude before OFFSET. Bipolar steps retain their sign (neutral steps move positive). OFFSET moves the transformed pattern vertically. Both are small bipolar knobs with centre-origin indicators and a `0%` centre readout. Nonzero values show one decimal place.
- Cycle the polarity LED through Unipolar +, Bipolar and Unipolar - to choose how modulation moves its targets.
- HUE, SAT and LUM set the step colour. Click the padlock beside LUM to save those values as the default and protect them from effect presets. A yellow lock is active; moving any colour control away from the saved values turns it grey, and returning to the saved values relights it.

#### Assigning targets

Drag a parameter label marked `::` onto one of the 16 target slots. The target's small knob sets its individual modulation Depth, using the same indigo accent as the Theme colour bar, and its LED enables or disables that assignment. `ANIMATE` displays the resulting control movement without replacing stored parameter values.

#### Gate steps

Each step can be Off, Short, Long or Rest. SHORT and LONG set the open duration. Gate can act on Input, Effect, Output or be switched Off independently of parameter modulation.

User sequences are stored as `.duskseq` files in the portable Sequences folder.

### Presets and global controls

- Open the preset browser with the list button.
- Use Save to update the current preset or Save As to create a new `.duskpreset`. Dusk asks for explicit confirmation before either action overwrites an existing file.
- Use the arrow buttons, keyboard Left/Right keys or mouse wheel over the preset name to step through presets.
- Right-click a preset in the browser list for Copy, Paste and Delete. Delete asks for confirmation and moves the preset to the Windows Recycle Bin rather than permanently removing it.
- MIX LOCK keeps the current MIX value when another preset is loaded. Main and browser MIX use the signed dry/wet scale (-100% dry, 0% balanced, 100% wet), without changing stored values. Hold Shift before dragging or scrolling a rotary or target-depth knob for finer adjustment.
- The global Power LED bypasses or enables Dusk processing.
- Middle-click a knob to restore its factory Init value. Left-button double-click restores the value saved in the current preset; double-clicks with other mouse buttons are ignored.
- Press the MIDI socket button to enter MIDI Learn. Click an outlined control, WAVEFORM, USER, or either STEPS/GATE nudge arrow pair, then move a MIDI CC controller to assign it. Assigned CC numbers appear at the bottom-centre of their controls; right-click an outlined control to clear its assignment. WAVEFORM spans all generated shapes and USER spans the currently available saved sequences. HUE, SAT and LUM remain automation controls but are intentionally excluded from MIDI Learn. The nudge actions use absolute 0–127 MIDI: every signed controller-position change rotates the corresponding 32-cell pattern by the same number of cells. MIDI mappings are saved in each plug-in instance in its DAW project, never globally or in effect presets, and continue working while the editor is closed. New instances and older projects without a saved map start unassigned; the former global MidiLearn.ini is ignored. The cursor stays an arrow outside eligible outlined controls and becomes a pointing hand inside the actual target or assigned CC badge.
- THEME fades the continuous indigo, violet, pink and orange sunset surround toward neutral charcoal. The Filter and Sequencer remain separate panels while sharing one unbroken vertical colour progression. Dusk does not use background artwork, so the upper indigo strip remains fully opaque throughout the Theme range while the panel colouring continues to follow THEME.
- Click the gear beside THEME to open the floating Theme Editor. It scales with GUI Zoom and changes Dusk's component, panel, menu, sequencer and sunset colours live. Click the colour preview to type or paste an RGB hex code. Load lists `.xml` themes in `Themes`, including folders as submenus. Save confirms writing the loaded theme; Save As creates a new file. Set as Default saves colours for new instances. Component themes are separate from effect presets and DAW instance state.
- Drag the resize handle to scale this plugin instance from 75% to 300%, or click the Dusk logo and choose a fixed 25% step in the GUI Zoom menu. Use `Set as Default` when the current size should become the starting zoom for new instances; ordinary resizing does not change that global default.
- The randomise button changes supported filter and Designer controls within bounded ranges while leaving Architecture, routing, filter power, Placement, MIX, global Power and sequencer state unchanged.

### Portable files

Dusk keeps its user data beside `Dusk.vst3`:

```text
Dusk_Data/
├── Settings/
│   ├── Settings.ini
│   ├── SequencerColour.xml
│   └── Theme.xml
├── Themes/
│   └── *.xml (including subfolders)
├── Presets/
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
- [ ] Test the 32-step sequencer, all 16 target slots, timing, polarity, ONCE retriggering and all Gate routes.
- [ ] Save and reload presets and sequences; verify MIX LOCK, control resets and portable storage.
- [ ] Learn MIDI CCs, close the editor, and verify control operation. Save and reopen the DAW project and confirm mappings remain instance-specific.
- [ ] Check theme editing, zoom, resizing, context help and control-label visibility across supported sizes.
- [ ] Listen for unwanted clicks, instability or excessive CPU use when automating controls and switching architectures.

These are recommended validation steps, not a report of completed tests. If compilation fails, inspect `Results.log`.

Release history and implementation changes are documented in [Changelog.md](Changelog.md).
