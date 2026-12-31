#include "PluginEditor.h"
#include "ThemeBackdrop.h"
#include "MidiLearnIcon.h"
#include "CompactRadioStyle.h"
#include <BinaryData.h>
#include <algorithm>
#include <cmath>

namespace
{
const juce::Colour knobTrackColour(0xff343940);
const juce::Colour knobBodyColour(0xff2b3036);
const juce::Colour knobLabelColour(0xff8d949e);
const juce::Colour knobValueColour(knobLabelColour.brighter(0.18f));
const juce::Colour controlAccentColour(0xff65cbb9);
const juce::Colour knobIndicatorColour(0xffd2b84f);
const juce::Colour linkLedColour(0xffffad42);
const juce::Colour bipolarLedColour(0xffd96b72);
const juce::Colour unipolarNegativeLedColour(0xff8f68cf);
const juce::Colour powerLedColour(0xff82d16a);
const juce::Colour presetAccentColour(0xff72b9a9);
// One disabled text shade for all sequencer captions and values, including
// JUCE's internal slider/combobox labels. Keep geometry opacity separate.
constexpr float sequencerDisabledOpacity = 0.48f;
bool sequencerDimmed(juce::Component& component)
{
    for (auto* current = &component; current != nullptr; current = current->getParentComponent())
        if (static_cast<bool>(current->getProperties().getWithDefault("sequencerDimmed", false)))
            return true;
    return false;
}
juce::Colour sequencerDisabledText(juce::Component& component)
{
    const auto& palette = duskTheme::getPalette(component.getLookAndFeel());
    return duskTheme::colour(palette, duskTheme::sequencerPanelBackground).interpolatedWith(
        duskTheme::colour(palette, duskTheme::text), sequencerDisabledOpacity);
}
struct ScopedSequencerGraphicsDim
{
    juce::Graphics& graphics;
    bool dim;
    ScopedSequencerGraphicsDim(juce::Graphics& g, juce::Component& component)
        : graphics(g), dim(sequencerDimmed(component))
    { if (dim) graphics.beginTransparencyLayer(sequencerDisabledOpacity); }
    ~ScopedSequencerGraphicsDim() { if (dim) graphics.endTransparencyLayer(); }
};
constexpr auto presetFileExtension = ".duskpreset";
constexpr auto modelFileExtension = ".duskmodel";
constexpr auto sequencerTargetDragPrefix = "dusk-sequencer-target:";

class CircularTextToggle final : public juce::ToggleButton
{
public:
    bool hitTest(int x, int y) override
    {
        if (!juce::ToggleButton::hitTest(x, y)) return false;
        const auto centre = getLocalBounds().toFloat().getCentre();
        const float dx = static_cast<float>(x) - centre.x;
        const float dy = static_cast<float>(y) - centre.y;
        const float radius = 0.5f * static_cast<float>(juce::jmin(getWidth(), getHeight()));
        return dx * dx + dy * dy <= radius * radius;
    }
};

// Horizontal chain ends, with a separate floating centre link.
void drawLinkGlyph(juce::Graphics& g, juce::Rectangle<float> bounds, bool linked)
{
    const auto c = bounds.getCentre();
    const float scale = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 18.0f;
    juce::Path sides;
    sides.startNewSubPath(c.x - 2.5f * scale, c.y - 3.8f * scale);
    sides.lineTo(c.x - 4.0f * scale, c.y - 3.8f * scale);
    sides.cubicTo(c.x - 8.5f * scale, c.y - 3.8f * scale,
                  c.x - 8.5f * scale, c.y + 3.8f * scale,
                  c.x - 4.0f * scale, c.y + 3.8f * scale);
    sides.lineTo(c.x - 2.5f * scale, c.y + 3.8f * scale);
    sides.startNewSubPath(c.x + 2.5f * scale, c.y - 3.8f * scale);
    sides.lineTo(c.x + 4.0f * scale, c.y - 3.8f * scale);
    sides.cubicTo(c.x + 8.5f * scale, c.y - 3.8f * scale,
                  c.x + 8.5f * scale, c.y + 3.8f * scale,
                  c.x + 4.0f * scale, c.y + 3.8f * scale);
    sides.lineTo(c.x + 2.5f * scale, c.y + 3.8f * scale);
    g.strokePath(sides, juce::PathStrokeType(1.6f * scale,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (linked)
    {
        juce::Path middle;
        middle.startNewSubPath(c.x - 2.0f * scale, c.y);
        middle.lineTo(c.x + 2.0f * scale, c.y);
        g.strokePath(middle, juce::PathStrokeType(1.6f * scale,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

// Match Afterglow v1.98.6 circular Link artwork and themed button colours.
void paintCircularLinkButton(juce::Graphics& g, juce::ToggleButton& button,
                         bool active, bool enabled, bool highlighted, bool down)
{
    auto& lf = button.getLookAndFeel();
    const auto bounds = button.getLocalBounds().toFloat();
    const auto circle = bounds.reduced(0.5f);
    auto fill = duskTheme::ink(lf, active && enabled
        ? juce::Colour(0xff47432c) : juce::Colour(0xff242a30));
    if (highlighted && enabled) fill = fill.brighter(0.10f);
    if (down && enabled) fill = fill.darker(0.15f);
    g.setColour(fill);
    g.fillEllipse(circle);
    g.setColour(duskTheme::ink(lf, active && enabled
        ? knobIndicatorColour : (highlighted ? knobLabelColour : juce::Colour(0xff59616a))));
    g.drawEllipse(circle, 1.0f);
    g.setColour(duskTheme::ink(lf, enabled
        ? (active ? knobIndicatorColour : knobValueColour)
        : knobLabelColour).withAlpha(enabled ? 1.0f : 0.5f));
    drawLinkGlyph(g, bounds.reduced(2.5f), active);
}

juce::String parameterHelp(const juce::String& title,
                           const juce::String& description)
{
    // Use a single line where possible; let the existing two-line fitted
    // label handle longer descriptions. Normalize embedded line breaks.
    return title.toUpperCase() + " | "
        + description.replaceCharacters("\r\n", "  ").trim();
}

const juce::Identifier contextHelpTitleProperty("contextHelpTitle");

constexpr std::array<const char*, 8> cleanModelParameterSuffixes
{{
    "ResonanceShape", "ResonanceLimit", "BassLoss", "CoreSaturation",
    "SaturationAsymmetry", "PoleSpread", "Feedback", "FeedbackLimit"
}};

constexpr std::array<const char*, 3> ladderModelParameterSuffixes
{{
    "LadderStageSaturation", "LadderFeedbackSaturation",
    "LadderResonanceCompensation"
}};

constexpr std::array<const char*, 3> otaModelParameterSuffixes
{{
    "OtaCellDrive", "OtaFeedbackDamping", "OtaResonanceCompensation"
}};

constexpr std::array<const char*, 6> combModelParameterSuffixes
{{
    "CombFineTune", "CombPolarity", "CombStereoSpread",
    "CombDispersion", "CombLoopSaturation", "CombFeedbackLimit"
}};

constexpr std::array<const char*, 6> formantModelParameterSuffixes
{{
    "FormantOneLevel", "FormantTwoLevel", "FormantThreeLevel",
    "FormantBandwidth", "FormantSpread", "FormantTilt"
}};

constexpr std::array<const char*, 6> phaserModelParameterSuffixes
{{
    "PhaserStages", "PhaserSpread", "PhaserSkew",
    "PhaserDamping", "PhaserStageSaturation", "PhaserStereo"
}};

constexpr std::array<const char*, 6> modalModelParameterSuffixes
{{
    "ModalModes", "ModalRatio", "ModalInharmonicity",
    "ModalDecayTilt", "ModalDamping", "ModalExcitation"
}};

constexpr std::array<const char*, 6> sallenKeyModelParameterSuffixes
{{
    "SallenKeyQCurve", "SallenKeyCellGain",
    "SallenKeyStageCoupling", "SallenKeyComponentVariation",
    "SallenKeyOpAmpSaturation", "SallenKeyHighFrequencyDamping"
}};

constexpr std::array<const char*, 6> diodeLadderModelParameterSuffixes
{{
    "DiodeLadderSaturation", "DiodeLadderFeedbackClip",
    "DiodeLadderBias", "DiodeLadderStageTilt",
    "DiodeLadderResonanceLoss", "DiodeLadderResonanceCompensation"
}};

constexpr std::array<const char*, 6> steinerModelParameterSuffixes
{{
    "SteinerDiodeDrive", "SteinerFeedbackClip", "SteinerBias",
    "SteinerPoleSpread", "SteinerResonanceCurve",
    "SteinerResonanceCompensation"
}};

constexpr std::array<const char*, 6> vactrolModelParameterSuffixes
{{
    "VactrolRise", "VactrolFall", "VactrolMemory",
    "VactrolLevelCoupling", "VactrolWarmth", "VactrolBleed"
}};

constexpr std::array<const char*, 6> korg35ModelParameterSuffixes
{{
    "Korg35ChipDrive", "Korg35FeedbackClip", "Korg35Bias",
    "Korg35FeedbackTone", "Korg35BassLoss",
    "Korg35ResonanceCompensation"
}};

constexpr std::array<const char*, 6> spectralModelParameterSuffixes
{{
    "SpectralBands", "SpectralWidth", "SpectralPattern",
    "SpectralShift", "SpectralContrast", "SpectralTilt"
}};

struct CleanFactoryModel
{
    const char* name;
    std::array<float, cleanModelParameterSuffixes.size()> values;
};

struct LadderFactoryModel
{
    const char* name;
    std::array<float, ladderModelParameterSuffixes.size()> values;
};

struct OtaFactoryModel
{
    const char* name;
    std::array<float, otaModelParameterSuffixes.size()> values;
};

struct CombFactoryModel
{
    const char* name;
    std::array<float, combModelParameterSuffixes.size()> values;
};

struct FormantFactoryModel
{
    const char* name;
    std::array<float, formantModelParameterSuffixes.size()> values;
};

struct PhaserFactoryModel
{
    const char* name;
    std::array<float, phaserModelParameterSuffixes.size()> values;
};

struct ModalFactoryModel
{
    const char* name;
    std::array<float, modalModelParameterSuffixes.size()> values;
};

struct SallenKeyFactoryModel
{
    const char* name;
    std::array<float, sallenKeyModelParameterSuffixes.size()> values;
};

struct DiodeLadderFactoryModel
{
    const char* name;
    std::array<float, diodeLadderModelParameterSuffixes.size()> values;
};

struct SteinerFactoryModel
{
    const char* name;
    std::array<float, steinerModelParameterSuffixes.size()> values;
};

struct VactrolFactoryModel
{
    const char* name;
    std::array<float, vactrolModelParameterSuffixes.size()> values;
};

struct Korg35FactoryModel
{
    const char* name;
    std::array<float, korg35ModelParameterSuffixes.size()> values;
};

struct SpectralFactoryModel
{
    const char* name;
    std::array<float, spectralModelParameterSuffixes.size()> values;
};

constexpr std::array<CleanFactoryModel, 4> cleanFactoryModels
{{
    { "Clean SVF", { 0.0f, 100.0f, 0.0f, 0.0f,
                      0.0f, 0.0f, 0.0f, 50.0f } },
    { "Smooth SVF", { -70.0f, 60.0f, 10.0f, 25.0f,
                       0.0f, 25.0f, 10.0f, 30.0f } },
    { "Warm SVF", { -15.0f, 85.0f, 55.0f, 85.0f,
                     45.0f, 35.0f, 35.0f, 20.0f } },
    { "Wide Resonance", { 60.0f, 100.0f, 65.0f, 45.0f,
                           -25.0f, 100.0f, 80.0f, 70.0f } }
}};

constexpr std::array<LadderFactoryModel, 4> ladderFactoryModels
{{
    { "Clean Ladder", { 0.0f, 0.0f, 0.0f } },
    { "Classic Ladder", { 45.0f, 25.0f, 55.0f } },
    { "Acid Ladder", { 100.0f, 100.0f, 100.0f } },
    { "Warm Vintage", { 72.0f, 50.0f, 85.0f } }
}};

constexpr std::array<OtaFactoryModel, 4> otaFactoryModels
{{
    { "Clean OTA", { 0.0f, 0.0f, 0.0f } },
    { "Punchy OTA", { 30.0f, 15.0f, 65.0f } },
    { "Hot OTA", { 85.0f, 30.0f, 80.0f } },
    { "Dark OTA", { 55.0f, 90.0f, 70.0f } }
}};

constexpr std::array<CombFactoryModel, 4> combFactoryModels
{{
    { "Clean Comb", { 0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 100.0f } },
    { "Metallic Comb", { 18.0f, 100.0f, 8.0f, 70.0f, 22.0f, 72.0f } },
    { "Hollow Comb", { -12.0f, -100.0f, 0.0f, 28.0f, 8.0f, 84.0f } },
    { "Wide Stereo Comb", { 0.0f, 100.0f, 72.0f, 42.0f, 18.0f, 76.0f } }
}};

constexpr std::array<FormantFactoryModel, 4> formantFactoryModels
{{
    { "Natural Formant", { 100.0f, 100.0f, 100.0f,
                             100.0f, 0.0f, 0.0f } },
    { "Bright Formant", { 85.0f, 115.0f, 140.0f,
                            72.0f, 18.0f, 55.0f } },
    { "Deep Formant", { 145.0f, 95.0f, 55.0f,
                          135.0f, -22.0f, -48.0f } },
    { "Nasal Formant", { 70.0f, 160.0f, 95.0f,
                           58.0f, -8.0f, 28.0f } }
}};

constexpr std::array<PhaserFactoryModel, 4> phaserFactoryModels
{{
    { "Clean Phaser", { 6.0f, 50.0f, 0.0f, 20.0f, 0.0f, 0.0f } },
    { "Classic Phaser", { 4.0f, 45.0f, 0.0f, 15.0f, 25.0f, 0.0f } },
    { "Deep Cascade", { 12.0f, 72.0f, -20.0f, 42.0f, 68.0f, 0.0f } },
    { "Wide Phaser", { 8.0f, 62.0f, 24.0f, 30.0f, 38.0f, 82.0f } }
}};

constexpr std::array<ModalFactoryModel, 5> modalFactoryModels
{{
    { "Bell", { 8.0f, 85.0f, 20.0f, -10.0f, 12.0f, 45.0f } },
    { "Plate", { 8.0f, 65.0f, 10.0f, -35.0f, 45.0f, 25.0f } },
    { "Tube", { 5.0f, 30.0f, -10.0f, -15.0f, 25.0f, -15.0f } },
    { "String", { 6.0f, 0.0f, 5.0f, -55.0f, 55.0f, 20.0f } },
    { "Wooden Body", { 4.0f, 15.0f, -20.0f, -45.0f, 68.0f, -35.0f } }
}};

constexpr std::array<SallenKeyFactoryModel, 5> sallenKeyFactoryModels
{{
    { "Clean Sallen-Key", { 0.0f, 20.0f, 35.0f, 0.0f, 0.0f, 15.0f } },
    { "Butterworth", { -20.0f, 32.0f, 65.0f, 0.0f, 0.0f, 25.0f } },
    { "Resonant Key", { 55.0f, 75.0f, 90.0f, 8.0f, 8.0f, 10.0f } },
    { "Vintage Key", { 15.0f, 55.0f, 62.0f, -28.0f, 48.0f, 42.0f } },
    { "Hot Sallen-Key", { 72.0f, 92.0f, 100.0f, 22.0f, 88.0f, 18.0f } }
}};

constexpr std::array<DiodeLadderFactoryModel, 5> diodeLadderFactoryModels
{{
    { "Clean Diode", { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },
    { "Classic Diode", { 45.0f, 35.0f, 0.0f, 0.0f, 35.0f, 55.0f } },
    { "Acid Diode", { 85.0f, 75.0f, 25.0f, 20.0f, 10.0f, 85.0f } },
    { "Dark Diode", { 60.0f, 55.0f, -20.0f, -45.0f, 60.0f, 70.0f } },
    { "Hot Diode", { 100.0f, 100.0f, 55.0f, 35.0f, 25.0f, 100.0f } }
}};

constexpr std::array<SteinerFactoryModel, 5> steinerFactoryModels
{{
    { "Clean Steiner", { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },
    { "Classic Steiner", { 35.0f, 30.0f, 0.0f, 0.0f, 0.0f, 50.0f } },
    { "Acid Multimode", { 80.0f, 75.0f, 20.0f, 20.0f, 45.0f, 85.0f } },
    { "Wide Steiner", { 45.0f, 40.0f, -10.0f, 65.0f, -25.0f, 60.0f } },
    { "Hot Steiner", { 100.0f, 100.0f, 55.0f, 35.0f, 70.0f, 100.0f } }
}};

constexpr std::array<VactrolFactoryModel, 5> vactrolFactoryModels
{{
    { "Clean Vactrol", { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f } },
    { "Classic LPG", { 20.0f, 55.0f, 45.0f, 75.0f, 30.0f, 8.0f } },
    { "Plucky LPG", { 5.0f, 28.0f, 20.0f, 85.0f, 45.0f, 3.0f } },
    { "Slow Bloom", { 65.0f, 80.0f, 70.0f, 65.0f, 25.0f, 12.0f } },
    { "Warm Vactrol", { 30.0f, 65.0f, 60.0f, 70.0f, 85.0f, 18.0f } }
}};

constexpr std::array<Korg35FactoryModel, 5> korg35FactoryModels
{{
    { "Clean K35", { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },
    { "Classic MS-20", { 35.0f, 35.0f, 0.0f, 25.0f, 45.0f, 55.0f } },
    { "Acid K35", { 80.0f, 75.0f, 15.0f, 55.0f, 20.0f, 85.0f } },
    { "Dirty K35", { 100.0f, 90.0f, 50.0f, 45.0f, 55.0f, 80.0f } },
    { "Dark MS-20", { 55.0f, 50.0f, -20.0f, 80.0f, 75.0f, 65.0f } }
}};

constexpr std::array<SpectralFactoryModel, 5> spectralFactoryModels
{{
    { "Flat Bank", { 8.0f, 35.0f, 0.0f, 0.0f, 0.0f, 0.0f } },
    { "Spectral Peaks", { 8.0f, 55.0f, 35.0f, 0.0f, 75.0f, 0.0f } },
    { "Odd-Even Bank", { 8.0f, 45.0f, 100.0f, 0.0f, 90.0f, 0.0f } },
    { "Shifted Glass", { 6.0f, 75.0f, 65.0f, 35.0f, 85.0f, 30.0f } },
    { "Dark Bank", { 8.0f, 50.0f, 45.0f, -25.0f, 70.0f, -65.0f } }
}};

constexpr int cleanFactoryModelIdBase = 1000;
constexpr int ladderFactoryModelIdBase = 1100;
constexpr int otaFactoryModelIdBase = 1200;
constexpr int combFactoryModelIdBase = 1300;
constexpr int formantFactoryModelIdBase = 1400;
constexpr int phaserFactoryModelIdBase = 1500;
constexpr int modalFactoryModelIdBase = 1600;
constexpr int sallenKeyFactoryModelIdBase = 1700;
constexpr int diodeLadderFactoryModelIdBase = 1800;
constexpr int steinerFactoryModelIdBase = 1900;
constexpr int vactrolFactoryModelIdBase = 1950;
constexpr int korg35FactoryModelIdBase = 1975;
constexpr int spectralFactoryModelIdBase = 1990;
constexpr int userFilterModelIdBase = 2000;

juce::String contextHelpText(const juce::String& title,
                             const juce::String& description)
{
    auto cleanDescription = description.trim()
        .replace("\r", " ").replace("\n", " ");
    while (cleanDescription.contains("  "))
        cleanDescription = cleanDescription.replace("  ", " ");
    const auto cleanTitle = title.trim().toUpperCase();
    if (cleanTitle.isEmpty())
        return cleanDescription;
    if (cleanDescription.isEmpty())
        return cleanTitle;
    return cleanTitle + " | " + cleanDescription;
}

juce::Array<juce::File> presetFilesInFolder(const juce::File& folder)
{
    juce::Array<juce::File> files;
    if (! folder.isDirectory())
        return files;

    folder.findChildFiles(files, juce::File::findFiles, false);
    files.removeIf([](const juce::File& file)
    {
        return ! file.hasFileExtension(presetFileExtension);
    });
    std::sort(files.begin(), files.end(),
              [](const juce::File& first, const juce::File& second)
              {
                  return first.getFileNameWithoutExtension().compareNatural(
                             second.getFileNameWithoutExtension(), true) < 0;
              });
    return files;
}

juce::Path makeStarPath(juce::Rectangle<float> bounds)
{
    juce::Path path;
    const auto centre = bounds.getCentre();
    const float outerRadius = 0.5f * juce::jmin(bounds.getWidth(),
                                                bounds.getHeight());
    const float innerRadius = outerRadius * 0.43f;
    for (int point = 0; point < 10; ++point)
    {
        const float radius = (point % 2 == 0) ? outerRadius : innerRadius;
        const float angle = -juce::MathConstants<float>::halfPi
            + static_cast<float>(point)
                * juce::MathConstants<float>::pi / 5.0f;
        const juce::Point<float> position(
            centre.x + std::cos(angle) * radius,
            centre.y + std::sin(angle) * radius);
        if (point == 0)
            path.startNewSubPath(position);
        else
            path.lineTo(position);
    }
    path.closeSubPath();
    return path;
}

constexpr std::array<const char*, 17> distortionSummaries
{
    "Dense tanh clipping with strong static level compensation",
    "Open arctangent saturation with brighter, gentler harmonics",
    "Asymmetric valve-style soft saturation with even harmonics",
    "Full-wave folding followed by DC-safe filtering",
    "Signal-responsive broken-contact pops over compact saturation",
    "Sharp hard clipping charged with signal-tracked white noise",
    "Cascaded Class-A-style preamp and power-stage overdrive",
    "Uneven frequency-shaped waveshaping with nonlinear ripples",
    "Different positive and negative curves for strong even harmonics",
    "Upper-mid pre-emphasis feeding sharp ridged saturation",
    "Bit-depth and sample-rate reduction with quiet deterministic dither",
    "Short resonant comb recurrence feeding bounded saturation",
    "Compressed wavefolding with a strained asymmetric edge",
    "Sliced, upper-mid-emphasised clipping with a metallic blade",
    "Bright high-band excitation over restrained clean saturation",
    "Clean flat-threshold clipping without added noise or tone filtering",
    "High-gain asymmetric fuzz with compressed sustain and a restrained top end"
};
constexpr std::array<const char*, 17> distortionDetails
{
    "DIST increases density and compression through a level-compensated soft curve.",
    "DIST moves smoothly from clean into open saturation without darkening the top end.",
    "DIST moves from clean warmth into rounded compression and asymmetric colour.",
    "DIST moves from the dry signal into octave-rich electronic crunch.",
    "DIST increases crack density, broken-contact edge and compact grit.",
    "DIST increases electrical bite and noise while keeping the input bounded.",
    "DIST moves from warm edge into raw drive with a restrained amp-like top end.",
    "DIST increases shifting ridges, asymmetric grit and midrange emphasis.",
    "DIST progressively separates the two polarities without leaving a DC offset.",
    "DIST intensifies high-frequency teeth and narrow, cutting harmonic ridges.",
    "DIST lowers effective resolution and update rate for increasingly coarse digital texture.",
    "DIST shortens and strengthens the resonant path for metallic, pitched colour.",
    "DIST pushes a smooth curve into folded, tense and increasingly unstable harmonics.",
    "DIST widens the dead zone and sharpens the bright, sliced transient edge.",
    "DIST adds clear upper harmonics and presence while leaving the low band comparatively intact.",
    "DIST lowers the clipping threshold for progressively harder, squared-off transients.",
    "DIST increases asymmetric clipping, dense sustain and dark post-clip fuzz colour."
};

juce::Colour filterColourForId(int filterIndex, int typeId)
{
    static constexpr std::array<juce::uint32, 8> filterOneColours
    {
        0xff1479b8, 0xff159b91, 0xff3d6406, 0xffa46c3f,
        0xffc14521, 0xff5968d8, 0xff82436e, 0xff6e5fa8
    };
    static constexpr std::array<juce::uint32, 8> filterTwoColours
    {
        0xff82436e, 0xffb04378, 0xffc23d82, 0xff6e5fa8,
        0xff5968d8, 0xff159b91, 0xffa46c3f, 0xffc14521
    };
    const auto& colours = filterIndex == 2 ? filterTwoColours
                                            : filterOneColours;
    return juce::Colour(colours[static_cast<size_t>(juce::jlimit(
        0, static_cast<int>(colours.size()) - 1, typeId))]);
}

struct InterfaceSettings
{
    int scalePercent = 100;
    double themePercent = 50.0;
    bool sequencerOpen = false;
    bool sequencerAnimate = false;
    juce::String mainView { "Filter" };
};

InterfaceSettings loadInterfaceSettings()
{
    InterfaceSettings settings;
    const auto file = DuskAudioProcessor::getSettingsDirectory()
        .getChildFile("Settings.ini");
    if (! file.existsAsFile())
        return settings;

    juce::StringArray lines;
    lines.addLines(file.loadFileAsString());
    bool inGuiSection = false;
    for (auto line : lines)
    {
        line = line.trim();
        if (line.startsWithChar('['))
        {
            inGuiSection = line.equalsIgnoreCase("[GUI]");
            continue;
        }
        if (! inGuiSection)
            continue;

        const int separator = line.indexOfChar('=');
        if (separator <= 0)
            continue;
        const auto key = line.substring(0, separator).trim();
        const auto value = line.substring(separator + 1).trim();
        if (key.equalsIgnoreCase("ScalePercent"))
            settings.scalePercent = juce::jlimit(75, 300, value.getIntValue());
        else if (key.equalsIgnoreCase("ThemePercent"))
            settings.themePercent = juce::jlimit(0.0, 100.0,
                                                  static_cast<double>(value.getFloatValue()));
        else if (key.equalsIgnoreCase("SequencerOpen"))
            settings.sequencerOpen = value.getIntValue() != 0;
        else if (key.equalsIgnoreCase("SequencerAnimate"))
            settings.sequencerAnimate = value.getIntValue() != 0;
        else if (key.equalsIgnoreCase("MainView"))
            settings.mainView = value;
    }
    return settings;
}

class PresetPopupList final : public juce::PopupMenu::CustomComponent,
                              private juce::ListBoxModel
{
public:
    PresetPopupList(juce::Array<juce::File> filesToUse,
                    const juce::File& currentFile,
                    const duskTheme::Palette& paletteToUse,
                    std::function<void(const juce::File&)> selectionCallback)
        : juce::PopupMenu::CustomComponent(false),
          files(std::move(filesToUse)),
          palette(paletteToUse),
          onSelected(std::move(selectionCallback)),
          list("Preset quick list", this)
    {
        list.setRowHeight(rowHeight);
        list.setColour(juce::ListBox::backgroundColourId,
                       duskTheme::colour(
                           palette, duskTheme::menuBackground));
        list.setColour(juce::ListBox::outlineColourId,
                       juce::Colours::transparentBlack);
        list.setOutlineThickness(0);
        addAndMakeVisible(list);
        list.updateContent();

        const int currentRow = files.indexOf(currentFile);
        if (currentRow >= 0)
        {
            list.selectRow(currentRow, false, false);
            rowToReveal = currentRow;
        }
    }

    void getIdealSize(int& idealWidth, int& idealHeight) override
    {
        idealWidth = 224;
        idealHeight = juce::jmax(1, juce::jmin(maximumVisibleRows,
                                               files.size())) * rowHeight + 4;
    }

    void resized() override
    {
        // Leave the same two-pixel frame visible as the Mode and Type menus.
        list.setBounds(getLocalBounds().reduced(2));
        if (rowToReveal >= 0)
        {
            list.scrollToEnsureRowIsOnscreen(rowToReveal);
            rowToReveal = -1;
        }
    }

private:
    int getNumRows() override
    {
        return files.size();
    }

    void paintListBoxItem(int row, juce::Graphics& g, int width, int height,
                          bool rowIsSelected) override
    {
        if (! juce::isPositiveAndBelow(row, files.size()))
            return;

        if (rowIsSelected)
        {
            g.setColour(duskTheme::mapColour(
                palette, juce::Colour(0xff2a3037)));
            g.fillRoundedRectangle(3.0f, 1.0f,
                                   static_cast<float>(width - 6),
                                   static_cast<float>(height - 2), 2.0f);
        }

        g.setColour(rowIsSelected
            ? duskTheme::mapColour(
                  palette, knobIndicatorColour).brighter(0.28f)
            : duskTheme::mapColour(palette, knobValueColour));
        g.setFont(getLookAndFeel().getPopupMenuFont());
        g.drawFittedText(files.getReference(row).getFileNameWithoutExtension(),
                         8, 0, juce::jmax(0, width - 16), height,
                         juce::Justification::centredLeft, 1, 0.75f);
    }

    void listBoxItemClicked(int row, const juce::MouseEvent&) override
    {
        chooseRow(row);
    }

    void returnKeyPressed(int row) override
    {
        chooseRow(row);
    }

    void chooseRow(int row)
    {
        if (! juce::isPositiveAndBelow(row, files.size()))
            return;

        if (onSelected)
            onSelected(files.getReference(row));
        triggerMenuItem();
    }

    static constexpr int rowHeight = 20;
    static constexpr int maximumVisibleRows = 20;
    juce::Array<juce::File> files;
    const duskTheme::Palette& palette;
    std::function<void(const juce::File&)> onSelected;
    juce::ListBox list;
    int rowToReveal = -1;
};
}

class DuskAudioProcessorEditor::FolderTreeItem final
    : public juce::TreeViewItem
{
public:
    FolderTreeItem(juce::File directoryToUse,
                   std::function<void(const juce::File&, bool)>
                       selectionCallback,
                   std::function<void(const juce::File&, bool,
                                      juce::Point<int>)> contextCallback,
                   bool favouriteItem = false,
                   int depth = 0)
        : directory(std::move(directoryToUse)),
          onSelected(std::move(selectionCallback)),
          onContext(std::move(contextCallback)),
          isFavouriteItem(favouriteItem)
    {
        if (isFavouriteItem || depth >= 32)
            return;

        if (depth == 0)
            addSubItem(new FolderTreeItem(
                directory, onSelected, onContext, true, depth + 1));

        juce::Array<juce::File> childDirectories;
        directory.findChildFiles(childDirectories, juce::File::findDirectories,
                                 false);
        std::sort(childDirectories.begin(), childDirectories.end(),
                  [](const juce::File& first, const juce::File& second)
                  {
                      return first.getFileName().compareNatural(
                                 second.getFileName(), true) < 0;
                  });
        for (const auto& child : childDirectories)
            if (! child.isSymbolicLink())
                addSubItem(new FolderTreeItem(
                    child, onSelected, onContext, false, depth + 1));
    }

    bool mightContainSubItems() override
    {
        return getNumSubItems() > 0;
    }

    juce::String getUniqueName() const override
    {
        return isFavouriteItem
            ? directory.getFullPathName() + "::Favourites"
            : directory.getFullPathName();
    }

    int getItemHeight() const override
    {
        return 22;
    }

    void paintItem(juce::Graphics& g, int width, int height) override
    {
        if (isSelected())
        {
            g.setColour(duskTheme::ink(
                *this, presetAccentColour).withAlpha(0.30f));
            g.fillRoundedRectangle(0.0f, 1.0f, static_cast<float>(width),
                                   static_cast<float>(height - 2), 3.0f);
        }

        if (isFavouriteItem)
        {
            g.setColour(isSelected()
                ? duskTheme::ink(*this, knobIndicatorColour)
                : duskTheme::ink(*this, knobLabelColour).brighter(0.12f));
            g.fillPath(makeStarPath({ 2.0f,
                static_cast<float>(height) * 0.5f - 6.0f,
                12.0f, 12.0f }));
        }
        else
        {
            const auto folderBounds = juce::Rectangle<float>(
                2.0f, static_cast<float>(height) * 0.5f - 5.0f,
                13.0f, 10.0f);
            g.setColour(isSelected()
                ? duskTheme::ink(*this, knobIndicatorColour)
                : duskTheme::ink(*this, knobLabelColour).brighter(0.12f));
            g.fillRoundedRectangle(folderBounds, 1.5f);
            g.fillRect(folderBounds.getX() + 1.5f,
                       folderBounds.getY() - 2.0f, 5.0f, 3.0f);
        }
        g.setColour(isSelected() ? juce::Colours::white
                                 : duskTheme::ink(*this, knobValueColour));
        g.setFont(juce::Font(juce::FontOptions(11.0f)));
        g.drawFittedText(isFavouriteItem ? "Favourites"
                                         : directory.getFileName(),
                         21, 0, juce::jmax(0, width - 24), height,
                         juce::Justification::centredLeft, 1);
    }

    void itemSelectionChanged(bool isNowSelected) override
    {
        if (isNowSelected && onSelected)
            onSelected(directory, isFavouriteItem);
        repaintItem();
    }

    void itemClicked(const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu() && onContext)
            onContext(directory, isFavouriteItem,
                      event.getScreenPosition());
    }

    FolderTreeItem* findItemForDirectory(const juce::File& target,
                                         bool findFavourites = false)
    {
        if (isFavouriteItem == findFavourites
            && (findFavourites || directory == target))
            return this;

        for (int index = 0; index < getNumSubItems(); ++index)
            if (auto* child = dynamic_cast<FolderTreeItem*>(getSubItem(index)))
                if (auto* match = child->findItemForDirectory(
                        target, findFavourites))
                    return match;
        return nullptr;
    }

private:
    juce::File directory;
    std::function<void(const juce::File&, bool)> onSelected;
    std::function<void(const juce::File&, bool, juce::Point<int>)> onContext;
    bool isFavouriteItem = false;
};

namespace
{
void setParameterActualValue(juce::RangedAudioParameter* parameter,
                             float actualValue)
{
    if (parameter == nullptr)
        return;
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(parameter->convertTo0to1(actualValue));
    parameter->endChangeGesture();
}
}

class DuskAudioProcessorEditor::SequencerPanel final
    : public juce::Component
{
public:
    class StepGrid final : public juce::Component,
                           public juce::SettableTooltipClient
    {
    public:
        StepGrid(DuskAudioProcessor& audioProcessor,
                 LookAndFeel& sharedLookAndFeelToUse,
                 LookAndFeel& compactLookAndFeelToUse,
                 std::function<void(const juce::String&)> helpCallback, int bank)
            : processor(audioProcessor), bankIndex(bank),
              sharedPopupLookAndFeel(sharedLookAndFeelToUse),
              compactPopupLookAndFeel(compactLookAndFeelToUse), stepHelp(std::move(helpCallback))
        {
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                steps[static_cast<size_t>(step)]
                    = processor.parameters.getParameter(
                        dusk::sequencer::stepParameterId(step, bankIndex));
                gateSteps[static_cast<size_t>(step)]
                    = processor.parameters.getParameter(
                        dusk::sequencer::gateStepParameterId(step));
            }
            masterPower = processor.parameters.getRawParameterValue("sequencerMasterEnabled");
            bankPower = processor.parameters.getRawParameterValue(dusk::sequencer::bankId("sequencerEnabled", bankIndex));
            gateModeValue = processor.parameters.getRawParameterValue("sequencerGateMode");
            start = processor.parameters.getRawParameterValue(dusk::sequencer::bankId("sequencerStart", bankIndex));
            end = processor.parameters.getRawParameterValue(dusk::sequencer::bankId("sequencerEnd", bankIndex));
            peak = processor.parameters.getRawParameterValue(dusk::sequencer::bankId("sequencerPeak", bankIndex));
            move = processor.parameters.getRawParameterValue(dusk::sequencer::bankId("sequencerMove", bankIndex));
            attack = processor.parameters.getRawParameterValue(
                dusk::sequencer::bankId("sequencerAttack", bankIndex));
            release = processor.parameters.getRawParameterValue(
                dusk::sequencer::bankId("sequencerRelease", bankIndex));
            setMouseCursor(juce::MouseCursor::NormalCursor);
            setTooltip("Click or drag vertically to set the sequencer steps; scroll to adjust; hold Shift before dragging or scrolling for fine adjustment");
        }

        void setAccent(juce::Colour colour)
        {
            accent = colour;
            repaint();
        }

        void setPolarityMode(int newMode)
        {
            newMode = juce::jlimit(0, 2, newMode);
            if (polarityMode == newMode)
                return;

            polarityMode = newMode;
            repaint();
        }

        void paint(juce::Graphics& graphics) override
        {
            const auto whole = getLocalBounds().toFloat();
            graphics.setColour(duskTheme::ink(*this, juce::Colour(0xff10151a)));
            graphics.fillRoundedRectangle(whole, 5.0f);
            const auto graph = graphBounds();
            const float columnWidth = graph.getWidth()
                                    / dusk::sequencer::stepCount;
            const bool isBipolar = polarityMode == 1;
            const bool isNegative = polarityMode == 2;
            const int first = juce::jlimit(0, 30,
                juce::roundToInt(start != nullptr ? start->load() : 1.0f) - 1);
            const int last = juce::jlimit(first + 1, 31,
                juce::roundToInt(end != nullptr ? end->load() : 32.0f) - 1);
            // The shared gate row must remain independently visible and editable.
            const bool masterOn = masterPower != nullptr && masterPower->load() >= 0.5f;
            const bool bankOn = masterOn && bankPower != nullptr && bankPower->load() >= 0.5f;
            // Gate processing uses SEQ 1's clock and is bypassed in OFF mode.
            const bool gateOn = gateModeValue != nullptr && juce::roundToInt(gateModeValue->load()) != 3;
            const auto displaySteps = processor.getSequencerDisplaySteps(bankIndex);
            const int active = bankOn ? displaySteps.sequence : -1;
            if (! bankOn)
                graphics.beginTransparencyLayer(0.48f);

            std::array<float, dusk::sequencer::stepCount> values {};
            float patternMinimum = 1.0f;
            float patternMaximum = 0.0f;
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                const auto index = static_cast<size_t>(step);
                values[index] = steps[index] != nullptr
                    ? steps[index]->convertFrom0to1(steps[index]->getValue())
                    : 1.0f;
                patternMinimum = juce::jmin(patternMinimum, values[index]);
                patternMaximum = juce::jmax(patternMaximum, values[index]);
            }
            const float peakValue = peak != nullptr ? peak->load() : 0.0f;
            const float moveValue = move != nullptr ? move->load() : 0.0f;
            for (auto& value : values)
                value = dusk::sequencer::applyDepthOffset(
                    value, patternMinimum, patternMaximum,
                    peakValue, moveValue, isBipolar);

            const auto displayedMagnitude = [isBipolar](float canonical)
            {
                return isBipolar ? juce::jlimit(0.0f, 1.0f, canonical)
                    : juce::jlimit(0.0f, 1.0f, 2.0f * canonical - 1.0f);
            };
            const auto displayY = [graph, isBipolar, isNegative,
                                   &displayedMagnitude](float canonical)
            {
                const float displayed = displayedMagnitude(canonical);
                if (isBipolar)
                    return graph.getBottom() - graph.getHeight() * displayed;
                return isNegative ? graph.getY()
                                      + graph.getHeight() * displayed
                                  : graph.getBottom()
                                      - graph.getHeight() * displayed;
            };
            if (isBipolar)
            {
                graphics.setColour(accent.withAlpha(0.22f));
                graphics.drawHorizontalLine(
                    juce::roundToInt(graph.getCentreY()), graph.getX(),
                    graph.getRight());
            }

            graphics.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                const float x = graph.getX() + columnWidth * step;
                const auto cell = juce::Rectangle<float>(
                    x, graph.getY(), columnWidth, graph.getHeight());
                if ((step / 4) % 2 != 0)
                {
                    graphics.setColour(duskTheme::ink(*this, juce::Colour(0x0dffffff)));
                    graphics.fillRect(cell);
                }
                if (step == active)
                {
                    graphics.setColour(accent.withAlpha(0.22f));
                    graphics.fillRect(cell);
                }
                const float displayed = displayedMagnitude(
                    values[static_cast<size_t>(step)]);
                graphics.setColour(accent.withAlpha(
                    step == active ? 0.95f : 0.68f));
                if (isBipolar)
                {
                    const float y = graph.getBottom()
                                  - graph.getHeight() * displayed;
                    graphics.fillRect(x + 1.0f,
                        juce::jmin(y, graph.getCentreY()),
                        juce::jmax(1.0f, columnWidth - 2.0f),
                        std::abs(y - graph.getCentreY()));
                }
                else
                {
                    const float y = displayY(values[static_cast<size_t>(step)]);
                    graphics.fillRect(x + 1.0f,
                        isNegative ? graph.getY() : y,
                        juce::jmax(1.0f, columnWidth - 2.0f),
                        juce::jmax(0.0f, graph.getHeight() * displayed));
                }
                graphics.setColour(duskTheme::ink(*this, juce::Colour(0x553b4650)));
                graphics.drawVerticalLine(juce::roundToInt(x + columnWidth),
                                           graph.getY(), graph.getBottom());
            }

            const float attackValue = juce::jlimit(
                0.0f, 1.0f, attack != nullptr ? attack->load() : 0.0f);
            const float releaseValue = juce::jlimit(
                0.0f, 1.0f, release != nullptr ? release->load() : 0.0f);
            juce::Path envelope;
            constexpr int pointsPerStep = 16;
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                const int previous = (step - 1
                    + dusk::sequencer::stepCount)
                    % dusk::sequencer::stepCount;
                for (int point = 0; point <= pointsPerStep; ++point)
                {
                    const float position = static_cast<float>(point)
                                         / static_cast<float>(pointsPerStep);
                    const float value = dusk::sequencer::transition(
                        values[static_cast<size_t>(previous)],
                        values[static_cast<size_t>(step)], position,
                        attackValue, releaseValue);
                    const float x = graph.getX() + columnWidth
                        * (static_cast<float>(step) + position);
                    const float y = displayY(value);
                    if (step == 0 && point == 0)
                        envelope.startNewSubPath(x, y);
                    else
                        envelope.lineTo(x, y);
                }
            }
            graphics.setColour(duskTheme::ink(*this, juce::Colour(0xb0000000)));
            graphics.strokePath(envelope, juce::PathStrokeType(3.2f));
            graphics.setColour(accent.brighter(0.50f));
            graphics.strokePath(envelope, juce::PathStrokeType(1.35f));
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                if (step >= first && step <= last)
                    continue;
                const float x = graph.getX() + columnWidth * step;
                graphics.setColour(duskTheme::ink(*this, juce::Colour(0xb0101419)));
                graphics.fillRect(x, graph.getY(), columnWidth,
                                  graph.getHeight());
            }
            graphics.setColour(accent.withAlpha(0.72f));
            graphics.drawRoundedRectangle(graph, 4.0f, 1.1f);
            if (! bankOn)
                graphics.endTransparencyLayer();
            graphics.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            graphics.setColour(bankOn ? duskTheme::ink(*this, knobLabelColour)
                                      : sequencerDisabledText(*this));
            for (int step = 0; step < dusk::sequencer::stepCount; step += 4)
                graphics.drawText(juce::String(step + 1),
                    juce::roundToInt(graph.getX() + columnWidth * step), 0,
                    juce::roundToInt(columnWidth * 4.0f), 12,
                    juce::Justification::centredLeft);

            if (! gateOn)
                graphics.beginTransparencyLayer(0.48f);
            const auto gateColour = processor.sequencerColour(0);
            const int gateActive = gateOn ? displaySteps.gate : -1;
            const int gateFirst = juce::jlimit(0, 30, juce::roundToInt(processor.parameters.getRawParameterValue("sequencerStart")->load()) - 1);
            const int gateLast = juce::jlimit(gateFirst + 1, 31, juce::roundToInt(processor.parameters.getRawParameterValue("sequencerEnd")->load()) - 1);
            const auto gateRow = gateBounds();
            const float gateColumnWidth = gateRow.getWidth()
                                        / dusk::sequencer::stepCount;
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                const auto index = static_cast<size_t>(step);
                const float x = gateRow.getX() + gateColumnWidth * step;
                const auto cell = juce::Rectangle<float>(
                    x + 1.0f, gateRow.getY(),
                    juce::jmax(1.0f, gateColumnWidth - 2.0f),
                    gateRow.getHeight());
                const auto mode = gateSteps[index] != nullptr
                    ? dusk::sequencer::gateStepModeFromChoice(
                        gateSteps[index]->convertFrom0to1(
                            gateSteps[index]->getValue()))
                    : dusk::sequencer::GateStepMode::rest;
                const auto cellAccent = gateColour.withAlpha(
                    step == gateActive ? 0.95f : 0.72f);

                graphics.setColour(duskTheme::ink(*this, juce::Colour(0xff111820)));
                graphics.fillRoundedRectangle(cell, 2.0f);
                if (mode == dusk::sequencer::GateStepMode::shortStep)
                {
                    auto fill = cell.reduced(2.0f);
                    fill.setWidth(fill.getWidth() * 0.5f);
                    graphics.setColour(cellAccent);
                    graphics.fillRoundedRectangle(fill, 1.5f);
                }
                else if (mode == dusk::sequencer::GateStepMode::longStep
                         || mode == dusk::sequencer::GateStepMode::rest)
                {
                    graphics.setColour(cellAccent);
                    graphics.fillRoundedRectangle(cell.reduced(2.0f), 1.5f);
                    if (mode == dusk::sequencer::GateStepMode::rest)
                    {
                        const auto centre = cell.getCentre();
                        const float halfWidth = cell.getWidth() * 0.22f;
                        const float halfHeight = cell.getHeight() * 0.19f;
                        juce::Path arrow;
                        arrow.startNewSubPath(centre.x - halfWidth, centre.y);
                        arrow.lineTo(centre.x + halfWidth, centre.y);
                        arrow.startNewSubPath(centre.x + halfWidth, centre.y);
                        arrow.lineTo(centre.x + halfWidth - halfHeight,
                                     centre.y - halfHeight);
                        arrow.startNewSubPath(centre.x + halfWidth, centre.y);
                        arrow.lineTo(centre.x + halfWidth - halfHeight,
                                     centre.y + halfHeight);
                        graphics.setColour(duskTheme::ink(*this, juce::Colour(0xff10151a))
                                               .withAlpha(0.88f));
                        graphics.strokePath(
                            arrow, juce::PathStrokeType(1.25f));
                    }
                }

                graphics.setColour(
                    mode == dusk::sequencer::GateStepMode::off
                        ? duskTheme::ink(*this, knobTrackColour) : cellAccent.brighter(0.18f));
                graphics.drawRoundedRectangle(
                    cell, 2.0f, step == gateActive ? 1.4f : 0.8f);
                if (step < gateFirst || step > gateLast)
                {
                    graphics.setColour(duskTheme::ink(*this, juce::Colour(0xb0101419)));
                    graphics.fillRoundedRectangle(cell, 2.0f);
                }
            }
            if (! gateOn)
                graphics.endTransparencyLayer();
        }

        void mouseDown(const juce::MouseEvent& event) override
        {
            if (event.mods.isPopupMenu())
            {
                if (gateBounds().contains(event.position))
                    showGateMenu();
                else
                    showPatternMenu();
                return;
            }
            lastEditedCell = -1;
            fineStepIndex = -1;
            editingGateRow = gateBounds().contains(event.position);
            if (editingGateRow)
            {
                cycleGateMode(event.position);
                return;
            }
            const auto graph = graphBounds();
            if (event.mods.isShiftDown() && graph.contains(event.position))
            {
                const int step = stepAt(event.position, graph);
                if (auto* parameter = steps[static_cast<std::size_t>(step)])
                {
                    fineStepIndex = step;
                    fineStepAnchor = event.position;
                    fineStepStart = parameter->convertFrom0to1(parameter->getValue());
                    updateStepHelp(event.position);
                }
                return;
            }
            editAt(event.position);
        }

        void mouseDrag(const juce::MouseEvent& event) override
        {
            if (editingGateRow)
                return;
            if (fineStepIndex >= 0)
            {
                // Relative precision edit of the selected step, without an
                // absolute jump on mouse-down or editing neighbouring steps.
                const float height = juce::jmax(1.0f, graphBounds().getHeight());
                const float direction = polarityMode == 2 ? -1.0f : 1.0f;
                const float span = polarityMode == 1 ? 1.0f : 0.5f;
                const float minimum = polarityMode == 1 ? 0.0f : 0.5f;
                const float delta = direction * span * 0.2f
                    * (fineStepAnchor.y - event.position.y) / height;
                setParameterActualValue(steps[static_cast<std::size_t>(fineStepIndex)],
                    juce::jlimit(minimum, 1.0f, fineStepStart + delta));
                updateStepHelp(fineStepAnchor);
                repaint();
                return;
            }
            editAt(event.position);
        }

        void mouseUp(const juce::MouseEvent&) override
        {
            lastEditedCell = -1;
            fineStepIndex = -1;
            editingGateRow = false;
        }

        void mouseEnter(const juce::MouseEvent& event) override
        {
            updateStepHelp(event.position);
        }

        void mouseMove(const juce::MouseEvent& event) override
        {
            updateStepHelp(event.position);
        }

        void mouseWheelMove(const juce::MouseEvent& event,
                            const juce::MouseWheelDetails& wheel) override
        {
            const auto graph = graphBounds();
            if (! graph.contains(event.position) || wheel.deltaY == 0.0f)
                return;
            const int step = stepAt(event.position, graph);
            auto* parameter = steps[static_cast<std::size_t>(step)];
            if (parameter == nullptr) return;
            const float minimum = polarityMode == 1 ? 0.0f : 0.5f;
            // Wheel movement follows the visible bar edge in every polarity.
            const float direction = polarityMode == 2 ? -1.0f : 1.0f;
            const float delta = direction * (wheel.deltaY > 0.0f ? 1.0f : -1.0f)
                * (event.mods.isShiftDown() ? 0.005f : 0.025f);
            const float value = parameter->convertFrom0to1(parameter->getValue());
            setParameterActualValue(parameter, juce::jlimit(minimum, 1.0f, value + delta));
            updateStepHelp(event.position);
            repaint();
        }

        void nudge(int direction)
        {
            processor.nudgeSequencerPattern(false, direction, bankIndex);
            repaint();
        }

        void nudgeGates(int direction)
        {
            processor.nudgeSequencerPattern(true, direction);
            repaint();
        }

        std::function<void()> onSaveRequested;

    private:
        static int stepAt(juce::Point<float> position, juce::Rectangle<float> graph)
        {
            return juce::jlimit(0, dusk::sequencer::stepCount - 1,
                static_cast<int>(std::floor((position.x - graph.getX()) / graph.getWidth()
                    * dusk::sequencer::stepCount)));
        }

        void updateStepHelp(juce::Point<float> position)
        {
            const auto graph = graphBounds();
            juce::String description("Click or drag vertically to set the sequencer steps; scroll to adjust; hold Shift before dragging or scrolling for fine adjustment");
            if (graph.contains(position))
            {
                const int step = stepAt(position, graph);
                if (auto* parameter = steps[static_cast<std::size_t>(step)])
                {
                    const float canonical = parameter->convertFrom0to1(parameter->getValue());
                    const float value = polarityMode == 1 ? (2.0f * canonical - 1.0f)
                        : juce::jmax(0.0f, 2.0f * canonical - 1.0f) * (polarityMode == 2 ? -1.0f : 1.0f);
                    description += " | Step " + juce::String(step + 1) + ": " + juce::String(value * 100.0f, 1) + "%";
                }
            }
            setTooltip(description);
            if (stepHelp != nullptr) stepHelp(parameterHelp("Steps", description));
        }

        juce::Rectangle<float> graphBounds() const
        {
            const auto gate = gateBounds();
            auto graph = getLocalBounds().toFloat().reduced(5.0f)
                .withTrimmedTop(12.0f);
            graph.setBottom(gate.getY() - 4.0f);
            return graph;
        }

        juce::Rectangle<float> gateBounds() const
        {
            const auto inner = getLocalBounds().toFloat().reduced(5.0f);
            const float columnWidth = inner.getWidth()
                                    / dusk::sequencer::stepCount;
            const float height = juce::jmax(
                8.0f, std::floor(columnWidth * 0.60f));
            return { inner.getX(), inner.getBottom() - height,
                     inner.getWidth(), height };
        }

        void cycleGateMode(juce::Point<float> position)
        {
            const auto row = gateBounds();
            const int step = juce::jlimit(
                0, dusk::sequencer::stepCount - 1,
                static_cast<int>(std::floor(
                    (position.x - row.getX()) / row.getWidth()
                        * dusk::sequencer::stepCount)));
            auto* parameter = gateSteps[static_cast<size_t>(step)];
            if (parameter == nullptr)
                return;
            const int current = static_cast<int>(
                dusk::sequencer::gateStepModeFromChoice(
                    parameter->convertFrom0to1(parameter->getValue())));
            const int next = (current + 1)
                % (static_cast<int>(
                    dusk::sequencer::GateStepMode::rest) + 1);
            setParameterActualValue(parameter, static_cast<float>(next));
            repaint();
        }

        void editAt(juce::Point<float> position)
        {
            const auto graph = graphBounds();
            if (! graph.contains(position))
                return;
            const float column = (position.x - graph.getX()) / graph.getWidth()
                               * dusk::sequencer::stepCount;
            const int step = juce::jlimit(0,
                dusk::sequencer::stepCount - 1,
                static_cast<int>(std::floor(column)));
            const bool isBipolar = polarityMode == 1;
            const bool isNegative = polarityMode == 2;
            const float displayed = isBipolar
                ? juce::jlimit(0.0f, 1.0f,
                    (graph.getBottom() - position.y) / graph.getHeight())
                : juce::jlimit(0.0f, 1.0f,
                    (isNegative ? position.y - graph.getY()
                                : graph.getBottom() - position.y)
                        / graph.getHeight());
            const float canonical = isBipolar
                ? displayed : 0.5f + 0.5f * displayed;
            setParameterActualValue(steps[static_cast<size_t>(step)],
                                    canonical);
            lastEditedCell = step;
            updateStepHelp(position);
            repaint();
        }

        void showPatternMenu()
        {
            compactPopupLookAndFeel.setPopupBorderColour(
                sharedPopupLookAndFeel.getPopupBorderColour());
            juce::PopupMenu menu;
            menu.setLookAndFeel(&compactPopupLookAndFeel);
            menu.addItem(1, "Zero");
            menu.addItem(2, "Max");
            menu.addItem(3, "Min");
            menu.addItem(4, "Random");
            menu.addSeparator();
            menu.addItem(5, "Reset");
            menu.addItem(6, "Save Sequence...");
            menu.addSeparator();
            menu.addItem(7, "Copy");
            menu.addItem(8, "Paste", clipboardValid);
            const juce::Component::SafePointer<StepGrid> safeThis(this);
            menu.showMenuAsync(
                juce::PopupMenu::Options()
                    .withTargetComponent(this)
                    .withMinimumWidth(128)
                    .withStandardItemHeight(20),
                [safeThis](int result)
                {
                    if (safeThis == nullptr || result == 0)
                        return;
                    auto& grid = *safeThis;
                    const bool isBipolar = grid.polarityMode == 1;
                    if (result >= 1 && result <= 4)
                    {
                        juce::Random random;
                        for (auto* parameter : grid.steps)
                        {
                            const float value = result == 1 ? 0.5f
                                : result == 2 ? 1.0f
                                : result == 3 ? (isBipolar ? 0.0f : 0.5f)
                                : (isBipolar ? random.nextFloat()
                                             : 0.5f
                                                 + 0.5f * random.nextFloat());
                            setParameterActualValue(parameter, value);
                        }
                    }
                    else if (result == 5)
                    {
                        for (int step = 0;
                             step < dusk::sequencer::stepCount; ++step)
                        {
                            auto* parameter = grid.steps[static_cast<size_t>(step)];
                            const auto saved = grid.processor.getSavedParameterValue(
                                dusk::sequencer::stepParameterId(step, grid.bankIndex));
                            const float value = saved.has_value()
                                ? *saved
                                : parameter->convertFrom0to1(
                                      parameter->getDefaultValue());
                            setParameterActualValue(parameter, value);
                        }
                    }
                    else if (result == 6
                             && grid.onSaveRequested != nullptr)
                    {
                        grid.onSaveRequested();
                    }
                    else if (result == 7)
                    {
                        for (size_t index = 0; index < grid.steps.size(); ++index)
                            clipboard[index]
                                = grid.steps[index]->convertFrom0to1(
                                    grid.steps[index]->getValue());
                        clipboardValid = true;
                    }
                    else if (result == 8 && clipboardValid)
                    {
                        for (size_t index = 0; index < grid.steps.size(); ++index)
                            setParameterActualValue(grid.steps[index],
                                                    clipboard[index]);
                    }
                    grid.repaint();
                });
        }

        void showGateMenu()
        {
            compactPopupLookAndFeel.setPopupBorderColour(
                sharedPopupLookAndFeel.getPopupBorderColour());
            juce::PopupMenu menu;
            menu.setLookAndFeel(&compactPopupLookAndFeel);
            menu.addItem(1, "Short");
            menu.addItem(2, "Long");
            menu.addItem(3, "Rest");
            menu.addItem(4, "Off");
            menu.addItem(5, "Random");
            menu.addSeparator();
            menu.addItem(6, "Reset");
            menu.addSeparator();
            menu.addItem(7, "Copy");
            menu.addItem(8, "Paste", gateClipboardValid);
            const juce::Component::SafePointer<StepGrid> safeThis(this);
            menu.showMenuAsync(
                juce::PopupMenu::Options()
                    .withTargetComponent(this)
                    .withMinimumWidth(128)
                    .withStandardItemHeight(20),
                [safeThis](int result)
                {
                    if (safeThis == nullptr || result == 0)
                        return;
                    auto& grid = *safeThis;
                    if (result >= 1 && result <= 4)
                    {
                        const std::array<dusk::sequencer::GateStepMode, 4>
                            modes
                            {
                                dusk::sequencer::GateStepMode::shortStep,
                                dusk::sequencer::GateStepMode::longStep,
                                dusk::sequencer::GateStepMode::rest,
                                dusk::sequencer::GateStepMode::off
                            };
                        const auto mode = modes[static_cast<size_t>(result - 1)];
                        for (auto* parameter : grid.gateSteps)
                            setParameterActualValue(
                                parameter, static_cast<float>(mode));
                    }
                    else if (result == 5)
                    {
                        juce::Random random;
                        for (auto* parameter : grid.gateSteps)
                            setParameterActualValue(parameter,
                                static_cast<float>(random.nextInt(4)));
                    }
                    else if (result == 6)
                    {
                        for (int step = 0;
                             step < dusk::sequencer::stepCount; ++step)
                        {
                            auto* parameter = grid.gateSteps[
                                static_cast<size_t>(step)];
                            const auto saved = grid.processor
                                .getSavedParameterValue(
                                    dusk::sequencer::gateStepParameterId(
                                        step));
                            const float value = saved.has_value()
                                ? *saved
                                : parameter->convertFrom0to1(
                                      parameter->getDefaultValue());
                            setParameterActualValue(parameter, value);
                        }
                    }
                    else if (result == 7)
                    {
                        for (size_t index = 0;
                             index < grid.gateSteps.size(); ++index)
                            gateClipboard[index] = grid.gateSteps[index]
                                ->convertFrom0to1(
                                    grid.gateSteps[index]->getValue());
                        gateClipboardValid = true;
                    }
                    else if (result == 8 && gateClipboardValid)
                    {
                        for (size_t index = 0;
                             index < grid.gateSteps.size(); ++index)
                            setParameterActualValue(grid.gateSteps[index],
                                                    gateClipboard[index]);
                    }
                    grid.repaint();
                });
        }

        DuskAudioProcessor& processor;
        const int bankIndex;
        LookAndFeel& sharedPopupLookAndFeel;
        LookAndFeel& compactPopupLookAndFeel;
        std::function<void(const juce::String&)> stepHelp;
        std::array<juce::RangedAudioParameter*,
                   dusk::sequencer::stepCount> steps {};
        std::array<juce::RangedAudioParameter*,
                   dusk::sequencer::stepCount> gateSteps {};
        std::atomic<float>* masterPower = nullptr;
        std::atomic<float>* bankPower = nullptr;
        std::atomic<float>* gateModeValue = nullptr;
        std::atomic<float>* start = nullptr;
        std::atomic<float>* end = nullptr;
        std::atomic<float>* peak = nullptr;
        std::atomic<float>* move = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* release = nullptr;
        juce::Colour accent { controlAccentColour };
        int polarityMode = 0;
        int lastEditedCell = -1;
        int fineStepIndex = -1;
        juce::Point<float> fineStepAnchor;
        float fineStepStart = 0.5f;
        bool editingGateRow = false;
        inline static std::array<float,
                                 dusk::sequencer::stepCount> clipboard {};
        inline static bool clipboardValid = false;
        inline static std::array<float,
                                 dusk::sequencer::stepCount>
            gateClipboard {};
        inline static bool gateClipboardValid = false;
    };

    class TargetList final : public juce::Component,
                             public juce::DragAndDropTarget,
                             public juce::SettableTooltipClient
    {
    public:
        TargetList(DuskAudioProcessor& audioProcessor,
                   std::function<void(const juce::String&)> helpCallback,
                   std::function<juce::Colour()> themeAccentProvider, int bank)
            : processor(audioProcessor), bankIndex(bank), showHelp(std::move(helpCallback)),
              getThemeAccent(std::move(themeAccentProvider))
        {
            for (int slot = 0; slot < dusk::sequencer::targetSlotCount;
                 ++slot)
            {
                choices[static_cast<size_t>(slot)]
                    = processor.parameters.getParameter(
                        choiceId(slot));
                enabled[static_cast<size_t>(slot)]
                    = processor.parameters.getParameter(
                        enabledId(slot));
                depths[static_cast<size_t>(slot)]
                    = processor.parameters.getParameter(
                        depthId(slot));
                phases[static_cast<size_t>(slot)]
                    = isEnv() ? nullptr : processor.parameters.getParameter(
                        dusk::sequencer::targetPhaseParameterId(slot, bankIndex));
            }
            setName("Targets");
            setTooltip(isEnv()?"Drop an effect parameter here. Bipolar target Depth.":"Drop a parameter label here. Left dial: Depth; right dial: Phase.");
        }

        void visitMidiTargetDials(const std::function<void(juce::Component&, const juce::String&, juce::Rectangle<int>, bool)>& visit)
        {
            const auto slots = assignedSlots();
            for (int row = 0; row < visibleRowCount() && row + firstVisibleRow < static_cast<int>(slots.size()); ++row)
            {
                const int slot = slots[static_cast<std::size_t>(row + firstVisibleRow)];
                visit(*this, depthId(slot), dialBounds(row, false), true);
                if(isEnv()) visit(*this,enabledId(slot), {8,26+row*rowHeight,6,6},true);
                if (!isEnv()) visit(*this, dusk::sequencer::targetPhaseParameterId(slot, bankIndex), dialBounds(row, true), true);
            }
        }

        bool isInterestedInDragSource(const SourceDetails& details) override
        {
            const auto description = details.description.toString();
            if (!description.startsWith(sequencerTargetDragPrefix)) return false;
            const int choice=dusk::sequencer::targetChoiceForParameter(description.fromFirstOccurrenceOf(sequencerTargetDragPrefix,false,false));
            return isEnv() ? dusk::sequencer::isEnvelopeDestination(choice) : choice>0;
        }

        void itemDragEnter(const SourceDetails&) override
        {
            dragOver = true;
            repaint();
        }

        void itemDragExit(const SourceDetails&) override
        {
            dragOver = false;
            repaint();
        }

        ~TargetList() override
        {
            closingTargetList = true;
            if(draggedDialParameter!=nullptr) draggedDialParameter->endChangeGesture();
            if (targetDialog != nullptr)
            {
                targetDialog->exitModalState(0);
                targetDialog->setLookAndFeel(nullptr);
                targetDialog.reset();
            }
        }

        void itemDropped(const SourceDetails& details) override
        {
            dragOver = false;
            repaint();
            if (targetDialog != nullptr) return;
            const int requested = dusk::sequencer::targetChoiceForParameter(
                details.description.toString().fromFirstOccurrenceOf(
                    sequencerTargetDragPrefix, false, false));
            if (isEnv())
            {
                if (!processor.isEnvelopeTargetAssigned(requested) && !processor.addEnvelopeTarget(requested))
                    showTargetNotice("Envelope destination unavailable or all 16 slots are occupied.");
                repaint(); return;
            }
            using dca::targetOwnership::DropKind;
            const auto plan = processor.planSequencerTargetDrop(requested, bankIndex);
            switch (plan.kind)
            {
                case DropKind::unchanged: return;
                case DropKind::full:
                    showTargetNotice("SEQ " + juce::String(bankIndex + 1)
                        + " has no free target slots. No target assignments were changed.");
                    return;
                case DropKind::move: confirmTargetMove(requested, plan.source); return;
                case DropKind::add:
                    if (!processor.commitSequencerTargetDrop(requested, bankIndex, plan.source))
                        showTargetNotice("The target assignments changed. Please drop the parameter again.");
                    repaint();
                    return;
                default:
                    if (requested > 0) showTargetNotice("The target assignments are invalid. No target was changed.");
                    return;
            }
        }

        void paint(juce::Graphics& graphics) override
        {
            const bool bankDimmed = sequencerDimmed(*this);
            const auto dimInk = [bankDimmed](juce::Colour colour)
            { return bankDimmed ? colour.withMultipliedAlpha(sequencerDisabledOpacity) : colour; };
            graphics.setColour(dimInk(duskTheme::ink(*this, juce::Colour(0xff10151a))));
            graphics.fillRoundedRectangle(getLocalBounds().toFloat(), 5.0f);
            graphics.setColour(dimInk(dragOver
                ? listColour().brighter(0.25f)
                : listColour().withAlpha(0.65f)));
            graphics.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f),
                                           5.0f, dragOver ? 2.0f : 1.0f);
            graphics.setColour(bankDimmed ? sequencerDisabledText(*this) : duskTheme::ink(*this, knobLabelColour));
            graphics.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            graphics.drawText(isEnv() ? "ENV TARGETS" : "TARGETS", 5, 3, getWidth() - 10, 14,
                              juce::Justification::centred);
            graphics.setColour(dimInk(duskTheme::ink(*this, knobIndicatorColour)));
            graphics.setFont(juce::FontOptions(12.5f, juce::Font::bold));
            if (!isEnv()) graphics.drawText("!!!", randomButtonBounds(),
                              juce::Justification::centred, false);
            const auto slots = assignedSlots();
            const auto depthColour = getThemeAccent();
            if (slots.empty())
            {
                graphics.setColour(bankDimmed ? sequencerDisabledText(*this) : duskTheme::ink(*this, knobLabelColour).darker(0.25f));
                graphics.setFont(juce::FontOptions(10.5f));
                graphics.drawFittedText("DROP PARAMETER LABELS HERE",
                    8, 28, getWidth() - 16, getHeight() - 36,
                    juce::Justification::centred, 2);
                return;
            }
            const int visibleRows = juce::jmax(1, (getHeight() - 20) / rowHeight);
            const int maximumFirst = juce::jmax(
                0, static_cast<int>(slots.size()) - visibleRows);
            firstVisibleRow = juce::jlimit(0, maximumFirst, firstVisibleRow);
            for (int visibleRow = 0;
                 visibleRow < visibleRows
                    && firstVisibleRow + visibleRow
                        < static_cast<int>(slots.size());
                 ++visibleRow)
            {
                const int slot = slots[static_cast<size_t>(
                    firstVisibleRow + visibleRow)];
                const int y = 20 + visibleRow * rowHeight;
                const bool isEnabled = enabledForSlot(slot);
                graphics.setColour(dimInk(isEnabled
                                             ? listColour().withAlpha(0.18f)
                                             : duskTheme::ink(*this, juce::Colour(0xff171c21))));
                graphics.fillRoundedRectangle(4.0f, static_cast<float>(y),
                    static_cast<float>(getWidth() - 8),
                    static_cast<float>(rowHeight - 2), 2.5f);
                graphics.setColour(dimInk(isEnabled ? listColour()
                                             : duskTheme::ink(*this, knobTrackColour)));
                graphics.fillEllipse(8.0f, static_cast<float>(y + 6), 6.0f, 6.0f);

                const float rowAlpha = isEnabled ? 1.0f : 0.42f;
                for (const bool phaseDial : { false, true })
                {
                    if (isEnv() && phaseDial) continue;
                    const auto knob = dialBounds(visibleRow, phaseDial).toFloat();
                    graphics.setColour(dimInk(duskTheme::ink(*this, juce::Colour(0xff090c0f)).withMultipliedAlpha(
                        rowAlpha)));
                    graphics.fillEllipse(knob);
                    graphics.setColour(dimInk(depthColour.withAlpha(
                        0.42f * rowAlpha)));
                    graphics.drawEllipse(knob.reduced(0.5f), 1.0f);
                    const float amount = dialValue(slot, phaseDial);
                    if (isEnv() ? std::abs(amount-0.5f)>0.0001f : amount > 0.0001f)
                    {
                        constexpr float startAngle =
                            juce::MathConstants<float>::pi * 1.20f;
                        constexpr float arcLength =
                            juce::MathConstants<float>::pi * 1.60f;
                        juce::Path arc;
                        const auto arcBounds = knob.reduced(2.5f);
                        arc.addCentredArc(
                            arcBounds.getCentreX(), arcBounds.getCentreY(),
                            arcBounds.getWidth() * 0.5f,
                            arcBounds.getHeight() * 0.5f, 0.0f,
                            isEnv()?startAngle+arcLength*juce::jmin(0.5f,amount):startAngle,
                            startAngle + arcLength * (isEnv()?juce::jmax(0.5f,amount):amount), true);
                        graphics.setColour(dimInk(depthColour.withAlpha(
                            0.90f * rowAlpha)));
                        graphics.strokePath(
                            arc, juce::PathStrokeType(
                                1.7f, juce::PathStrokeType::curved,
                                juce::PathStrokeType::rounded));
                    }

                }
                graphics.setColour(bankDimmed ? sequencerDisabledText(*this)
                    : (isEnabled ? duskTheme::ink(*this, knobValueColour)
                                 : duskTheme::ink(*this, knobLabelColour).darker(0.35f)));
                graphics.setFont(juce::FontOptions(10.5f,
                    isEnabled ? juce::Font::bold : juce::Font::plain));
                graphics.drawFittedText(dusk::sequencer::activeTargetName(
                        choiceForSlot(slot),
                        juce::roundToInt(processor.parameters.getRawParameterValue("filter1Architecture")->load()),
                        juce::roundToInt(processor.parameters.getRawParameterValue("filter2Architecture")->load()),
                        juce::roundToInt(processor.parameters.getRawParameterValue("filter1Type")->load()),
                        juce::roundToInt(processor.parameters.getRawParameterValue("filter2Type")->load())), isEnv()?38:58, y + 1, getWidth() - (isEnv()?61:81),
                    rowHeight - 4, juce::Justification::centredLeft, 1);
                graphics.setColour(dimInk(duskTheme::ink(*this, knobLabelColour)));
                const float closeX = static_cast<float>(getWidth() - 12);
                const float closeY = static_cast<float>(y)
                                   + 0.5f * static_cast<float>(rowHeight - 2);
                graphics.drawLine(closeX - 3.0f, closeY - 3.0f,
                                  closeX + 3.0f, closeY + 3.0f, 1.25f);
                graphics.drawLine(closeX + 3.0f, closeY - 3.0f,
                                  closeX - 3.0f, closeY + 3.0f, 1.25f);
            }
            if (canScrollUp())
            {
                graphics.setColour(dimInk(listColour()));
                const auto bounds = scrollUpBounds().toFloat();
                const auto centre = bounds.getCentre();
                graphics.drawLine(centre.x - 4.0f, centre.y + 2.0f,
                                  centre.x, centre.y - 2.0f, 1.6f);
                graphics.drawLine(centre.x, centre.y - 2.0f,
                                  centre.x + 4.0f, centre.y + 2.0f, 1.6f);
            }
            if (canScrollDown())
            {
                graphics.setColour(dimInk(listColour()));
                const auto bounds = scrollDownBounds().toFloat();
                const auto centre = bounds.getCentre();
                graphics.drawLine(centre.x - 4.0f, centre.y - 2.0f,
                                  centre.x, centre.y + 2.0f, 1.6f);
                graphics.drawLine(centre.x, centre.y + 2.0f,
                                  centre.x + 4.0f, centre.y - 2.0f, 1.6f);
            }
        }

        void mouseDown(const juce::MouseEvent& event) override
        {
            if (event.mods.isMiddleButtonDown())
            {
                resetDial(event, true);
                return;
            }
            if (!event.mods.isLeftButtonDown()) return;
            if (!isEnv() && randomButtonBounds().contains(event.getPosition()))
            {
                randomiseTargets();
                return;
            }
            if (canScrollUp() && scrollUpBounds().contains(event.getPosition()))
            {
                --firstVisibleRow;
                repaint();
                return;
            }
            if (canScrollDown()
                && scrollDownBounds().contains(event.getPosition()))
            {
                ++firstVisibleRow;
                repaint();
                return;
            }
            if (event.y < 20)
                return;
            const int row = (event.y - 20) / rowHeight + firstVisibleRow;
            const auto slots = assignedSlots();
            if (! juce::isPositiveAndBelow(row,
                                           static_cast<int>(slots.size())))
                return;
            const int slot = slots[static_cast<size_t>(row)];
            const int visibleRow = row - firstVisibleRow;
            const int dial = dialAt(visibleRow, event.getPosition());
            if (dial >= 0)
            {
                draggingPhase = dial == 1;
                draggedDialParameter = dialParameter(slot, draggingPhase);
                if (draggedDialParameter != nullptr)
                {
                    dragStartDialValue = dialValue(slot, draggingPhase);
                    dragStartY = event.y;
                    dialDragSensitivity = event.mods.isShiftDown() ? 600.0f : 120.0f;
                    draggedDialParameter->beginChangeGesture();
                }
            }
            else if (dialBounds(visibleRow, false).contains(event.getPosition())
                     || (!isEnv() && dialBounds(visibleRow, true).contains(event.getPosition())))
                return; // Empty corners are neither the knob nor the target row.
            else if (event.x >= getWidth() - 24)
                { if (isEnv()) processor.removeEnvelopeTarget(slot); else processor.removeSequencerTarget(bankIndex, slot); }
            else
                setParameterActualValue(enabled[static_cast<size_t>(slot)],
                                        enabledForSlot(slot) ? 0.0f : 1.0f);
            repaint();
        }

        void mouseDrag(const juce::MouseEvent& event) override
        {
            if (draggedDialParameter == nullptr)
                return;

            float value = juce::jlimit(
                0.0f, 1.0f,
                dragStartDialValue
                    + static_cast<float>(dragStartY - event.y) / dialDragSensitivity);
            if (isEnv())
                value=static_cast<float>(dca::centreDetent::snap(value,0.5,
                    draggedDialParameter->getValue(),value,0.5,
                    dialDragSensitivity>120?dca::centreDetent::Interaction::fineDrag:dca::centreDetent::Interaction::drag));
            draggedDialParameter->setValueNotifyingHost(
                draggedDialParameter->convertTo0to1(value));
            setDialTooltip(draggedDialParameter->convertFrom0to1(draggedDialParameter->getValue()), draggingPhase);
            repaint();
        }

        void mouseUp(const juce::MouseEvent&) override
        {
            if (draggedDialParameter != nullptr)
            {
                draggedDialParameter->endChangeGesture();
                draggedDialParameter = nullptr;
            }
        }

        void mouseDoubleClick(const juce::MouseEvent& event) override
        {
            if (event.mods.isLeftButtonDown() && !event.mods.isMiddleButtonDown() && !event.mods.isRightButtonDown())
                resetDial(event, false);
        }

        void resetDial(const juce::MouseEvent& event, bool init)
        {
            if (! isEnabled())
                return;
            const int row = (event.y - 20) / rowHeight + firstVisibleRow;
            const auto slots = assignedSlots();
            if (event.y < 20
                || ! juce::isPositiveAndBelow(
                    row, static_cast<int>(slots.size())))
                return;

            const int visibleRow = row - firstVisibleRow;
            const int dial = dialAt(visibleRow, event.getPosition());
            if (dial < 0)
                return;
            const bool phaseDial = dial == 1;
            const int slot = slots[static_cast<size_t>(row)];
            auto* parameter = dialParameter(slot, phaseDial);
            if (parameter == nullptr)
                return;
            if (draggedDialParameter != nullptr)
            {
                draggedDialParameter->endChangeGesture();
                draggedDialParameter = nullptr;
            }
            const auto saved = init ? std::optional<float>{}
                : processor.getSavedParameterValue(phaseDial
                    ? dusk::sequencer::targetPhaseParameterId(slot, bankIndex)
                    : depthId(slot));
            const float value = saved.value_or(parameter->convertFrom0to1(parameter->getDefaultValue()));
            setParameterActualValue(parameter, value);
            setDialTooltip(parameter->convertFrom0to1(
                parameter->getValue()), phaseDial);
            repaint();
        }

        void mouseMove(const juce::MouseEvent& event) override
        {
            if (!isEnv() && randomButtonBounds().contains(event.getPosition()))
            {
                setMouseCursor(juce::MouseCursor::PointingHandCursor);
                const auto tooltip =
                    "Randomise target assignments, enabled states and individual Depths";
                setName("Randomise Targets");
                setTooltip(tooltip);
                if (showHelp != nullptr)
                    showHelp(parameterHelp("Randomise Targets", tooltip));
                return;
            }
            if ((canScrollUp()
                    && scrollUpBounds().contains(event.getPosition()))
                || (canScrollDown()
                    && scrollDownBounds().contains(event.getPosition())))
            {
                setMouseCursor(juce::MouseCursor::PointingHandCursor);
                const bool upwards = scrollUpBounds().contains(
                    event.getPosition());
                const auto tooltip = upwards ? "Show earlier targets"
                                             : "Show later targets";
                setName("Targets");
                setTooltip(tooltip);
                if (showHelp != nullptr)
                    showHelp(parameterHelp("Targets", tooltip));
                return;
            }

            const int row = (event.y - 20) / rowHeight + firstVisibleRow;
            const auto slots = assignedSlots();
            const int visibleRow = row - firstVisibleRow;
            if (event.y >= 20
                && juce::isPositiveAndBelow(
                    row, static_cast<int>(slots.size()))
                && dialAt(visibleRow, event.getPosition()) >= 0)
            {
                setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
                const bool phaseDial = dialAt(visibleRow, event.getPosition()) == 1;
                setDialTooltip(dialValue(slots[static_cast<size_t>(row)], phaseDial), phaseDial);
            }
            else
            {
                setMouseCursor(juce::MouseCursor::NormalCursor);
                setName("Targets");
                setTooltip(isEnv()?"Drop an effect parameter here. Bipolar target Depth.":"Drop a parameter label here. Left dial: Depth; right dial: Phase.");
                if (showHelp != nullptr)
                    showHelp(parameterHelp("Targets", getTooltip()));
            }
        }

        void mouseWheelMove(const juce::MouseEvent& event,
                            const juce::MouseWheelDetails& wheel) override
        {
            const auto slots = assignedSlots();
            const int row = (event.y - 20) / rowHeight + firstVisibleRow;
            const int visibleRow = row - firstVisibleRow;
            if (event.y >= 20
                && juce::isPositiveAndBelow(
                    row, static_cast<int>(slots.size()))
                && dialAt(visibleRow, event.getPosition()) >= 0)
            {
                const bool phaseDial = dialAt(visibleRow, event.getPosition()) == 1;
                auto* parameter = dialParameter(slots[static_cast<size_t>(row)], phaseDial);
                if (parameter != nullptr)
                {
                    float value = juce::jlimit(
                        0.0f, 1.0f,
                        parameter->convertFrom0to1(parameter->getValue())
                            + wheel.deltaY * (event.mods.isShiftDown() ? 0.024f : 0.12f));
                    if (isEnv()) value=static_cast<float>(dca::centreDetent::snap(value,0.5,
                        parameter->getValue(),value,0.5,dca::centreDetent::Interaction::wheel));
                    parameter->beginChangeGesture();
                    parameter->setValueNotifyingHost(
                        parameter->convertTo0to1(value));
                    parameter->endChangeGesture();
                    setDialTooltip(parameter->convertFrom0to1(parameter->getValue()), phaseDial);
                    repaint();
                }
                return;
            }

            const int visibleRows = juce::jmax(1, (getHeight() - 20) / rowHeight);
            const int maximumFirst = juce::jmax(
                0, static_cast<int>(slots.size()) - visibleRows);
            firstVisibleRow = juce::jlimit(
                0, maximumFirst,
                firstVisibleRow + (wheel.deltaY > 0.0f ? -1 : 1));
            repaint();
        }

    private:
        bool isEnv() const noexcept { return bankIndex == dusk::sequencer::envBank; }
        juce::Colour listColour() const noexcept { return isEnv()?processor.envelopeColour():processor.sequencerColour(bankIndex); }
        juce::String choiceId(int slot) const { return isEnv()?dusk::sequencer::envTargetId(slot):dusk::sequencer::targetParameterId(slot,bankIndex); }
        juce::String depthId(int slot) const { return isEnv()?dusk::sequencer::envTargetDepthId(slot):dusk::sequencer::targetDepthParameterId(slot,bankIndex); }
        juce::String enabledId(int slot) const { return isEnv()?dusk::sequencer::envTargetEnabledId(slot):dusk::sequencer::targetEnabledParameterId(slot,bankIndex); }

        void showTargetNotice(const juce::String& message)
        {
            openTargetDialog(isEnv()?"Envelope Targets":"Sequencer Targets", message, -1, {});
        }

        void confirmTargetMove(int choice, dca::targetOwnership::Location source)
        {
            const auto from = "SEQ " + juce::String(source.bank + 1);
            const auto to = "SEQ " + juce::String(bankIndex + 1);
            openTargetDialog("Move sequencer target?",
                dusk::sequencer::targetName(choice) + " is already assigned to " + from
                    + ".\n\nWould you like to move it to " + to + "?", choice, source);
        }

        void openTargetDialog(const juce::String& title, const juce::String& message,
                              int choice, dca::targetOwnership::Location source)
        {
            if (closingTargetList || targetDialog != nullptr) return;
            // Anchor the dialog to the entire plugin GUI, not the TARGETS list.
            auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
            auto* anchor = editor != nullptr ? static_cast<juce::Component*>(editor)
                                             : getTopLevelComponent();
            targetDialog = std::make_unique<juce::AlertWindow>(title, message,
                juce::AlertWindow::WarningIcon, anchor);
            targetDialog->setLookAndFeel(&getLookAndFeel());
            if (choice > 0)
            {
                targetDialog->addButton("Keep in SEQ " + juce::String(source.bank + 1), 0,
                    juce::KeyPress(juce::KeyPress::escapeKey, 0, 0),
                    juce::KeyPress(juce::KeyPress::returnKey, 0, 0));
                targetDialog->addButton("Move to SEQ " + juce::String(bankIndex + 1), 1);
            }
            else
                targetDialog->addButton("OK", 0, juce::KeyPress(juce::KeyPress::escapeKey, 0, 0),
                    juce::KeyPress(juce::KeyPress::returnKey, 0, 0));
            // Centre after the message and buttons have established the final size.
            targetDialog->centreAroundComponent(anchor, targetDialog->getWidth(),
                                               targetDialog->getHeight());
            const juce::Component::SafePointer<TargetList> safeThis(this);
            targetDialog->enterModalState(true, juce::ModalCallbackFunction::create(
                [safeThis, choice, source](int result)
                {
                    auto* list = safeThis.getComponent();
                    if (list == nullptr || list->closingTargetList || list->targetDialog == nullptr) return;
                    list->targetDialog->setLookAndFeel(nullptr);
                    list->targetDialog.reset();
                    if (result == 1 && choice > 0)
                    {
                        if (!list->processor.commitSequencerTargetDrop(choice, list->bankIndex, source))
                            list->showTargetNotice("The target assignments changed or the destination is full. No target was moved.");
                        list->repaint();
                    }
                }), false);
        }

        void randomiseTargets()
        {
            processor.randomiseSequencerTargets(bankIndex);
            firstVisibleRow = 0;
            repaint();
            if (showHelp != nullptr)
                showHelp("RANDOMISE TARGETS\nTarget assignments, enabled states and individual Depths were randomised using unassigned parameters.");
        }

        juce::Rectangle<int> randomButtonBounds() const
        {
            return { 0, 2, 24, 16 };
        }

        int choiceForSlot(int slot) const
        {
            auto* parameter = choices[static_cast<size_t>(slot)];
            return parameter != nullptr ? juce::roundToInt(
                parameter->convertFrom0to1(parameter->getValue())) : 0;
        }

        bool enabledForSlot(int slot) const
        {
            auto* parameter = enabled[static_cast<size_t>(slot)];
            return parameter != nullptr
                && parameter->convertFrom0to1(parameter->getValue()) >= 0.5f;
        }

        juce::RangedAudioParameter* dialParameter(int slot, bool phaseDial) const
        {
            return phaseDial ? phases[static_cast<size_t>(slot)] : depths[static_cast<size_t>(slot)];
        }

        float dialValue(int slot, bool phaseDial) const
        {
            auto* parameter = dialParameter(slot, phaseDial);
            return parameter != nullptr
                ? juce::jlimit(0.0f, 1.0f, parameter->convertFrom0to1(parameter->getValue()))
                : (phaseDial ? 0.0f : 1.0f);
        }

        juce::Rectangle<int> dialBounds(int visibleRow, bool phaseDial) const
        {
            return { phaseDial ? 38 : 18, 21 + visibleRow * rowHeight, 16, 16 };
        }

        int dialAt(int visibleRow, juce::Point<int> pos) const
        {
            for (const bool phaseDial : { false, true })
            {
                if (isEnv() && phaseDial) continue;
                const auto delta = pos.toFloat() - dialBounds(visibleRow, phaseDial).toFloat().getCentre();
                if (delta.x * delta.x + delta.y * delta.y <= 64.0f)
                    return phaseDial ? 1 : 0;
            }
            return -1;
        }

        void setDialTooltip(float value, bool phaseDial)
        {
            const auto name = phaseDial ? "Target Phase" : "Target Depth";
            const auto tooltip = phaseDial
                ? "Shift this target's position in the sequence ("
                    + juce::String(juce::roundToInt(value * 360.0f)) + juce::String::fromUTF8("\xc2\xb0") + ")"
                : "Modulation amount (" + juce::String(juce::roundToInt(isEnv()?value*200.0f-100.0f:value*100.0f)) + "%)";
            setName(name);
            setTooltip(tooltip);
            if (showHelp != nullptr)
                showHelp(parameterHelp(name, tooltip));
        }

        std::vector<int> assignedSlots() const
        {
            std::vector<int> result;
            for (int slot = 0; slot < dusk::sequencer::targetSlotCount;
                 ++slot)
                if (choiceForSlot(slot) > 0)
                    result.push_back(slot);
            return result;
        }

        int visibleRowCount() const
        {
            return juce::jmax(1, (getHeight() - 20) / rowHeight);
        }

        bool canScrollUp() const
        {
            return firstVisibleRow > 0;
        }

        bool canScrollDown() const
        {
            return firstVisibleRow + visibleRowCount()
                < static_cast<int>(assignedSlots().size());
        }

        juce::Rectangle<int> scrollUpBounds() const
        {
            return { getWidth() - 22, 1, 20, 18 };
        }

        juce::Rectangle<int> scrollDownBounds() const
        {
            return { getWidth() - 22, getHeight() - 14, 20, 13 };
        }

        DuskAudioProcessor& processor;
        const int bankIndex;
        std::function<void(const juce::String&)> showHelp;
        std::function<juce::Colour()> getThemeAccent;
        std::array<juce::RangedAudioParameter*,
                   dusk::sequencer::targetSlotCount> choices {};
        std::array<juce::RangedAudioParameter*,
                   dusk::sequencer::targetSlotCount> enabled {};
        std::array<juce::RangedAudioParameter*,
                   dusk::sequencer::targetSlotCount> depths {}, phases {};
        bool draggingPhase = false;
        juce::RangedAudioParameter* draggedDialParameter = nullptr;
        float dragStartDialValue = 1.0f;
        int dragStartY = 0;
        float dialDragSensitivity = 120.0f;
        bool dragOver = false;
        bool closingTargetList = false;
        std::unique_ptr<juce::AlertWindow> targetDialog;
        int firstVisibleRow = 0;
        static constexpr int rowHeight = 20;
    };

    class EnvelopeGraph final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit EnvelopeGraph(DuskAudioProcessor& p):processor(p)
        {
            setName("Envelope display");
            setTooltip("Detector input and smoothed envelope over the last 1.28 seconds (read only)");
            setMouseCursor(juce::MouseCursor::NormalCursor);
        }
        void refresh()
        {
            const auto next = processor.envelopeDisplay();
            const bool active = processor.isEnvelopeEffective();
            const bool missing = processor.parameters.getRawParameterValue("envExternal")->load() >= 0.5f
                && !processor.isEnvelopeExternalAvailable();
            if (next == history && active == displayedActive && missing == displayedMissing) return;
            history = next;
            displayedActive = active;
            displayedMissing = missing;
            repaint();
        }
        void paint(juce::Graphics& g) override
        {
            auto area=getLocalBounds().toFloat().reduced(1.0f);
            const auto& palette=processor.componentPalette();
            g.setColour(duskTheme::colour(palette,duskTheme::gridBackground));
            g.fillRoundedRectangle(area,4.0f);
            g.setColour(duskTheme::colour(palette,duskTheme::gridLine).withAlpha(0.55f));
            for(int i=1;i<4;++i) g.drawHorizontalLine(juce::roundToInt(area.getY()+area.getHeight()*i/4.0f),area.getX(),area.getRight());
            for(bool smooth:{false,true})
            {
                juce::Path path;
                for(size_t i=0;i<history.size();++i)
                {
                    const auto word=history[i];
                    const float v=static_cast<float>(smooth?(word&65535u):(word>>16))/65535.0f;
                    const float x=area.getX()+area.getWidth()*static_cast<float>(i)/static_cast<float>(history.size()-1);
                    const float y=area.getBottom()-1.0f-v*(area.getHeight()-2.0f);
                    if(i==0) path.startNewSubPath(x,y); else path.lineTo(x,y);
                }
                g.setColour(duskTheme::colour(palette,smooth?duskTheme::envelopeTrace:duskTheme::envelopeInput));
                g.strokePath(path,juce::PathStrokeType(smooth?1.5f:1.0f));
            }
            if (!displayedActive)
            {
                g.setFont(juce::FontOptions(10.5f));
                g.setColour(duskTheme::colour(palette,duskTheme::text));
                g.drawText(displayedMissing?"NO SIDECHAIN INPUT":"ENV OFF",
                    getLocalBounds(),juce::Justification::centred);
            }
        }
    private:
        DuskAudioProcessor& processor;
        std::array<std::uint32_t, dusk::envelope::historySize> history {};
        bool displayedActive = false, displayedMissing = false;
    };

    SequencerPanel(DuskAudioProcessor& audioProcessor,
                   LookAndFeel& sharedLookAndFeel,
                   std::function<void(juce::Graphics&, juce::Rectangle<float>)> surroundPainter,
                   std::function<void(const juce::String&)> helpCallback,
                   std::function<juce::Colour()> themeAccentProvider, int bank)
        : processor(audioProcessor), bankIndex(bank),
          paintSurround(std::move(surroundPainter)),
          showHelp(std::move(helpCallback)),
          grid(audioProcessor, sharedLookAndFeel, patternMenuLookAndFeel, showHelp, bankIndex),
          targets(audioProcessor, showHelp, themeAccentProvider, bankIndex),
          envTargets(audioProcessor, showHelp, std::move(themeAccentProvider), dusk::sequencer::envBank),
          envGraph(audioProcessor)
    {
        setLookAndFeel(&sharedLookAndFeel);
        patternMenuLookAndFeel.setThemePalette(sharedLookAndFeel.getThemePalette());
        addMouseListener(this, true);
        addAndMakeVisible(grid);
        addAndMakeVisible(targets);
        addChildComponent(envTargets);
        addChildComponent(envGraph);
        // ENV view selection is independent of the shared ENV power parameter.
        dca::compactRadio::configure(envViewButton);
        envViewButton.getProperties().set("sequencerBankSelector", true);
        envViewButton.setButtonText("ENV");
        envViewButton.setName("Envelope");
        envViewButton.setTooltip("Show the envelope follower; sequencers and Gate continue running");
        envViewButton.setClickingTogglesState(false);
        envViewButton.onClick=[this] { if(onEnvViewChanged) onEnvViewChanged(!envView); };
        addAndMakeVisible(envViewButton);
        envPowerButton.setName("Envelope Power");
        envPowerButton.setTooltip("Enable the signal-driven envelope follower");
        envPowerButton.setClickingTogglesState(true);
        envPowerButton.getProperties().set("statusLedOnly",true);
        envPowerButton.getProperties().set("ledDiameter",8.0f);
        envPowerButton.getProperties().set("sequencerBankPower",true);
        envPowerButton.getProperties().set("activeColour",powerLedColour.toString());
        envPowerButton.getProperties().set("midiLearnId","envEnabled");
        envPowerButton.getProperties().set("envDragId","envEnabled");
        addAndMakeVisible(envPowerButton);
        envPowerAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"envEnabled",envPowerButton);
        envSource.setName("Envelope Source");
        envSource.setTooltip("Detect the main input (INT) or external sidechain (EXT)");
        envSource.setClickingTogglesState(true);
        envSource.setButtonText("INT");
        envSource.getProperties().set("standardTextButton",true);
        envSource.getProperties().set("yellowActive",true);
        envSource.getProperties().set("midiLearnId","envExternal");
        envSource.getProperties().set("envDragId","envExternal");
        addChildComponent(envSource);
        envSourceAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"envExternal",envSource);
        const std::array<const char*,6> envCaption {"SENS","ATT","REL","HP","LP","DEPTH"};
        const std::array<const char*,6> envNames {"Envelope Sensitivity","Envelope Attack","Envelope Release","Envelope Detection High-Pass","Envelope Detection Low-Pass","Envelope Depth"};
        const std::array<const char*,6> envHelp {"Adjust the detector input level",
            "Time for the envelope to rise","Time for the envelope to fall",
            "Remove low frequency detector content; 20 Hz bypasses",
            "Remove high frequency detector content; 20 kHz bypasses",
            "Bipolar overall modulation strength"};
        for(size_t i=0;i<envKnobs.size();++i)
        {
            const juce::String id=envIds[i];
            auto& k=envKnobs[i]; auto& label=envLabels[i];
            auto* param=processor.parameters.getParameter(id);
            const auto range=param->getNormalisableRange();
            configureKnob(k,range.start,range.end,range.interval);
            k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,59,18);
            k.setName(envNames[i]); k.setTooltip(envHelp[i]);
            label.setName(envNames[i]); label.setText(envCaption[i],juce::dontSendNotification);
            label.setJustificationType(juce::Justification::centred);
            label.setFont(juce::FontOptions(10.5f,juce::Font::bold));
            label.fixedCaptionWidth=true;
            label.parameterIdProvider=[id]{return id;};
            label.setTooltip(envHelp[i]);
            addChildComponent(k); addChildComponent(label);
            envAttachments[i]=makeSliderAttachment(id,k);
            if (i==3 || i==4)
            {
                k.textFromValueFunction=[](double v) { return v>=1000 ? juce::String(v/1000.0, v>=10000?1:2)+" kHz" : juce::String(v,0)+" Hz"; };
                k.valueFromTextFunction=[](const juce::String& text) { return static_cast<double>(text.getFloatValue())*(text.containsIgnoreCase("kHz")?1000.0:1.0); };
                k.updateText();
            }
            configureSavedReset(k,id);
        }
        setEnvView(false);
        for (int choice = 0; choice < 3; ++choice)
        {
            auto& button = bankButtons[static_cast<size_t>(choice)];
            dca::compactRadio::configure(button);
            button.getProperties().set("sequencerBankSelector", true);
            button.setButtonText("SEQ " + juce::String(choice + 1));
            button.setName("Sequencer " + juce::String(choice + 1));
            button.setTooltip("Select the sequencer to edit; enabled sequencers run together");
            button.setClickingTogglesState(false);
            button.setToggleState(choice == bankIndex, juce::dontSendNotification);
            button.onClick = [this, choice] { if (onBankSelected != nullptr) onBankSelected(choice); };
            addAndMakeVisible(button);

            auto& power = bankPowerButtons[static_cast<size_t>(choice)];
            power.setButtonText({});
            power.setName("Sequencer " + juce::String(choice + 1) + " Power");
            power.setTooltip("Enable or disable modulation for sequencer " + juce::String(choice + 1));
            power.setClickingTogglesState(true);
            power.getProperties().set("statusLedOnly", true);
            power.getProperties().set("sequencerBankPower", true);
            power.getProperties().set("activeColour", powerLedColour.toString());
            power.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerEnabled", choice));
            addAndMakeVisible(power);
        }
        const std::array<juce::Component*, 37> components
        {{ &hostSync, &bipolarButton,
           &animateButton, &gateModeButtons[0], &gateModeButtons[1],
           &gateModeButtons[2], &gateModeButtons[3],
           &waveformBox, &userSequenceBox, &directionBox, &directionModeBox,
           &rateSlider, &startSlider, &endSlider, &attackSlider,
           &releaseSlider, &peakSlider, &moveSlider,
           &startLabel, &endLabel, &attackLabel, &releaseLabel,
           &peakLabel, &moveLabel, &shortGateLabel, &longGateLabel,
           &nudgeLeft, &nudgeRight, &gateNudgeLeft, &gateNudgeRight,
           &rangeLinkButton,
           &shortGateSlider, &longGateSlider, &gateAttackSlider, &gateReleaseSlider,
           &gateAttackLabel, &gateReleaseLabel }};
        for (auto* component : components)
            addAndMakeVisible(component);

        waveformBox.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerWaveform", bankIndex));
        userSequenceBox.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerUserSequence", bankIndex));
        directionBox.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerDirection", bankIndex));
        directionModeBox.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerDirectionMode", bankIndex));
        hostSync.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerHostSync", bankIndex));
        rangeLinkButton.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerRangeLink", bankIndex));
        hostSync.setButtonText("HOST SYNC");
        bipolarButton.setButtonText("UNIPOLAR +");
        animateButton.setButtonText("ANIMATE");
        hostSync.setName("Host Sync");
        bipolarButton.setName("Sequencer Polarity");
        animateButton.setName("Animate");
        waveformBox.setName("Waveform");
        userSequenceBox.setName("User Sequence");
        directionBox.setName("Direction");
        directionModeBox.setName("Direction Mode");
        directionModeBox.setTooltip("Direction Mode: Normal runs continuously; Played runs from the start while MIDI notes are held; Step advances once per MIDI phrase or chord. Env Played runs while the envelope is active; Env Step advances once per envelope trigger (50% on, 45% rearm).");
        rateSlider.setName("Rate");
        startSlider.setName("Start");
        endSlider.setName("End");
        rangeLinkButton.setName("Start / End Link");
        attackSlider.setName("SQ ATT");
        releaseSlider.setName("SQ REL");
        peakSlider.setName("Depth");
        moveSlider.setName("Offset");
        shortGateSlider.setName("Short");
        longGateSlider.setName("Long");
        gateAttackSlider.setName("GT ATT");
        gateReleaseSlider.setName("GT REL");
        grid.setName("Steps");
        targets.setName("Targets");
        for (auto* button : { &hostSync, &bipolarButton,
                              &animateButton })
        {
            button->setClickingTogglesState(true);
            button->setColour(juce::ToggleButton::textColourId,
                              knobLabelColour);
            button->getProperties().set("activeColour",
                                        controlAccentColour.toString());
            button->getProperties().set("sequencerLabelStyle", true);
        }
        hostSync.getProperties().set("activeColour",
                                     juce::Colour(0xffffad42).toString());
        bipolarButton.setClickingTogglesState(false);
        bipolarButton.setToggleState(true, juce::dontSendNotification);
        for (auto* button : { &hostSync, &animateButton, &bipolarButton })
            button->getProperties().set("smallSequencerLed", true);
        const std::array<juce::String, 4> gateModeNames { "INPUT", "EFFECT", "OUTPUT", "OFF" };
        for (std::size_t i = 0; i < gateModeButtons.size(); ++i)
        {
            auto& button = gateModeButtons[i];
            button.setButtonText(gateModeNames[i]);
            button.setName("Gate Mode: " + gateModeNames[i]);
            dca::compactRadio::configure(button);
            button.setClickingTogglesState(false);
            button.getProperties().set("midiLearnId", "sequencerGateMode");
        }
        nudgeLeft.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerStepNudge", bankIndex));
        nudgeRight.getProperties().set("midiLearnId", dusk::sequencer::bankId("sequencerStepNudge", bankIndex));
        gateNudgeLeft.getProperties().set("midiLearnId", "sequencerGateNudge");
        gateNudgeRight.getProperties().set("midiLearnId", "sequencerGateNudge");
        nudgeLeft.setName("Nudge pattern left");
        nudgeRight.setName("Nudge pattern right");
        gateNudgeLeft.setName("Nudge Gates left");
        gateNudgeRight.setName("Nudge Gates right");
        for (auto* button : { &nudgeLeft, &nudgeRight,
                              &gateNudgeLeft, &gateNudgeRight })
            button->setClickingTogglesState(false);
        nudgeLeft.getProperties().set("presetArrowDirection", -1);
        nudgeRight.getProperties().set("presetArrowDirection", 1);
        gateNudgeLeft.getProperties().set("presetArrowDirection", -1);
        gateNudgeRight.getProperties().set("presetArrowDirection", 1);
        for (auto* button : { &nudgeLeft, &nudgeRight,
                              &gateNudgeLeft, &gateNudgeRight })
            button->getProperties().set("compactPresetArrow", true);
        rangeLinkButton.setButtonText({});
        rangeLinkButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        rangeLinkButton.setClickingTogglesState(true);
        rangeLinkButton.getProperties().set("rangeLinkIcon", true);
        rangeLinkButton.getProperties().set("yellowActive", true);
        rangeLinkButton.getProperties().set("compactRangeLink", true);
        rangeLinkButton.getProperties().set("activeColour",
                                             controlAccentColour.toString());
        nudgeLeft.onClick = [this] { grid.nudge(-1); };
        nudgeRight.onClick = [this] { grid.nudge(1); };
        gateNudgeLeft.onClick = [this] { grid.nudgeGates(-1); };
        gateNudgeRight.onClick = [this] { grid.nudgeGates(1); };

        hostSync.setTooltip("Synchronise the sequencer clock to the host tempo");
        bipolarButton.setTooltip(
            "Cycle target movement between Unipolar +, Bipolar and Unipolar -");
        animateButton.setTooltip(
            "Animate assigned controls without changing their stored values");
        animateButton.onClick = [this]
        {
            updateAnimatedControls();
            if (onAnimateChanged != nullptr)
                onAnimateChanged();
        };
        waveformBox.setTooltip("Replace the steps with a generated waveform");
        userSequenceBox.setTooltip("Load a saved user sequence");
        rateSlider.setTooltip("Set the sequencer rate");
        startSlider.setTooltip("Set the first step in the playback range");
        rangeLinkButton.setTooltip("Link Start and End so the range moves without changing length");
        endSlider.setTooltip("Set the last step in the playback range");
        directionBox.setTooltip("Direction: Choose how the sequence traverses its selected range (Forward, Reverse, Bounce, Random or Once). Once plays one pass; Step + Once holds the last step.");
        attackSlider.setTooltip("Smooth the rising edge between sequence steps");
        releaseSlider.setTooltip("Smooth the falling edge between sequence steps");
        peakSlider.setTooltip("Move all steps toward neutral or full scale; 0% restores the original curve");
        moveSlider.setTooltip("Offset the complete sequence up or down");
        nudgeLeft.setTooltip("Move the step values one position left");
        nudgeRight.setTooltip("Move the step values one position right");
        gateNudgeLeft.setTooltip("Move the Gate states one position left");
        gateNudgeRight.setTooltip("Move the Gate states one position right");
        shortGateSlider.setTooltip(
            "Set how much of a step remains open in Short Gate mode");
        longGateSlider.setTooltip(
            "Set how much of a step remains open in Long Gate mode");
        gateAttackSlider.setTooltip("Smooth the opening edge of each Gate pulse; 0 ms opens instantly");
        gateReleaseSlider.setTooltip("Smooth the closing edge of each Gate pulse; 0 ms closes instantly");
        gateModeButtons[0].setTooltip("Gate the input signal before the effect");
        gateModeButtons[1].setTooltip("Gate the effect signal only");
        gateModeButtons[2].setTooltip("Gate the complete output signal");
        gateModeButtons[3].setTooltip("Bypass Gate processing");

        // These headings are painted, so give them invisible help hit areas
        // with the same descriptions as their corresponding controls.
        const std::array<juce::Component*, 1> headingControls
        {{ &rateSlider }};
        for (size_t i = 0; i < headingControls.size(); ++i)
        {
            auto& heading = headingHelpAreas[i];
            auto* control = headingControls[i];
            heading.setName(control->getName());
            if (auto* tooltip = dynamic_cast<juce::TooltipClient*>(control))
                heading.setTooltip(tooltip->getTooltip());
            heading.setInterceptsMouseClicks(true, false);
            addAndMakeVisible(heading);
        }

        const auto configureTargetLabel = [](ParameterDragLabel& label,
                                             const juce::String& text,
                                             const juce::String& parameterId)
        {
            label.setText(text, juce::dontSendNotification);
            label.setName(text);
            label.setJustificationType(juce::Justification::centred);
            label.setFont(juce::Font(juce::FontOptions(
                10.5f, juce::Font::bold)));
            label.setColour(juce::Label::textColourId, knobLabelColour);
            label.setInterceptsMouseClicks(true, false);
            label.parameterIdProvider = [parameterId] { return parameterId; };
            label.setTooltip("Drag " + text
                             + " onto a sequencer target slot");
        };
        configureTargetLabel(startLabel, "START", dusk::sequencer::bankId("sequencerStart", bankIndex));
        configureTargetLabel(endLabel, "END", dusk::sequencer::bankId("sequencerEnd", bankIndex));
        configureTargetLabel(attackLabel, "SQ ATT", dusk::sequencer::bankId("sequencerAttack", bankIndex));
        configureTargetLabel(releaseLabel, "SQ REL", dusk::sequencer::bankId("sequencerRelease", bankIndex));
        configureTargetLabel(peakLabel, "DEPTH", dusk::sequencer::bankId("sequencerPeak", bankIndex));
        configureTargetLabel(moveLabel, "OFFSET", dusk::sequencer::bankId("sequencerMove", bankIndex));
        configureTargetLabel(shortGateLabel, "SHORT",
                             "sequencerGateShortLength");
        configureTargetLabel(longGateLabel, "LONG",
                             "sequencerGateLongLength");
        configureTargetLabel(gateAttackLabel, "GT ATT", "sequencerGateAttack");
        configureTargetLabel(gateReleaseLabel, "GT REL", "sequencerGateRelease");
        gateAttackLabel.setTooltip(gateAttackSlider.getTooltip());
        gateReleaseLabel.setTooltip(gateReleaseSlider.getTooltip());
        startLabel.setTooltip(startSlider.getTooltip());
        endLabel.setTooltip(endSlider.getTooltip());
        attackLabel.setTooltip(attackSlider.getTooltip());
        releaseLabel.setTooltip(releaseSlider.getTooltip());
        peakLabel.setTooltip(peakSlider.getTooltip());
        moveLabel.setTooltip(moveSlider.getTooltip());
        shortGateLabel.setTooltip(shortGateSlider.getTooltip());
        longGateLabel.setTooltip(longGateSlider.getTooltip());

        waveformBox.addItem("Saw", 1);
        waveformBox.addItem("Saw Double", 2);
        waveformBox.addItem("Saw Down", 3);
        waveformBox.addItem("Saw Down Double", 4);
        waveformBox.addItem("Sine", 5);
        waveformBox.addItem("Sine Double", 6);
        waveformBox.addItem("Triangle", 7);
        waveformBox.addItem("Triangle Double", 8);
        waveformBox.addItem("Pulse 25", 9);
        waveformBox.addItem("Pulse 25 Double", 10);
        waveformBox.addItem("Square", 11);
        waveformBox.addItem("Square Double", 12);
        waveformBox.addItem("Pulse 75", 13);
        waveformBox.addItem("Pulse 75 Double", 14);
        waveformBox.setTextWhenNothingSelected("WAVEFORM");
        waveformBox.onChange = [this]
        {
            processor.selectWaveform(waveformBox.getSelectedItemIndex(), true, bankIndex);
            displayedWaveform = processor.getSelectedWaveform(bankIndex);
            grid.repaint();
        };
        displayedWaveform = processor.getSelectedWaveform(bankIndex);
        waveformBox.setSelectedItemIndex(displayedWaveform, juce::dontSendNotification);

        directionBox.addItem("Bounce", 2);
        directionBox.addItem("Forward", 1);
        directionBox.addItem("Once", 6);
        directionModeBox.addItem("Env Played", 2);
        directionModeBox.addItem("Env Step", 3);
        directionModeBox.addItem("Normal", 1);
        directionModeBox.addItem("Played", 4);
        directionModeBox.addItem("Step", 5);
        directionBox.addItem("Random", 5);
        directionBox.addItem("Reverse", 3);
        const std::array<juce::ComboBox*, 4> sequenceBoxes { &waveformBox, &userSequenceBox, &directionBox, &directionModeBox };
        for (auto* box : sequenceBoxes)
        {
            box->setJustificationType(juce::Justification::centred);
            box->setColour(juce::ComboBox::backgroundColourId,
                           juce::Colour(0xff19151f));
            box->setColour(juce::ComboBox::textColourId, knobValueColour);
            box->setColour(juce::ComboBox::outlineColourId, knobTrackColour);
            box->setColour(juce::ComboBox::arrowColourId,
                           knobIndicatorColour);
            box->setScrollWheelEnabled(true);
            box->getProperties().set("compactClosedCombo", true);
        }
        directionAttachment = std::make_unique<dca::SortedChoiceAttachment>(
            *processor.parameters.getParameter(dusk::sequencer::bankId("sequencerDirection", bankIndex)), directionBox, 4, 1);
        directionModeAttachment = std::make_unique<dca::SortedChoiceAttachment>(
            *processor.parameters.getParameter(dusk::sequencer::bankId("sequencerDirectionMode", bankIndex)), directionModeBox);
        hostSyncAttachment = std::make_unique<
            juce::AudioProcessorValueTreeState::ButtonAttachment>(
                processor.parameters, dusk::sequencer::bankId("sequencerHostSync", bankIndex), hostSync);
        for (int choice = 0; choice < 3; ++choice)
        {
            const auto index = static_cast<size_t>(choice);
            bankPowerAttachments[index] = std::make_unique<
                juce::AudioProcessorValueTreeState::ButtonAttachment>(
                    processor.parameters, dusk::sequencer::bankId("sequencerEnabled", choice), bankPowerButtons[index]);
        }
        bankPowerButtons[static_cast<size_t>(bankIndex)].onStateChange = [this]
        {
            updateSequencerControlEnablement();
        };
        updateSequencerControlEnablement();
        auto* bipolarParameter = processor.parameters.getParameter(
            dusk::sequencer::bankId("sequencerBipolar", bankIndex));
        auto* negativeParameter = processor.parameters.getParameter(
            dusk::sequencer::bankId("sequencerUnipolarNegative", bankIndex));
        jassert(bipolarParameter != nullptr && negativeParameter != nullptr);
        if (bipolarParameter != nullptr && negativeParameter != nullptr)
        {
            bipolarModeAttachment = std::make_unique<juce::ParameterAttachment>(
                *bipolarParameter,
                [this](float)
                {
                    if (! updatingPolarityParameters)
                        syncPolarityFromParameters();
                }, nullptr);
            negativeModeAttachment = std::make_unique<juce::ParameterAttachment>(
                *negativeParameter,
                [this](float)
                {
                    if (! updatingPolarityParameters)
                        syncPolarityFromParameters();
                }, nullptr);
            bipolarButton.onClick = [this] { cyclePolarityMode(); };
            bipolarModeAttachment->sendInitialUpdate();
            negativeModeAttachment->sendInitialUpdate();
            syncPolarityFromParameters();
        }
        rangeLinkAttachment = std::make_unique<
            juce::AudioProcessorValueTreeState::ButtonAttachment>(
                processor.parameters, dusk::sequencer::bankId("sequencerRangeLink", bankIndex), rangeLinkButton);
        if (auto* gateModeParameter = processor.parameters.getParameter(
                "sequencerGateMode"))
        {
            gateModeAttachment = std::make_unique<juce::ParameterAttachment>(
                *gateModeParameter,
                [this](float)
                {
                    if (! updatingGateModeParameter)
                        syncGateModeFromParameter();
                }, nullptr);
            for (std::size_t i = 0; i < gateModeButtons.size(); ++i)
                gateModeButtons[i].onClick = [this, i] { selectGateMode(static_cast<int>(i)); };
            gateModeAttachment->sendInitialUpdate();
            syncGateModeFromParameter();
        }

        configureKnob(rateSlider, 0.0, 13.0, 1.0);
        configureKnob(startSlider, 1.0, 31.0, 1.0);
        configureKnob(endSlider, 2.0, 32.0, 1.0);
        configureKnob(attackSlider, 0.0, 1.0, 0.001);
        configureKnob(releaseSlider, 0.0, 1.0, 0.001);
        attackSlider.textFromValueFunction
            = releaseSlider.textFromValueFunction
            = [](double value)
            {
                return juce::String(juce::roundToInt(value * 100.0)) + "%";
            };
        attackSlider.valueFromTextFunction
            = releaseSlider.valueFromTextFunction
            = [](const juce::String& text)
            {
                const double entered = text.getDoubleValue();
                return juce::jlimit(0.0, 1.0,
                                    entered > 1.0 || text.containsChar('%')
                                        ? entered * 0.01 : entered);
            };
        attackSlider.setTextBoxStyle(
            juce::Slider::TextBoxBelow, false, 52, 14);
        releaseSlider.setTextBoxStyle(
            juce::Slider::TextBoxBelow, false, 52, 14);
        configureKnob(shortGateSlider, 0.10, 0.60, 0.01);
        configureKnob(longGateSlider, 0.65, 0.95, 0.01);
        shortGateSlider.setDoubleClickReturnValue(true, 0.50);
        longGateSlider.setDoubleClickReturnValue(true, 0.90);
        for (auto* slider : { &gateAttackSlider, &gateReleaseSlider })
        {
            configureKnob(*slider, 0.0, 100.0, 0.1);
            slider->setDoubleClickReturnValue(true, 2.0);
            slider->textFromValueFunction = [](double value)
            {
                return juce::String(value, std::abs(value - std::round(value)) < 0.0001 ? 0 : 1) + "ms";
            };
            slider->valueFromTextFunction = [](const juce::String& text) { return text.getDoubleValue(); };
        }
        configureKnob(peakSlider, -1.0, 1.0, 0.001);
        configureKnob(moveSlider, -1.0, 1.0, 0.001);
        peakSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 14);
        moveSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 14);
        peakSlider.setScrollWheelEnabled(true);
        moveSlider.setScrollWheelEnabled(true);
        peakSlider.setDoubleClickReturnValue(true, 0.0);
        rateAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerRate", bankIndex), rateSlider);
        startAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerStart", bankIndex), startSlider);
        endAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerEnd", bankIndex), endSlider);
        attackAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerAttack", bankIndex), attackSlider);
        releaseAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerRelease", bankIndex), releaseSlider);
        peakAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerPeak", bankIndex), peakSlider);
        moveAttachment = makeSliderAttachment(dusk::sequencer::bankId("sequencerMove", bankIndex), moveSlider);
        shortGateAttachment = makeSliderAttachment(
            "sequencerGateShortLength", shortGateSlider);
        longGateAttachment = makeSliderAttachment(
            "sequencerGateLongLength", longGateSlider);
        configureSavedReset(rateSlider, dusk::sequencer::bankId("sequencerRate", bankIndex));
        configureSavedReset(startSlider, dusk::sequencer::bankId("sequencerStart", bankIndex));
        configureSavedReset(endSlider, dusk::sequencer::bankId("sequencerEnd", bankIndex));
        configureSavedReset(attackSlider, dusk::sequencer::bankId("sequencerAttack", bankIndex));
        configureSavedReset(releaseSlider, dusk::sequencer::bankId("sequencerRelease", bankIndex));
        configureSavedReset(peakSlider, dusk::sequencer::bankId("sequencerPeak", bankIndex));
        configureSavedReset(moveSlider, dusk::sequencer::bankId("sequencerMove", bankIndex));
        configureSavedReset(shortGateSlider, "sequencerGateShortLength");
        configureSavedReset(longGateSlider, "sequencerGateLongLength");
        gateAttackAttachment = makeSliderAttachment("sequencerGateAttack", gateAttackSlider);
        gateReleaseAttachment = makeSliderAttachment("sequencerGateRelease", gateReleaseSlider);
        configureSavedReset(gateAttackSlider, "sequencerGateAttack");
        configureSavedReset(gateReleaseSlider, "sequencerGateRelease");
        gateAttackSlider.updateText();
        gateReleaseSlider.updateText();
        linkedRangeLength = juce::jmax(
            1, juce::roundToInt(endSlider.getValue()
                               - startSlider.getValue()));
        rangeLinkButton.onClick = [this]
        {
            if (rangeLinkButton.getToggleState())
                linkedRangeLength = juce::jmax(
                    1, juce::roundToInt(endSlider.getValue()
                                       - startSlider.getValue()));
        };
        startSlider.onValueChange = [this]
        {
            if (! rangeLinkButton.getToggleState() || updatingLinkedRange)
                return;
            const juce::ScopedValueSetter<bool> guard(updatingLinkedRange, true);
            const int startValue = juce::roundToInt(startSlider.getValue());
            const int requestedEnd = startValue + linkedRangeLength;
            if (requestedEnd <= dusk::sequencer::stepCount)
                endSlider.setValue(requestedEnd, juce::sendNotificationSync);
            else
                startSlider.setValue(dusk::sequencer::stepCount
                                         - linkedRangeLength,
                                     juce::sendNotificationSync);
        };
        endSlider.onValueChange = [this]
        {
            if (! rangeLinkButton.getToggleState() || updatingLinkedRange)
                return;
            const juce::ScopedValueSetter<bool> guard(updatingLinkedRange, true);
            const int endValue = juce::roundToInt(endSlider.getValue());
            const int requestedStart = endValue - linkedRangeLength;
            if (requestedStart >= 1)
                startSlider.setValue(requestedStart, juce::sendNotificationSync);
            else
                endSlider.setValue(1 + linkedRangeLength,
                                   juce::sendNotificationSync);
        };
        rateSlider.textFromValueFunction = [](double value)
        {
            static const std::array<const char*, 14> names
            { "1/128", "1/64T", "1/64", "1/32T", "1/32", "1/16T",
              "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2T", "1/2", "1/1" };
            return juce::String(names[static_cast<size_t>(juce::jlimit(
                0, 13, juce::roundToInt(value)))]);
        };
        peakSlider.textFromValueFunction = moveSlider.textFromValueFunction
            = [](double value)
            {
                const auto percent = value * 100.0;
                return std::abs(percent) < 0.05
                    ? juce::String("0%")
                    : juce::String(percent, 1) + "%";
            };
        peakSlider.valueFromTextFunction = moveSlider.valueFromTextFunction
            = [](const juce::String& text) { return juce::jlimit(-1.0, 1.0, 0.01 * static_cast<double>(text.getFloatValue())); };
        shortGateSlider.textFromValueFunction
            = longGateSlider.textFromValueFunction
            = [](double value) { return juce::String(value * 100.0, 0) + "%"; };
        attackSlider.updateText();
        releaseSlider.updateText();
        peakSlider.updateText();
        moveSlider.updateText();

        grid.onSaveRequested = [this] { saveUserSequence(); };
        userSequenceBox.setTextWhenNothingSelected("USER");
        userSequenceBox.onChange = [this] { loadSelectedUserSequence(); };
        refreshUserSequences();
        updateAccent();
    }

    ~SequencerPanel() override
    {
        sequenceFileChooser.reset();
        removeMouseListener(this);
        setLookAndFeel(nullptr);
    }

    juce::Colour getAccent() const noexcept { return accent; }
    bool getAnimate() const noexcept
    {
        return animateButton.getToggleState();
    }
    void setAnimate(bool shouldAnimate)
    {
        animateButton.setToggleState(shouldAnimate,
                                     juce::dontSendNotification);
        updateAnimatedControls();
    }
    std::function<void()> onAnimateChanged;
    std::function<void(int)> onBankSelected;
    std::function<void(bool)> onEnvViewChanged;
    void setEnvView(bool enabled)
    {
        envView=enabled;
        envViewButton.setToggleState(enabled,juce::dontSendNotification);
        grid.setVisible(!enabled);
        targets.setEnabled(enabled || sequencerControlsEnabled);
        envTargets.setVisible(enabled); envGraph.setVisible(enabled); envSource.setVisible(enabled);
        for(auto& k:envKnobs) k.setVisible(enabled);
        for(auto& label:envLabels) label.setVisible(enabled);
        if (enabled) envGraph.refresh();
        repaint();
    }
    bool isSequenceChooserActive() const noexcept { return sequenceChooserActive; }

    void refreshComponentTheme(const duskTheme::Palette& palette)
    {
        patternMenuLookAndFeel.setThemePalette(palette);
        updateAccent();
        grid.repaint(); targets.repaint(); envGraph.repaint(); envTargets.repaint(); repaint();
    }

    void updateTargetHighlights()
    {
        const auto update = [this](ParameterDragLabel& label)
        {
            const auto parameterId = label.parameterIdProvider != nullptr
                ? label.parameterIdProvider() : juce::String();
            const int assignedBank = processor.assignedSequencerBank(dusk::sequencer::targetChoiceForParameter(parameterId));
            label.setTargetAppearance(assignedBank >= 0, assignedBank >= 0 ? processor.sequencerColour(assignedBank) : accent);
        };
        update(startLabel);
        update(endLabel);
        update(attackLabel);
        update(releaseLabel);
        update(peakLabel);
        update(moveLabel);
        update(shortGateLabel);
        update(longGateLabel);
        update(gateAttackLabel);
        update(gateReleaseLabel);
        for(auto& label:envLabels) update(label);
    }
    void timerTick()
    {
        if (displayedWaveform != processor.getSelectedWaveform(bankIndex))
        {
            displayedWaveform = processor.getSelectedWaveform(bankIndex);
            waveformBox.setSelectedItemIndex(displayedWaveform, juce::dontSendNotification);
        }
        const auto now = juce::Time::getMillisecondCounter();
        if (now - lastUserRefresh >= 500u && !userSequenceBox.isPopupActive())
        {
            lastUserRefresh = now;
            refreshUserSequences();
        }
        if (displayedUserSequence != processor.getSelectedUserSequence(bankIndex))
        {
            displayedUserSequence = processor.getSelectedUserSequence(bankIndex);
            userSequenceBox.setSelectedItemIndex(userSequenceFiles.indexOf(displayedUserSequence), juce::dontSendNotification);
        }
        updateSequencerControlEnablement();
        if (! updatingPolarityParameters)
            syncPolarityFromParameters();
        if (! updatingGateModeParameter)
            syncGateModeFromParameter();
        if (!envView) grid.repaint();
        targets.repaint();
        if (envView) { envTargets.repaint(); envGraph.refresh(); }
        const auto source=processor.getSequencerAnimatedNormalised("envExternal");
        envSource.setButtonText((getAnimate() && source.has_value()?*source>=0.5f:envSource.getToggleState())?"EXT":"INT");
        if(getAnimate() && source.has_value()) envSource.getProperties().set("animatedToggleState",*source>=0.5f);
        else envSource.getProperties().remove("animatedToggleState");
        envSource.repaint();
        auto& props=envPowerButton.getProperties();
        const auto power=processor.getSequencerAnimatedNormalised("envEnabled");
        if(getAnimate() && power.has_value()) props.set("animatedToggleState",*power>=0.5f);
        else props.remove("animatedToggleState");
        envPowerButton.repaint();
        updateAnimatedControls();
    }

    void paint(juce::Graphics& graphics) override
    {
        if (paintSurround != nullptr)
            paintSurround(graphics, getLocalBounds().toFloat());
        const auto panelColour = duskTheme::colour(
            duskTheme::getPalette(getLookAndFeel()), duskTheme::sequencerPanelBackground);
        const auto drawPanel = [this, &graphics, panelColour](juce::Rectangle<float> area)
        {
            graphics.setColour(panelColour);
            graphics.fillRoundedRectangle(area, 8.0f);
            graphics.setColour(duskTheme::ink(*this, knobTrackColour));
            graphics.drawRoundedRectangle(area, 8.0f, 1.0f);
        };
        drawPanel({ 10.0f, 10.0f, static_cast<float>(getWidth() - 20), 68.0f });
        drawPanel({ 10.0f, 84.0f, static_cast<float>(getWidth() - 20), 152.0f });
        if (envView) drawPanel({ 194.0f, 92.0f, 388.0f, 136.0f });
        graphics.setColour(timingControlsEnabled
            ? duskTheme::ink(*this, knobLabelColour) : sequencerDisabledText(*this));
        graphics.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        graphics.drawText("RATE", 301, 11, 52, 13,
                          juce::Justification::centred);
        graphics.setColour(sequencerControlsEnabled
            ? duskTheme::ink(*this, knobLabelColour) : sequencerDisabledText(*this));
        graphics.drawText("STEPS", 12, 190, 58, 13,
                          juce::Justification::centred);
        graphics.setColour(gateControlsEnabled
            ? duskTheme::ink(*this, knobLabelColour) : sequencerDisabledText(*this));
        graphics.drawText("GATE", 70, 190, 62, 13,
                          juce::Justification::centred);
    }

    void resized() override
    {
        for (int choice = 0; choice < 3; ++choice)
        {
            const auto index = static_cast<size_t>(choice);
            bankPowerButtons[index].setBounds(16, 17 + choice * 20, 16, 16);
            bankButtons[index].setBounds(34, 15 + choice * 20, 64, 18);
        }
        envPowerButton.setBounds(100, 17, 16, 16);
        envViewButton.setBounds(118, 15, 80, 18);
        hostSync.setBounds(100, 35, 100, 18);
        animateButton.setBounds(100, 55, 100, 18);
        hostSync.getProperties().set("fixedLedCentreX",8.0f);
        animateButton.getProperties().set("fixedLedCentreX",8.0f);
        waveformBox.setBounds(205, 19, 90, 20);
        userSequenceBox.setBounds(205, 49, 90, 20);
        headingHelpAreas[0].setBounds(301, 11, 52, 13);
        rateSlider.setBounds(305, 26, 44, 48);
        startLabel.setBounds(353, 11, 52, 13);
        startSlider.setBounds(357, 26, 44, 48);
        rangeLinkButton.setBounds(402, 33, 18, 18);
        endLabel.setBounds(419, 11, 52, 13);
        endSlider.setBounds(423, 26, 44, 48);
        directionModeBox.setBounds(477, 19, 90, 20);
        directionBox.setBounds(477, 49, 90, 20);
        shortGateLabel.setBounds(656, 11, 56, 13);
        shortGateSlider.setBounds(662, 26, 44, 48);
        longGateLabel.setBounds(714, 11, 56, 13);
        longGateSlider.setBounds(720, 26, 44, 48);
        gateAttackLabel.setBounds(771, 11, 58, 13);
        gateAttackSlider.setBounds(774, 26, 52, 48);
        gateReleaseLabel.setBounds(829, 11, 58, 13);
        gateReleaseSlider.setBounds(832, 26, 52, 48);
        // Four headerless radio rows before the Gate knobs.
        // The shared 10 px ring and 9 px label stay intact; only row pitch is compacted.
        for (std::size_t i = 0; i < gateModeButtons.size(); ++i)
            gateModeButtons[i].setBounds(586, 12 + static_cast<int>(i) * 16, 68, 16);
        bipolarButton.setBounds(12, 88, 118, 24);
        // Anchor every polarity caption to the centred UNIPOLAR + layout.
        // The LED and text origin must not move as the mode changes.
        const juce::Font polarityFont(juce::FontOptions(10.5f, juce::Font::bold));
        const float polarityCaptionWidth = juce::GlyphArrangement::getStringWidth(
            polarityFont, "UNIPOLAR +");
        const float polarityLedDiameter = dca::compactRadio::labelLedDiameter(bipolarButton);
        const float polarityContentX = static_cast<float>(bipolarButton.getWidth()) * 0.5f
            - (polarityLedDiameter + 5.0f + polarityCaptionWidth) * 0.5f;
        bipolarButton.getProperties().set("fixedLedCentreX",
            polarityContentX + polarityLedDiameter * 0.5f);
        attackLabel.setBounds(12, 118, 58, 13);
        releaseLabel.setBounds(70, 118, 62, 13);
        peakLabel.setBounds(135, 93, 58, 13);
        moveLabel.setBounds(135, 167, 58, 13);
        attackSlider.setBounds(15, 131, 52, 49);
        releaseSlider.setBounds(75, 131, 52, 49);
        peakSlider.setBounds(137, 107, 56, 40);
        moveSlider.setBounds(137, 181, 56, 40);
        nudgeLeft.setBounds(18, 204, 20, 20);
        nudgeRight.setBounds(44, 204, 20, 20);
        gateNudgeLeft.setBounds(78, 204, 20, 20);
        gateNudgeRight.setBounds(104, 204, 20, 20);
        grid.setBounds(194, 92, 554, 136);
        targets.setBounds(754, 92, getWidth() - 772, 136);
        envTargets.setBounds(590,92,158,136);
        envSource.setBounds(198,96,42,18);
        envGraph.setBounds(245,96,333,68);
        for(int i=0;i<static_cast<int>(envKnobs.size());++i)
        {
            int x=198+i*63;
            envLabels[static_cast<size_t>(i)].setBounds(x,164,63,13);
            envKnobs[static_cast<size_t>(i)].setBounds(x+2,177,59,48);
        }
    }

    void visitMidiTargetDials(const std::function<void(juce::Component&, const juce::String&, juce::Rectangle<int>, bool)>& visit)
    { if (targets.isShowing()) targets.visitMidiTargetDials(visit); if(envTargets.isShowing()) envTargets.visitMidiTargetDials(visit); }
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void setPolarityMode(int polarityMode)
    {
        polarityMode = juce::jlimit(0, 2, polarityMode);
        displayedPolarityMode = polarityMode;
        grid.setPolarityMode(polarityMode);

        const bool isBipolar = polarityMode == 1;
        const bool isNegative = polarityMode == 2;
        bipolarButton.setButtonText(isBipolar ? "BIPOLAR"
            : (isNegative ? "UNIPOLAR -" : "UNIPOLAR +"));
        bipolarButton.getProperties().set(
            "activeColour",
            (isBipolar ? bipolarLedColour
                       : (isNegative ? unipolarNegativeLedColour
                                     : controlAccentColour)).toString());
        bipolarButton.setToggleState(true, juce::dontSendNotification);
        bipolarButton.repaint();
    }

    void syncPolarityFromParameters()
    {
        const auto* bipolar = processor.parameters.getRawParameterValue(
            dusk::sequencer::bankId("sequencerBipolar", bankIndex));
        const auto* negative = processor.parameters.getRawParameterValue(
            dusk::sequencer::bankId("sequencerUnipolarNegative", bankIndex));
        const bool isBipolar = bipolar != nullptr && bipolar->load() >= 0.5f;
        const bool isNegative = ! isBipolar && negative != nullptr
            && negative->load() >= 0.5f;
        const int polarityMode = isBipolar ? 1 : (isNegative ? 2 : 0);
        if (displayedPolarityMode == polarityMode)
            return;
        setPolarityMode(polarityMode);
    }

    void cyclePolarityMode()
    {
        if (bipolarModeAttachment == nullptr
            || negativeModeAttachment == nullptr)
            return;

        const int nextMode = (juce::jlimit(0, 2, displayedPolarityMode) + 1) % 3;

        // Advance the label, LED and grid as one state. The two persisted
        // booleans are then written as a canonical pair without exposing the
        // intermediate pair through either attachment callback.
        setPolarityMode(nextMode);
        const juce::ScopedValueSetter<bool> guard(
            updatingPolarityParameters, true);
        negativeModeAttachment->setValueAsCompleteGesture(
            nextMode == 2 ? 1.0f : 0.0f);
        bipolarModeAttachment->setValueAsCompleteGesture(
            nextMode == 1 ? 1.0f : 0.0f);
    }

    void setGateMode(int gateMode)
    {
        gateMode = juce::jlimit(0, 3, gateMode);
        displayedGateMode = gateMode;
        for (std::size_t i = 0; i < gateModeButtons.size(); ++i)
            gateModeButtons[i].setToggleState(static_cast<int>(i) == gateMode,
                                               juce::dontSendNotification);
        updateSequencerControlEnablement();
    }

    void syncGateModeFromParameter()
    {
        const auto* gateMode = processor.parameters.getRawParameterValue(
            "sequencerGateMode");
        const int mode = gateMode != nullptr
            ? juce::jlimit(0, 3, juce::roundToInt(gateMode->load())) : 0;
        if (displayedGateMode != mode)
            setGateMode(mode);
    }

    void selectGateMode(int nextMode)
    {
        if (gateModeAttachment == nullptr || nextMode == displayedGateMode)
            return;

        setGateMode(nextMode);
        const juce::ScopedValueSetter<bool> guard(
            updatingGateModeParameter, true);
        gateModeAttachment->setValueAsCompleteGesture(
            static_cast<float>(nextMode));
    }

    void mouseEnter(const juce::MouseEvent& event) override
    {
        if (showHelp == nullptr)
            return;

        const auto isWithin = [](juce::Component* component,
                                 const juce::Component& owner)
        {
            for (auto* current = component; current != nullptr;
                 current = current->getParentComponent())
                if (current == &owner)
                    return true;
            return false;
        };
        juce::String controlTitle;
        const std::array<juce::Slider*, 11> sequencerSliders
        {{ &rateSlider, &startSlider, &endSlider,
           &attackSlider, &releaseSlider, &peakSlider,
           &moveSlider, &shortGateSlider, &longGateSlider, &gateAttackSlider, &gateReleaseSlider }};
        for (auto* slider : sequencerSliders)
            if (isWithin(event.eventComponent, *slider))
            {
                controlTitle = slider->getName().trim();
                break;
            }

        for (auto* component = event.eventComponent;
             component != nullptr && component != this;
             component = component->getParentComponent())
        {
            if (auto* tooltipClient = dynamic_cast<juce::TooltipClient*>(component))
            {
                const auto tooltip = tooltipClient->getTooltip();
                if (tooltip.isNotEmpty())
                {
                    auto title = controlTitle.isNotEmpty()
                        ? controlTitle : component->getName().trim();
                    if (title.isEmpty())
                        if (auto* label = dynamic_cast<juce::Label*>(component))
                            title = label->getText().trim();
                    if (title.isEmpty())
                        title = "Sequencer";
                    showHelp(parameterHelp(title, tooltip));
                    return;
                }
            }
        }
    }

    void configureKnob(juce::Slider& slider, double minimum,
                       double maximum, double interval)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        slider.setRange(minimum, maximum, interval);
        slider.setMouseDragSensitivity(80);
        slider.setColour(juce::Slider::rotarySliderFillColourId,
                         knobIndicatorColour);
        slider.setColour(juce::Slider::textBoxTextColourId, knobValueColour);
        slider.setColour(juce::Slider::textBoxBackgroundColourId,
                         juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxOutlineColourId,
                         juce::Colours::transparentBlack);
    }

    void updateSequencerControlEnablement()
    {
        const auto* master = processor.parameters.getRawParameterValue("sequencerMasterEnabled");
        const auto* bank = processor.parameters.getRawParameterValue(
            dusk::sequencer::bankId("sequencerEnabled", bankIndex));
        const bool shouldEnable = master != nullptr && master->load() >= 0.5f
            && bank != nullptr && bank->load() >= 0.5f;
        const bool gateOn = displayedGateMode >= 0 && displayedGateMode != 3;
        const bool timingOn = shouldEnable || (bankIndex == 0 && gateOn);
        if (controlEnablementInitialized && sequencerControlsEnabled == shouldEnable
            && timingControlsEnabled == timingOn && gateControlsEnabled == gateOn)
            return;

        controlEnablementInitialized = true;
        sequencerControlsEnabled = shouldEnable;
        timingControlsEnabled = timingOn;
        gateControlsEnabled = gateOn;
        const auto setState = [](juce::Component& control, bool editable, bool lit, bool iconOnly = false)
        {
            control.getProperties().set("sequencerDimmed", ! lit);
            control.setEnabled(editable);
            // Text is drawn with the common disabled ink; only icon-only controls
            // use component opacity. Gate controls remain editable even when dim.
            control.setAlpha(! lit && iconOnly ? sequencerDisabledOpacity : 1.0f);
            control.repaint();
        };
        for (auto* control : std::array<juce::Component*, 9> {{
            &hostSync, &directionBox, &directionModeBox, &rateSlider, &startSlider, &endSlider,
            &startLabel, &endLabel, &rangeLinkButton }})
            setState(*control, timingOn, timingOn, control == &rangeLinkButton);
        for (auto* control : std::array<juce::Component*, 14> {{
            &bipolarButton, &waveformBox, &userSequenceBox,
            &attackSlider, &releaseSlider, &peakSlider, &moveSlider,
            &attackLabel, &releaseLabel, &peakLabel, &moveLabel,
            &nudgeLeft, &nudgeRight, &targets }})
            setState(*control, shouldEnable || (control==&targets && envView), shouldEnable,
                     control == &nudgeLeft || control == &nudgeRight);
        for (auto* control : std::array<juce::Component*, 10> {{
            &gateNudgeLeft, &gateNudgeRight, &shortGateLabel, &longGateLabel,
            &shortGateSlider, &longGateSlider, &gateAttackLabel, &gateReleaseLabel,
            &gateAttackSlider, &gateReleaseSlider }})
            setState(*control, true, gateOn,
                     control == &gateNudgeLeft || control == &gateNudgeRight);
        // The shared grid paints its modulation and Gate rows independently.
        for (auto& button : gateModeButtons)
            setState(button, true, true);
        repaint();
    }

    void configureVerticalSlider(juce::Slider& slider, double minimum,
                                 double maximum, double interval)
    {
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(minimum, maximum, interval);
        slider.setMouseDragSensitivity(80);
        slider.setColour(juce::Slider::rotarySliderFillColourId,
                         knobIndicatorColour);
    }

    std::unique_ptr<SliderAttachment> makeSliderAttachment(
        const juce::String& id, DetentedSlider& slider)
    {
        if (processor.isMidiLearnTarget(id))
            slider.getProperties().set("midiLearnId", id);
        auto attachment = std::make_unique<SliderAttachment>(processor.parameters, id, slider);
        if (auto* parameter = processor.parameters.getParameter(id))
            slider.configureSmoothTravel(*parameter);
        slider.configureBipolarDetent();
        return attachment;
    }

    void configureSavedReset(DetentedSlider& slider, juce::String id)
    {
        if (auto* parameter = processor.parameters.getParameter(id))
        {
            const double initValue = parameter->convertFrom0to1(parameter->getDefaultValue());
            slider.onInitReset = [&slider, initValue]
            {
                slider.setValue(initValue, juce::sendNotificationSync);
            };
        }
        slider.onSavedStateReset = [this, &slider, id = std::move(id)]
        {
            const auto saved = processor.getSavedParameterValue(id);
            if (! saved.has_value())
                return false;
            slider.setValue(*saved, juce::sendNotificationSync);
            return true;
        };
    }

    void updateAccent()
    {
        accent = processor.sequencerColour(bankIndex);
        grid.setAccent(accent);
        updateTargetHighlights();
        repaint();
    }

    void updateAnimatedControls()
    {
        const auto update = [this](DetentedSlider& slider,
                                   const juce::String& parameterId)
        {
            const auto value = animateButton.getToggleState()
                ? processor.getSequencerAnimatedNormalised(parameterId)
                : std::nullopt;
            auto& sliderProperties = slider.getProperties();
            if (value.has_value())
            {
                const float displayPosition = slider.animationPosition(processor.parameters.getParameter(parameterId), *value);
                const bool changed = ! sliderProperties.contains("animatedNormalised")
                    || std::abs(static_cast<float>(
                           sliderProperties["animatedNormalised"]) - displayPosition)
                           > 0.000001f;
                if (changed)
                {
                    sliderProperties.set("animatedNormalised", displayPosition);
                    slider.repaint();
                }
            }
            else if (sliderProperties.contains("animatedNormalised"))
            {
                sliderProperties.remove("animatedNormalised");
                slider.repaint();
            }
        };
        update(attackSlider, dusk::sequencer::bankId("sequencerAttack", bankIndex));
        update(releaseSlider, dusk::sequencer::bankId("sequencerRelease", bankIndex));
        update(peakSlider, dusk::sequencer::bankId("sequencerPeak", bankIndex));
        update(moveSlider, dusk::sequencer::bankId("sequencerMove", bankIndex));
        update(startSlider, dusk::sequencer::bankId("sequencerStart", bankIndex));
        update(endSlider, dusk::sequencer::bankId("sequencerEnd", bankIndex));
        update(shortGateSlider, "sequencerGateShortLength");
        update(longGateSlider, "sequencerGateLongLength");
        update(gateAttackSlider, "sequencerGateAttack");
        update(gateReleaseSlider, "sequencerGateRelease");
        for(size_t i=0;i<envKnobs.size();++i) update(envKnobs[i],envIds[i]);
    }

    void refreshUserSequences()
    {
        auto files = processor.listUserSequences();
        if (files == userSequenceFiles) return;
        userSequenceFiles = std::move(files);
        userSequenceBox.clear(juce::dontSendNotification);
        for (int index = 0; index < userSequenceFiles.size(); ++index)
            userSequenceBox.addItem(userSequenceFiles[index].getFileNameWithoutExtension(), index + 1);
        userSequenceBox.setTextWhenNothingSelected("USER");
        displayedUserSequence = processor.getSelectedUserSequence(bankIndex);
        userSequenceBox.setSelectedItemIndex(userSequenceFiles.indexOf(displayedUserSequence), juce::dontSendNotification);
    }

    void loadSelectedUserSequence()
    {
        const int index = userSequenceBox.getSelectedItemIndex();
        if (juce::isPositiveAndBelow(index, userSequenceFiles.size()))
            processor.selectUserSequence(userSequenceFiles[index], true, bankIndex);
        displayedUserSequence = processor.getSelectedUserSequence(bankIndex);
        userSequenceBox.setSelectedItemIndex(userSequenceFiles.indexOf(displayedUserSequence), juce::dontSendNotification);
        grid.repaint();
    }

    void saveUserSequence()
    {
        if (sequenceChooserActive) return;
        sequenceChooserActive = true;
        sequenceFileChooser = std::make_unique<juce::FileChooser>(
            "Save Dusk User Sequence",
            DuskAudioProcessor::getSequencesDirectory()
                .getChildFile("New Sequence.duskseq"), "*.duskseq");
        const juce::Component::SafePointer<SequencerPanel> safeThis(this);
        sequenceFileChooser->launchAsync(
            juce::FileBrowserComponent::saveMode
                | juce::FileBrowserComponent::canSelectFiles,
            [safeThis](const juce::FileChooser& chooser)
            {
                const auto chosenFile = chooser.getResult();
                juce::MessageManager::callAsync([safeThis, chosenFile]() mutable
                {
                    if (safeThis == nullptr)
                        return;
                    safeThis->sequenceChooserActive = false;
                    safeThis->sequenceFileChooser.reset();
                    auto file = chosenFile;
                    if (file == juce::File())
                        return;
                    if (! file.hasFileExtension(".duskseq"))
                        file = file.withFileExtension(".duskseq");
                    auto xml = std::make_unique<juce::XmlElement>(
                        "DuskSequence");
                    xml->setAttribute("gateShort",
                        safeThis->shortGateSlider.getValue());
                    xml->setAttribute("gateLong",
                        safeThis->longGateSlider.getValue());
                    xml->setAttribute("gateAttack", safeThis->gateAttackSlider.getValue());
                    xml->setAttribute("gateRelease", safeThis->gateReleaseSlider.getValue());
                    for (int step = 0; step < dusk::sequencer::stepCount;
                         ++step)
                    {
                        auto* element = xml->createNewChildElement("Step");
                        element->setAttribute("index", step);
                        const auto read = [&safeThis](const juce::String& id)
                        {
                            auto* parameter = safeThis->processor.parameters
                                .getParameter(id);
                            return parameter != nullptr
                                ? parameter->convertFrom0to1(parameter->getValue())
                                : 0.0f;
                        };
                        element->setAttribute("value", read(
                            dusk::sequencer::stepParameterId(step, safeThis->bankIndex)));
                        element->setAttribute("gate", read(
                            dusk::sequencer::gateStepParameterId(step)));
                    }
                    if (xml->writeTo(file))
                        safeThis->refreshUserSequences();
                });
            });
    }

    DuskAudioProcessor& processor;
    const int bankIndex;
    std::function<void(juce::Graphics&, juce::Rectangle<float>)> paintSurround;
    std::function<void(const juce::String&)> showHelp;
    LookAndFeel patternMenuLookAndFeel { true };
    StepGrid grid;
    TargetList targets, envTargets;
    EnvelopeGraph envGraph;
    dca::compactRadio::LedLabelToggle envViewButton, envPowerButton;
    juce::ToggleButton envSource;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> envPowerAttachment,envSourceAttachment;
    std::array<DetentedSlider,6> envKnobs;
    std::array<ParameterDragLabel,6> envLabels;
    std::array<std::unique_ptr<SliderAttachment>,6> envAttachments;
    const std::array<const char*,6> envIds {"envSensitivity","envAttack","envRelease","envHP","envLP","envDepth"};
    bool envView=false;
    dca::compactRadio::LedLabelToggle hostSync;
    dca::compactRadio::LedLabelToggle bipolarButton;
    dca::compactRadio::LedLabelToggle animateButton;
    std::array<dca::compactRadio::LedLabelToggle, 4> gateModeButtons;
    std::array<dca::compactRadio::LedLabelToggle, 3> bankButtons, bankPowerButtons;
    CircularTextToggle rangeLinkButton;
    juce::uint32 lastUserRefresh = 0;
    int displayedWaveform = -1;
    juce::File displayedUserSequence;
    SteppedComboBox waveformBox;
    SteppedComboBox userSequenceBox;
    SteppedComboBox directionBox, directionModeBox;
    juce::ToggleButton nudgeLeft;
    juce::ToggleButton nudgeRight;
    juce::ToggleButton gateNudgeLeft;
    juce::ToggleButton gateNudgeRight;
    DetentedSlider rateSlider;
    DetentedSlider startSlider;
    DetentedSlider endSlider;
    DetentedSlider attackSlider;
    DetentedSlider releaseSlider;
    DetentedSlider peakSlider;
    DetentedSlider moveSlider;
    DetentedSlider shortGateSlider;
    DetentedSlider longGateSlider;
    DetentedSlider gateAttackSlider, gateReleaseSlider;
    std::array<juce::Label, 1> headingHelpAreas;
    ParameterDragLabel startLabel;
    ParameterDragLabel endLabel;
    ParameterDragLabel attackLabel;
    ParameterDragLabel releaseLabel;
    ParameterDragLabel peakLabel;
    ParameterDragLabel moveLabel;
    ParameterDragLabel shortGateLabel;
    ParameterDragLabel longGateLabel;
    ParameterDragLabel gateAttackLabel, gateReleaseLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        hostSyncAttachment, rangeLinkAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 3> bankPowerAttachments;
    std::unique_ptr<juce::ParameterAttachment> bipolarModeAttachment,
        negativeModeAttachment, gateModeAttachment;
    std::unique_ptr<dca::SortedChoiceAttachment> directionAttachment, directionModeAttachment;
    std::unique_ptr<SliderAttachment> rateAttachment, startAttachment,
        endAttachment, attackAttachment, releaseAttachment, peakAttachment,
        moveAttachment, shortGateAttachment, longGateAttachment, gateAttackAttachment, gateReleaseAttachment;
    juce::Array<juce::File> userSequenceFiles;
    std::unique_ptr<juce::FileChooser> sequenceFileChooser;
    bool sequenceChooserActive = false;
    juce::Colour accent { 0xff34d6c6 };
    int linkedRangeLength = dusk::sequencer::stepCount - 1;
    int displayedPolarityMode = -1;
    int displayedGateMode = -1;
    bool updatingPolarityParameters = false;
    bool updatingGateModeParameter = false;
    bool updatingLinkedRange = false;
    bool sequencerControlsEnabled = true;
    bool timingControlsEnabled = true;
    bool gateControlsEnabled = true;
    bool controlEnablementInitialized = false;
};

void DuskAudioProcessorEditor::ResponseDisplay::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(duskTheme::ink(*this, juce::Colour(0xff11151a)));
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(duskTheme::ink(*this, knobTrackColour));
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

    const auto graph = bounds.reduced(8.0f, 19.0f)
        .withTrimmedBottom(10.0f);
    const double sampleRate = processor.getSampleRate() > 0.0
        ? processor.getSampleRate() : 44100.0;
    const double minimumFrequency = 20.0;
    const double maximumFrequency = juce::jmax(
        minimumFrequency,
        juce::jmin(20000.0, sampleRate * 0.45));
    constexpr double maximumDb = 30.0;
    constexpr double minimumDb = -96.0;
    const auto xForFrequency = [graph, minimumFrequency,
                                maximumFrequency](double frequency)
    {
        const double fraction = std::log(frequency / minimumFrequency)
            / std::log(maximumFrequency / minimumFrequency);
        return graph.getX() + graph.getWidth()
            * static_cast<float>(juce::jlimit(0.0, 1.0, fraction));
    };
    const auto yForDb = [graph, minimumDb, maximumDb](double decibels)
    {
        const double clamped = juce::jlimit(
            minimumDb, maximumDb, decibels);
        const double fraction = (maximumDb - clamped)
            / (maximumDb - minimumDb);
        return graph.getY() + graph.getHeight()
            * static_cast<float>(fraction);
    };

    g.setColour(duskTheme::ink(
        *this, knobTrackColour).withAlpha(0.56f));
    for (const double frequency : { 100.0, 1000.0, 10000.0 })
        if (frequency < maximumFrequency)
            g.drawVerticalLine(
                juce::roundToInt(xForFrequency(frequency)),
                graph.getY(), graph.getBottom());
    for (const double decibels :
         { 24.0, 12.0, -24.0, -48.0, -72.0, -96.0 })
        g.drawHorizontalLine(juce::roundToInt(yForDb(decibels)),
                             graph.getX(), graph.getRight());
    g.setColour(duskTheme::ink(
        *this, knobLabelColour).withAlpha(0.82f));
    g.drawHorizontalLine(juce::roundToInt(yForDb(0.0)),
                         graph.getX(), graph.getRight());

    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("0 dB", juce::roundToInt(graph.getX()),
               juce::roundToInt(yForDb(0.0) - 12.0f), 28, 10,
               juce::Justification::centredLeft, false);
    g.drawText("20 Hz", juce::roundToInt(graph.getX()),
               juce::roundToInt(graph.getBottom() + 1.0f), 38, 10,
               juce::Justification::centredLeft, false);
    const auto maximumFrequencyText = maximumFrequency >= 19500.0
        ? juce::String("20 kHz")
        : juce::String(maximumFrequency * 0.001, 1) + " kHz";
    g.drawText(maximumFrequencyText,
               juce::roundToInt(graph.getRight() - 42.0f),
               juce::roundToInt(graph.getBottom() + 1.0f), 40, 10,
               juce::Justification::centredRight, false);

    g.setColour(duskTheme::ink(*this, knobValueColour));
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawText("FILTER RESPONSE", getLocalBounds().removeFromTop(17),
               juce::Justification::centred, false);

    const auto parameterValue = [this](const char* parameterId)
    {
        const juce::String id(parameterId);
        auto* const parameter = processor.parameters.getParameter(id);
        if (parameter != nullptr)
            if (const auto animated =
                    processor.getSequencerAnimatedNormalised(id))
                return parameter->convertFrom0to1(*animated);
        const auto* const rawValue =
            processor.parameters.getRawParameterValue(id);
        return rawValue != nullptr ? rawValue->load() : 0.0f;
    };
    const std::array<float, 2> cutoff {
        parameterValue("filter1Cutoff"),
        parameterValue("filter2Cutoff")
    };
    const std::array<float, 2> resonance {
        parameterValue("filter1Resonance"),
        parameterValue("filter2Resonance")
    };
    const std::array<float, 2> resonanceShape {
        parameterValue("filter1ResonanceShape"),
        parameterValue("filter2ResonanceShape")
    };
    const std::array<float, 2> resonanceLimit {
        parameterValue("filter1ResonanceLimit"),
        parameterValue("filter2ResonanceLimit")
    };
    const std::array<float, 2> bassLoss {
        parameterValue("filter1BassLoss"),
        parameterValue("filter2BassLoss")
    };
    const std::array<float, 2> poleSpread {
        parameterValue("filter1PoleSpread"),
        parameterValue("filter2PoleSpread")
    };
    const std::array<float, 2> feedback {
        parameterValue("filter1Feedback"),
        parameterValue("filter2Feedback")
    };
    const std::array<float, 2> ladderStageSaturation {
        parameterValue("filter1LadderStageSaturation"),
        parameterValue("filter2LadderStageSaturation")
    };
    const std::array<float, 2> ladderResonanceCompensation {
        parameterValue("filter1LadderResonanceCompensation"),
        parameterValue("filter2LadderResonanceCompensation")
    };
    const std::array<float, 2> otaCellDrive {
        parameterValue("filter1OtaCellDrive"),
        parameterValue("filter2OtaCellDrive")
    };
    const std::array<float, 2> otaFeedbackDamping {
        parameterValue("filter1OtaFeedbackDamping"),
        parameterValue("filter2OtaFeedbackDamping")
    };
    const std::array<float, 2> otaResonanceCompensation {
        parameterValue("filter1OtaResonanceCompensation"),
        parameterValue("filter2OtaResonanceCompensation")
    };
    const std::array<float, 2> combFrequency {
        parameterValue("filter1CombFrequency"),
        parameterValue("filter2CombFrequency")
    };
    const std::array<float, 2> combFeedback {
        parameterValue("filter1CombFeedback"),
        parameterValue("filter2CombFeedback")
    };
    const std::array<float, 2> combDamping {
        parameterValue("filter1CombDamping"),
        parameterValue("filter2CombDamping")
    };
    const std::array<float, 2> combFineTune {
        parameterValue("filter1CombFineTune"),
        parameterValue("filter2CombFineTune")
    };
    const std::array<float, 2> combPolarity {
        parameterValue("filter1CombPolarity"),
        parameterValue("filter2CombPolarity")
    };
    const std::array<float, 2> combDispersion {
        parameterValue("filter1CombDispersion"),
        parameterValue("filter2CombDispersion")
    };
    const std::array<int, 2> combMode {
        juce::jlimit(0, 2, juce::roundToInt(
            parameterValue("filter1CombMode"))),
        juce::jlimit(0, 2, juce::roundToInt(
            parameterValue("filter2CombMode")))
    };
    const std::array<float, 2> formantVowel {
        parameterValue("filter1FormantVowel"),
        parameterValue("filter2FormantVowel")
    };
    const std::array<float, 2> formantShift {
        parameterValue("filter1FormantShift"),
        parameterValue("filter2FormantShift")
    };
    const std::array<float, 2> formantFocus {
        parameterValue("filter1FormantFocus"),
        parameterValue("filter2FormantFocus")
    };
    const std::array<float, 2> formantOneLevel {
        parameterValue("filter1FormantOneLevel"),
        parameterValue("filter2FormantOneLevel")
    };
    const std::array<float, 2> formantTwoLevel {
        parameterValue("filter1FormantTwoLevel"),
        parameterValue("filter2FormantTwoLevel")
    };
    const std::array<float, 2> formantThreeLevel {
        parameterValue("filter1FormantThreeLevel"),
        parameterValue("filter2FormantThreeLevel")
    };
    const std::array<float, 2> formantBandwidth {
        parameterValue("filter1FormantBandwidth"),
        parameterValue("filter2FormantBandwidth")
    };
    const std::array<float, 2> formantSpread {
        parameterValue("filter1FormantSpread"),
        parameterValue("filter2FormantSpread")
    };
    const std::array<float, 2> formantTilt {
        parameterValue("filter1FormantTilt"),
        parameterValue("filter2FormantTilt")
    };
    const std::array<float, 2> phaserFrequency {
        parameterValue("filter1PhaserFrequency"),
        parameterValue("filter2PhaserFrequency")
    };
    const std::array<float, 2> phaserFeedback {
        parameterValue("filter1PhaserFeedback"),
        parameterValue("filter2PhaserFeedback")
    };
    const std::array<float, 2> phaserDepth {
        parameterValue("filter1PhaserDepth"),
        parameterValue("filter2PhaserDepth")
    };
    const std::array<float, 2> phaserStages {
        parameterValue("filter1PhaserStages"),
        parameterValue("filter2PhaserStages")
    };
    const std::array<float, 2> phaserSpread {
        parameterValue("filter1PhaserSpread"),
        parameterValue("filter2PhaserSpread")
    };
    const std::array<float, 2> phaserSkew {
        parameterValue("filter1PhaserSkew"),
        parameterValue("filter2PhaserSkew")
    };
    const std::array<float, 2> phaserDamping {
        parameterValue("filter1PhaserDamping"),
        parameterValue("filter2PhaserDamping")
    };
    const std::array<float, 2> modalFrequency {
        parameterValue("filter1ModalFrequency"),
        parameterValue("filter2ModalFrequency")
    };
    const std::array<float, 2> modalDecay {
        parameterValue("filter1ModalDecay"),
        parameterValue("filter2ModalDecay")
    };
    const std::array<float, 2> modalBody {
        parameterValue("filter1ModalBody"),
        parameterValue("filter2ModalBody")
    };
    const std::array<float, 2> modalModes {
        parameterValue("filter1ModalModes"),
        parameterValue("filter2ModalModes")
    };
    const std::array<float, 2> modalRatio {
        parameterValue("filter1ModalRatio"),
        parameterValue("filter2ModalRatio")
    };
    const std::array<float, 2> modalInharmonicity {
        parameterValue("filter1ModalInharmonicity"),
        parameterValue("filter2ModalInharmonicity")
    };
    const std::array<float, 2> modalDecayTilt {
        parameterValue("filter1ModalDecayTilt"),
        parameterValue("filter2ModalDecayTilt")
    };
    const std::array<float, 2> modalDamping {
        parameterValue("filter1ModalDamping"),
        parameterValue("filter2ModalDamping")
    };
    const std::array<float, 2> modalExcitation {
        parameterValue("filter1ModalExcitation"),
        parameterValue("filter2ModalExcitation")
    };
    const std::array<float, 2> sallenKeyQCurve {
        parameterValue("filter1SallenKeyQCurve"),
        parameterValue("filter2SallenKeyQCurve")
    };
    const std::array<float, 2> sallenKeyCellGain {
        parameterValue("filter1SallenKeyCellGain"),
        parameterValue("filter2SallenKeyCellGain")
    };
    const std::array<float, 2> sallenKeyStageCoupling {
        parameterValue("filter1SallenKeyStageCoupling"),
        parameterValue("filter2SallenKeyStageCoupling")
    };
    const std::array<float, 2> sallenKeyComponentVariation {
        parameterValue("filter1SallenKeyComponentVariation"),
        parameterValue("filter2SallenKeyComponentVariation")
    };
    const std::array<float, 2> sallenKeyHighFrequencyDamping {
        parameterValue("filter1SallenKeyHighFrequencyDamping"),
        parameterValue("filter2SallenKeyHighFrequencyDamping")
    };
    const std::array<float, 2> diodeLadderStageTilt {
        parameterValue("filter1DiodeLadderStageTilt"),
        parameterValue("filter2DiodeLadderStageTilt")
    };
    const std::array<float, 2> diodeLadderResonanceLoss {
        parameterValue("filter1DiodeLadderResonanceLoss"),
        parameterValue("filter2DiodeLadderResonanceLoss")
    };
    const std::array<float, 2> diodeLadderResonanceCompensation {
        parameterValue("filter1DiodeLadderResonanceCompensation"),
        parameterValue("filter2DiodeLadderResonanceCompensation")
    };
    const std::array<float, 2> steinerPoleSpread {
        parameterValue("filter1SteinerPoleSpread"),
        parameterValue("filter2SteinerPoleSpread")
    };
    const std::array<float, 2> steinerResonanceCurve {
        parameterValue("filter1SteinerResonanceCurve"),
        parameterValue("filter2SteinerResonanceCurve")
    };
    const std::array<float, 2> steinerResonanceCompensation {
        parameterValue("filter1SteinerResonanceCompensation"),
        parameterValue("filter2SteinerResonanceCompensation")
    };
    const std::array<float, 2> vactrolRise {
        parameterValue("filter1VactrolRise"),
        parameterValue("filter2VactrolRise")
    };
    const std::array<float, 2> vactrolFall {
        parameterValue("filter1VactrolFall"),
        parameterValue("filter2VactrolFall")
    };
    const std::array<float, 2> vactrolMemory {
        parameterValue("filter1VactrolMemory"),
        parameterValue("filter2VactrolMemory")
    };
    const std::array<float, 2> vactrolLevelCoupling {
        parameterValue("filter1VactrolLevelCoupling"),
        parameterValue("filter2VactrolLevelCoupling")
    };
    const std::array<float, 2> vactrolWarmth {
        parameterValue("filter1VactrolWarmth"),
        parameterValue("filter2VactrolWarmth")
    };
    const std::array<float, 2> vactrolBleed {
        parameterValue("filter1VactrolBleed"),
        parameterValue("filter2VactrolBleed")
    };
    const std::array<float, 2> korg35ChipDrive {
        parameterValue("filter1Korg35ChipDrive"),
        parameterValue("filter2Korg35ChipDrive")
    };
    const std::array<float, 2> korg35FeedbackClip {
        parameterValue("filter1Korg35FeedbackClip"),
        parameterValue("filter2Korg35FeedbackClip")
    };
    const std::array<float, 2> korg35Bias {
        parameterValue("filter1Korg35Bias"),
        parameterValue("filter2Korg35Bias")
    };
    const std::array<float, 2> korg35FeedbackTone {
        parameterValue("filter1Korg35FeedbackTone"),
        parameterValue("filter2Korg35FeedbackTone")
    };
    const std::array<float, 2> korg35BassLoss {
        parameterValue("filter1Korg35BassLoss"),
        parameterValue("filter2Korg35BassLoss")
    };
    const std::array<float, 2> korg35ResonanceCompensation {
        parameterValue("filter1Korg35ResonanceCompensation"),
        parameterValue("filter2Korg35ResonanceCompensation")
    };
    const std::array<float, 2> spectralCentre {
        parameterValue("filter1SpectralCentre"),
        parameterValue("filter2SpectralCentre")
    };
    const std::array<float, 2> spectralSpan {
        parameterValue("filter1SpectralSpan"),
        parameterValue("filter2SpectralSpan")
    };
    const std::array<float, 2> spectralDepth {
        parameterValue("filter1SpectralDepth"),
        parameterValue("filter2SpectralDepth")
    };
    const std::array<float, 2> spectralBands {
        parameterValue("filter1SpectralBands"),
        parameterValue("filter2SpectralBands")
    };
    const std::array<float, 2> spectralWidth {
        parameterValue("filter1SpectralWidth"),
        parameterValue("filter2SpectralWidth")
    };
    const std::array<float, 2> spectralPattern {
        parameterValue("filter1SpectralPattern"),
        parameterValue("filter2SpectralPattern")
    };
    const std::array<float, 2> spectralShift {
        parameterValue("filter1SpectralShift"),
        parameterValue("filter2SpectralShift")
    };
    const std::array<float, 2> spectralContrast {
        parameterValue("filter1SpectralContrast"),
        parameterValue("filter2SpectralContrast")
    };
    const std::array<float, 2> spectralTilt {
        parameterValue("filter1SpectralTilt"),
        parameterValue("filter2SpectralTilt")
    };
    const std::array<float, 2> filterGain {
        parameterValue("filter1Gain"),
        parameterValue("filter2Gain")
    };
    const std::array<int, 2> architecture {
        dusk::architecture::normaliseChoice(juce::roundToInt(
            parameterValue("filter1Architecture"))),
        dusk::architecture::normaliseChoice(juce::roundToInt(
            parameterValue("filter2Architecture")))
    };
    const std::array<float, 2> slope {
        parameterValue("filter1Slope"),
        parameterValue("filter2Slope")
    };
    const std::array<bool, 2> enabled {
        parameterValue("filter1Enabled") >= 0.5f,
        parameterValue("filter2Enabled") >= 0.5f
    };
    const int routing = juce::jlimit(
        0, 4, juce::roundToInt(parameterValue("routing")));
    const std::array<int, 2> filterType {
        juce::jlimit(0, 8,
            juce::roundToInt(parameterValue("filter1Type"))),
        juce::jlimit(0, 8,
            juce::roundToInt(parameterValue("filter2Type")))
    };

    juce::Path filter1Path;
    juce::Path filter2Path;
    juce::Path combinedPath;
    const int pointCount = juce::jmax(
        2, juce::roundToInt(graph.getWidth()));
    for (int point = 0; point <= pointCount; ++point)
    {
        const double fraction = static_cast<double>(point)
            / static_cast<double>(pointCount);
        const double frequency = minimumFrequency * std::pow(
            maximumFrequency / minimumFrequency, fraction);
        const auto filter1PreviewResponse =
            DuskAudioProcessor::getArchitectureResponse(
                architecture[0], frequency, sampleRate, cutoff[0],
                resonance[0], slope[0],
                resonanceShape[0], bassLoss[0], resonanceLimit[0],
                poleSpread[0], feedback[0], ladderStageSaturation[0],
                ladderResonanceCompensation[0], otaCellDrive[0],
                otaFeedbackDamping[0], otaResonanceCompensation[0],
                combFrequency[0], combFeedback[0], combDamping[0],
                combFineTune[0], combPolarity[0], combDispersion[0],
                combMode[0],
                formantVowel[0], formantShift[0], formantFocus[0],
                formantOneLevel[0], formantTwoLevel[0],
                formantThreeLevel[0], formantBandwidth[0],
                formantSpread[0], formantTilt[0],
                phaserFrequency[0], phaserFeedback[0], phaserDepth[0],
                phaserStages[0], phaserSpread[0], phaserSkew[0],
                phaserDamping[0],
                modalFrequency[0], modalDecay[0], modalBody[0],
                modalModes[0], modalRatio[0], modalInharmonicity[0],
                modalDecayTilt[0], modalDamping[0], modalExcitation[0],
                sallenKeyQCurve[0], sallenKeyCellGain[0],
                sallenKeyStageCoupling[0],
                sallenKeyComponentVariation[0],
                sallenKeyHighFrequencyDamping[0],
                diodeLadderStageTilt[0], diodeLadderResonanceLoss[0],
                diodeLadderResonanceCompensation[0],
                steinerPoleSpread[0], steinerResonanceCurve[0],
                steinerResonanceCompensation[0], vactrolRise[0],
                vactrolFall[0], vactrolMemory[0],
                vactrolLevelCoupling[0], vactrolWarmth[0],
                vactrolBleed[0], korg35ChipDrive[0],
                korg35FeedbackClip[0], korg35Bias[0],
                korg35FeedbackTone[0], korg35BassLoss[0],
                korg35ResonanceCompensation[0], spectralCentre[0],
                spectralSpan[0], spectralDepth[0], spectralBands[0],
                spectralWidth[0], spectralPattern[0], spectralShift[0],
                spectralContrast[0], spectralTilt[0], filterGain[0],
                filterType[0]);
        const auto filter2PreviewResponse =
            DuskAudioProcessor::getArchitectureResponse(
                architecture[1], frequency, sampleRate, cutoff[1],
                resonance[1], slope[1],
                resonanceShape[1], bassLoss[1], resonanceLimit[1],
                poleSpread[1], feedback[1], ladderStageSaturation[1],
                ladderResonanceCompensation[1], otaCellDrive[1],
                otaFeedbackDamping[1], otaResonanceCompensation[1],
                combFrequency[1], combFeedback[1], combDamping[1],
                combFineTune[1], combPolarity[1], combDispersion[1],
                combMode[1],
                formantVowel[1], formantShift[1], formantFocus[1],
                formantOneLevel[1], formantTwoLevel[1],
                formantThreeLevel[1], formantBandwidth[1],
                formantSpread[1], formantTilt[1],
                phaserFrequency[1], phaserFeedback[1], phaserDepth[1],
                phaserStages[1], phaserSpread[1], phaserSkew[1],
                phaserDamping[1],
                modalFrequency[1], modalDecay[1], modalBody[1],
                modalModes[1], modalRatio[1], modalInharmonicity[1],
                modalDecayTilt[1], modalDamping[1], modalExcitation[1],
                sallenKeyQCurve[1], sallenKeyCellGain[1],
                sallenKeyStageCoupling[1],
                sallenKeyComponentVariation[1],
                sallenKeyHighFrequencyDamping[1],
                diodeLadderStageTilt[1], diodeLadderResonanceLoss[1],
                diodeLadderResonanceCompensation[1],
                steinerPoleSpread[1], steinerResonanceCurve[1],
                steinerResonanceCompensation[1], vactrolRise[1],
                vactrolFall[1], vactrolMemory[1],
                vactrolLevelCoupling[1], vactrolWarmth[1],
                vactrolBleed[1], korg35ChipDrive[1],
                korg35FeedbackClip[1], korg35Bias[1],
                korg35FeedbackTone[1], korg35BassLoss[1],
                korg35ResonanceCompensation[1], spectralCentre[1],
                spectralSpan[1], spectralDepth[1], spectralBands[1],
                spectralWidth[1], spectralPattern[1], spectralShift[1],
                spectralContrast[1], spectralTilt[1], filterGain[1],
                filterType[1]);
        const auto filter1Response = enabled[0]
            ? filter1PreviewResponse : std::complex<double>(1.0, 0.0);
        const auto filter2Response = enabled[1]
            ? filter2PreviewResponse : std::complex<double>(1.0, 0.0);
        std::complex<double> combinedResponse;
        if (routing == 0)
            combinedResponse = filter1Response;
        else if (routing == 1)
            combinedResponse = filter2Response;
        else if (routing == 3)
            combinedResponse = 0.5
                * (filter1Response + filter2Response);
        else
            combinedResponse = filter1Response * filter2Response;

        const auto decibels = [](const std::complex<double>& response)
        {
            return 20.0 * std::log10(
                juce::jmax(1.0e-6, std::abs(response)));
        };
        const float x = graph.getX() + graph.getWidth()
            * static_cast<float>(fraction);
        const float filter1Y = yForDb(decibels(filter1PreviewResponse));
        const float filter2Y = yForDb(decibels(filter2PreviewResponse));
        const float combinedY = yForDb(decibels(combinedResponse));
        if (point == 0)
        {
            filter1Path.startNewSubPath(x, filter1Y);
            filter2Path.startNewSubPath(x, filter2Y);
            combinedPath.startNewSubPath(x, combinedY);
        }
        else
        {
            filter1Path.lineTo(x, filter1Y);
            filter2Path.lineTo(x, filter2Y);
            combinedPath.lineTo(x, combinedY);
        }
    }

    const auto filter1Colour = colourForFilter != nullptr
        ? colourForFilter(1) : controlAccentColour;
    const auto filter2Colour = colourForFilter != nullptr
        ? colourForFilter(2) : knobIndicatorColour;
    const auto combinedColour = juce::Colour(0xffd6dbe0);
    g.saveState();
    g.reduceClipRegion(graph.toNearestInt());
    g.setColour(filter1Colour.withAlpha(enabled[0] ? 0.90f : 0.34f));
    g.strokePath(filter1Path, juce::PathStrokeType(
        1.45f, juce::PathStrokeType::curved,
        juce::PathStrokeType::rounded));
    g.setColour(filter2Colour.withAlpha(enabled[1] ? 0.90f : 0.34f));
    g.strokePath(filter2Path, juce::PathStrokeType(
        1.45f, juce::PathStrokeType::curved,
        juce::PathStrokeType::rounded));
    g.setColour(combinedColour.withAlpha(0.94f));
    g.strokePath(combinedPath, juce::PathStrokeType(
        1.9f, juce::PathStrokeType::curved,
        juce::PathStrokeType::rounded));
    g.restoreState();

    const float legendY = bounds.getBottom() - 8.0f;
    g.setColour(filter1Colour.withAlpha(enabled[0] ? 1.0f : 0.38f));
    g.drawLine(bounds.getCentreX() - 70.0f, legendY,
               bounds.getCentreX() - 60.0f, legendY, 2.0f);
    g.setColour(filter2Colour.withAlpha(enabled[1] ? 1.0f : 0.38f));
    g.drawLine(bounds.getCentreX() - 20.0f, legendY,
               bounds.getCentreX() - 10.0f, legendY, 2.0f);
    g.setColour(combinedColour);
    g.drawLine(bounds.getCentreX() + 31.0f, legendY,
               bounds.getCentreX() + 41.0f, legendY, 2.0f);
    g.setColour(duskTheme::ink(*this, knobLabelColour));
    g.setFont(juce::Font(juce::FontOptions(7.5f)));
    g.drawText("F1", juce::roundToInt(bounds.getCentreX() - 58.0f),
               juce::roundToInt(legendY - 6.0f), 18, 12,
               juce::Justification::centredLeft, false);
    g.drawText("F2", juce::roundToInt(bounds.getCentreX() - 8.0f),
               juce::roundToInt(legendY - 6.0f), 18, 12,
               juce::Justification::centredLeft, false);
    g.drawText("OUT", juce::roundToInt(bounds.getCentreX() + 43.0f),
               juce::roundToInt(legendY - 6.0f), 24, 12,
               juce::Justification::centredLeft, false);
}

void DuskAudioProcessorEditor::PresetDisplayLabel::paint(
    juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(findColour(juce::Label::backgroundColourId));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(findColour(juce::Label::outlineColourId));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);
    g.setColour(isEnabled()
        ? findColour(juce::Label::textColourId)
        : findColour(juce::Label::textColourId).darker(0.45f));
    g.setFont(getFont());
    g.drawFittedText(getText(), getLocalBounds().reduced(6, 1),
                     getJustificationType(), 1, 0.72f);
}

void DuskAudioProcessorEditor::PresetDisplayLabel::mouseDown(
    const juce::MouseEvent& event)
{
    if (isEnabled() && event.mods.isLeftButtonDown() && onShowMenu != nullptr)
        onShowMenu();
}

void DuskAudioProcessorEditor::PresetDisplayLabel::mouseWheelMove(
    const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (! isEnabled() || onStep == nullptr
        || std::abs(wheel.deltaY) < 0.0001f)
        return;

    const int direction = wheel.deltaY > 0.0f ? -1 : 1;
    const auto now = juce::Time::getMillisecondCounter();
    if (direction == lastWheelDirection && now - lastWheelTimeMs < 100u)
        return;

    lastWheelDirection = direction;
    lastWheelTimeMs = now;
    onStep(direction);
}

void DuskAudioProcessorEditor::ParameterDragLabel::setTargetAppearance(
    bool assigned, juce::Colour accent)
{
    if (targetAssigned == assigned && targetAccent == accent)
        return;

    targetAssigned = assigned;
    targetAccent = accent;
    refreshThemeColour();
    repaint();
}

void DuskAudioProcessorEditor::ParameterDragLabel::refreshThemeColour()
{
    setColour(juce::Label::textColourId,
              targetAssigned ? targetAccent
                  : duskTheme::ink(*this, knobLabelColour));
}

void DuskAudioProcessorEditor::ParameterDragLabel::paint(
    juce::Graphics& graphics)
{
    const auto parameterId = parameterIdProvider != nullptr
        ? parameterIdProvider() : juce::String();
    const bool draggable = dusk::sequencer::targetChoiceForParameter(
        parameterId) > 0;
    if (! draggable)
    {
        if (! dragHandleOnly)
            juce::Label::paint(graphics);
        return;
    }

    auto colour = targetAssigned ? targetAccent
                                 : duskTheme::ink(*this, knobLabelColour);
    if (sequencerDimmed(*this))
        colour = sequencerDisabledText(*this);
    else if (! isEnabled())
        colour = colour.darker(0.42f);

    const auto caption = dragHandleOnly ? juce::String()
                                        : getText().trim();
    graphics.setColour(colour);
    const auto labelFont = getFont();
    graphics.setFont(labelFont);
    if (caption.isEmpty())
    {
        graphics.drawFittedText("::", getLocalBounds(),
                                juce::Justification::centred, 1, 0.72f);
        return;
    }

    // Keep the caption itself centred over its knob.  The drag marker belongs
    // to this same label component, but sits one measured space outside the
    // centred caption so it cannot pull the visible control name sideways.
    if (fixedCaptionWidth)
        graphics.drawText(caption, getLocalBounds(),
                          getJustificationType(), false);
    else
        graphics.drawFittedText(caption, getLocalBounds(),
                                getJustificationType(), 1, 0.72f);
    const float captionWidth = juce::GlyphArrangement::getStringWidth(
        labelFont, caption);
    const float markerAdvance = juce::GlyphArrangement::getStringWidth(
        labelFont, "::");
    const float gap = juce::GlyphArrangement::getStringWidth(labelFont, " ");
    const float captionLeft = static_cast<float>(getWidth()) * 0.5f
                            - captionWidth * 0.5f;
    const float markerX = dragHandleRight
        ? captionLeft + captionWidth + gap
        : captionLeft - gap - markerAdvance;
    // Give the glyphs a little drawing room beyond their typographic advance;
    // otherwise JUCE can clip the outer colon at small GUI scales.
    constexpr float markerPadding = 2.0f;
    const int markerWidth = juce::jmax(
        1, juce::roundToInt(markerAdvance + markerPadding * 2.0f));
    const int naturalMarkerLeft = juce::roundToInt(markerX - markerPadding);
    const int markerLeft = fixedCaptionWidth
        ? juce::jlimit(0, juce::jmax(0, getWidth() - markerWidth),
                       naturalMarkerLeft)
        : naturalMarkerLeft;
    graphics.drawText("::", markerLeft, 0, markerWidth, getHeight(),
                      getJustificationType(), false);
}

void DuskAudioProcessorEditor::ParameterDragLabel::mouseDrag(
    const juce::MouseEvent& event)
{
    if (event.getDistanceFromDragStart() < 4)
        return;
    const auto parameterId = parameterIdProvider != nullptr
        ? parameterIdProvider() : juce::String();
    if (dusk::sequencer::targetChoiceForParameter(parameterId) <= 0)
        return;
    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
        if (! container->isDragAndDropActive())
            container->startDragging(
                juce::var(juce::String(sequencerTargetDragPrefix) + parameterId),
                this);
}

void DuskAudioProcessorEditor::FilterTypeButton::paintButton(
    juce::Graphics& g, bool highlighted, bool down)
{
    const bool selected = getToggleState();
    const auto fill = selected
        ? duskTheme::ink(*this, knobIndicatorColour).withAlpha(0.24f)
        : duskTheme::ink(*this, juce::Colour(0xff1c2229));
    g.setColour(highlighted || down ? fill.brighter(0.12f) : fill);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 2.6f);
    g.setColour(selected ? duskTheme::ink(*this, knobIndicatorColour)
                         : duskTheme::ink(*this, knobTrackColour));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f),
                           2.6f, selected ? 1.2f : 0.7f);

    const auto icon = getLocalBounds().toFloat().reduced(3.0f, 3.1f);
    const float left = icon.getX();
    const float right = icon.getRight();
    const float top = icon.getY();
    const float middle = icon.getCentreY();
    const float bottom = icon.getBottom();
    const float centre = icon.getCentreX();
    juce::Path curve;
    switch (mode)
    {
        case 0: // LPF
            curve.startNewSubPath(left, top + 1.0f);
            curve.lineTo(centre - 1.0f, top + 1.0f);
            curve.quadraticTo(centre + 1.5f, top + 1.0f,
                              right - 1.5f, bottom - 0.4f);
            curve.lineTo(right, bottom - 0.4f);
            break;
        case 1: // BPF
            curve.startNewSubPath(left, bottom - 0.4f);
            curve.quadraticTo(centre - 2.0f, bottom - 0.4f,
                              centre, top + 0.4f);
            curve.quadraticTo(centre + 2.0f, bottom - 0.4f,
                              right, bottom - 0.4f);
            break;
        case 2: // HPF
            curve.startNewSubPath(left, bottom - 0.4f);
            curve.lineTo(left + 1.5f, bottom - 0.4f);
            curve.quadraticTo(centre - 1.5f, top + 1.0f,
                              centre + 1.0f, top + 1.0f);
            curve.lineTo(right, top + 1.0f);
            break;
        case 3: // NOTCH
            curve.startNewSubPath(left, middle - 1.8f);
            curve.lineTo(centre - 2.0f, middle - 1.8f);
            curve.quadraticTo(centre, bottom,
                              centre + 2.0f, middle - 1.8f);
            curve.lineTo(right, middle - 1.8f);
            break;
        case 4: // PEAK
            curve.startNewSubPath(left, middle + 1.7f);
            curve.lineTo(centre - 1.7f, middle + 1.7f);
            curve.quadraticTo(centre, top,
                              centre + 1.7f, middle + 1.7f);
            curve.lineTo(right, middle + 1.7f);
            break;
        case 5: // LO SHELF
            curve.startNewSubPath(left, top + 1.0f);
            curve.lineTo(centre - 2.0f, top + 1.0f);
            curve.quadraticTo(centre, top + 1.0f,
                              centre + 2.0f, middle + 1.4f);
            curve.lineTo(right, middle + 1.4f);
            break;
        case 6: // HI SHELF
            curve.startNewSubPath(left, middle + 1.4f);
            curve.lineTo(centre - 2.0f, middle + 1.4f);
            curve.quadraticTo(centre, top + 1.0f,
                              centre + 2.0f, top + 1.0f);
            curve.lineTo(right, top + 1.0f);
            break;
        case 7: // BELL
            curve.startNewSubPath(left, middle + 1.7f);
            curve.cubicTo(centre - 4.0f, middle + 1.7f,
                          centre - 3.7f, top + 0.5f,
                          centre, top + 0.5f);
            curve.cubicTo(centre + 3.7f, top + 0.5f,
                          centre + 4.0f, middle + 1.7f,
                          right, middle + 1.7f);
            break;
        default: // TILT
            curve.startNewSubPath(left, bottom - 0.6f);
            curve.lineTo(right, top + 0.6f);
            break;
    }

    g.setColour(selected ? duskTheme::ink(*this, knobIndicatorColour)
                         : duskTheme::ink(*this, knobLabelColour));
    g.strokePath(curve, juce::PathStrokeType(
        1.25f, juce::PathStrokeType::curved,
        juce::PathStrokeType::rounded));
    if (mode == 8)
        g.fillEllipse(centre - 1.0f, middle - 1.0f, 2.0f, 2.0f);
}

DuskAudioProcessorEditor::LookAndFeel::LookAndFeel(
    bool compactPopupFont)
    : useCompactPopupFont(compactPopupFont)
{
    setColour(juce::Slider::textBoxTextColourId, knobValueColour);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff14181d));
    setColour(juce::PopupMenu::textColourId, knobValueColour);
    setColour(juce::PopupMenu::highlightedBackgroundColourId,
              juce::Colour(0xff2a3037));
    setColour(juce::PopupMenu::highlightedTextColourId,
              knobValueColour);
}

void DuskAudioProcessorEditor::LookAndFeel::setThemePalette(
    const duskTheme::Palette& palette)
{
    componentPalette = &palette;
    setColour(juce::Slider::textBoxTextColourId,
              duskTheme::colour(palette, duskTheme::value));
    setColour(juce::PopupMenu::backgroundColourId,
              duskTheme::colour(palette, duskTheme::menuBackground));
    setColour(juce::PopupMenu::textColourId,
              duskTheme::colour(palette, duskTheme::value));
    setColour(juce::PopupMenu::highlightedBackgroundColourId,
              duskTheme::colour(palette, duskTheme::menuHighlight));
    setColour(juce::PopupMenu::highlightedTextColourId,
              duskTheme::colour(palette, duskTheme::value));
    popupBorderColour = duskTheme::colour(
        palette, duskTheme::effectAccent);
}

juce::Font DuskAudioProcessorEditor::LookAndFeel::getPopupMenuFont()
{
    auto font = juce::LookAndFeel_V4::getPopupMenuFont();
    if (useCompactPopupFont)
        font.setHeight(juce::jmax(9.0f, font.getHeight() - 1.5f));
    return font;
}

juce::Font DuskAudioProcessorEditor::LookAndFeel::getComboBoxFont(
    juce::ComboBox& box)
{
    auto font = juce::LookAndFeel_V4::getComboBoxFont(box);
    font.setHeight(font.getHeight() * 0.85f);
    return font;
}

void DuskAudioProcessorEditor::LookAndFeel::drawComboBoxTextWhenNothingSelected(
    juce::Graphics& g, juce::ComboBox& box, juce::Label& label)
{
    // JUCE paints the empty caption in ComboBox coordinates, whereas a
    // selected value is painted at the child label's actual origin.
    if (box.getName() == "User Sequence"
        && static_cast<bool>(box.getProperties().getWithDefault("compactClosedCombo", false)))
    {
        const juce::Graphics::ScopedSaveState saved(g);
        g.setOrigin(label.getX(), label.getY());
        if (sequencerDimmed(box))
        {
            // Match the selected-value label's disabled ink and text bounds.
            // JUCE's native placeholder uses a different shade, so bypass it
            // only while this USER selector is visually dimmed.
            g.setColour(sequencerDisabledText(label));
            g.setFont(label.getFont());
            g.drawFittedText(box.getTextWhenNothingSelected(),
                             label.getBorderSize().subtractedFrom(label.getLocalBounds()),
                             label.getJustificationType(), 1, label.getMinimumHorizontalScale());
        }
        else
            juce::LookAndFeel_V4::drawComboBoxTextWhenNothingSelected(g, box, label);
        return;
    }
    juce::LookAndFeel_V4::drawComboBoxTextWhenNothingSelected(g, box, label);
}

void DuskAudioProcessorEditor::LookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    if (! sequencerDimmed(label) || label.isBeingEdited())
    {
        juce::LookAndFeel_V4::drawLabel(g, label);
        return;
    }
    g.fillAll(label.findColour(juce::Label::backgroundColourId));
    g.setColour(sequencerDisabledText(label));
    g.setFont(label.getFont());
    g.drawFittedText(label.getText(), label.getBorderSize().subtractedFrom(label.getLocalBounds()),
                     label.getJustificationType(), 1, label.getMinimumHorizontalScale());
}

namespace { constexpr int compactComboArrowSpace = 18; }
void DuskAudioProcessorEditor::LookAndFeel::drawComboBox(
    juce::Graphics& g, int width, int height, bool, int, int,
    int, int, juce::ComboBox& box)
{
    const ScopedSequencerGraphicsDim dim(g, box);
    const juce::Rectangle<float> bounds(0.0f,0.0f,static_cast<float>(width),static_cast<float>(height));
    const float radius = 3.0f;
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds,radius);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds.reduced(0.5f),radius,1.0f);
    const float x = static_cast<float>(width) - 10.0f, y = static_cast<float>(height) * 0.5f;
    juce::Path chevron;
    chevron.startNewSubPath(x-5.5f,y-2.0f);
    chevron.lineTo(x,y+3.0f);
    chevron.lineTo(x+5.5f,y-2.0f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId).withAlpha(box.isEnabled()?0.9f:0.2f));
    g.strokePath(chevron,juce::PathStrokeType(2.0f));
}

void DuskAudioProcessorEditor::LookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(2,1,juce::jmax(0,box.getWidth()-compactComboArrowSpace-2),juce::jmax(0,box.getHeight()-2));
    label.setBorderSize(juce::BorderSize<int>(0,1,0,1));
    label.setFont(getComboBoxFont(box));
}

juce::Label* DuskAudioProcessorEditor::LookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(juce::Font(juce::FontOptions(12.5f)));
    return label;
}

void DuskAudioProcessorEditor::LookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float position, float startAngle, float endAngle, juce::Slider& slider)
{
    const ScopedSequencerGraphicsDim dim(g, slider);
    if (slider.getProperties().contains("animatedNormalised"))
        position = juce::jlimit(0.0f, 1.0f, static_cast<float>(
            slider.getProperties()["animatedNormalised"]));
    const auto knobExtent = static_cast<float>(juce::jmin(width, height));
    const auto standardRadius = knobExtent * 0.40f + 2.0f;
    const auto radius = static_cast<bool>(slider.getProperties().getWithDefault(
        "afterglowTopBarKnob", false))
        ? juce::jmin(standardRadius, knobExtent * 0.5f - 2.0f)
        : standardRadius;
    const auto centre = juce::Point<float>(static_cast<float>(x + width) * 0.5f,
                                           static_cast<float>(y + height) * 0.5f);
    const auto angle = startAngle + position * (endAngle - startAngle);
    // Gate knobs remain editable in OFF but must use the same disabled
    // palette as an inactive modulation sequencer, not dimmed active ink.
    const bool enabled = slider.isEnabled() && ! sequencerDimmed(slider);
    const auto trackColour = enabled ? duskTheme::ink(*this, knobTrackColour) : duskTheme::ink(*this, juce::Colour(0xff25292e));
    const auto bodyColour = enabled ? duskTheme::ink(*this, knobBodyColour) : duskTheme::ink(*this, juce::Colour(0xff202328));
    auto indicatorColour = enabled ? (static_cast<bool>(slider.getProperties().getWithDefault("themeHsl",false))
            ? slider.findColour(juce::Slider::rotarySliderFillColourId)
            : duskTheme::ink(*this, slider.findColour(juce::Slider::rotarySliderFillColourId)))
                                   : duskTheme::ink(*this, juce::Colour(0xff555b63));

    if (enabled && slider.isMouseOverOrDragging())
        indicatorColour = indicatorColour.brighter(0.10f);

    float fillStartAngle = startAngle;
    float fillEndAngle = angle;
    if (static_cast<bool>(slider.getProperties().getWithDefault("hasCentreDetent", false)))
    {
        const double centreDetent = static_cast<double>(slider.getProperties()
            .getWithDefault("centreDetentValue", 0.0));
        const auto normalisedCentre = static_cast<float>(slider.getNormalisableRange()
            .convertTo0to1(centreDetent));
        const float centreAngle = startAngle + normalisedCentre * (endAngle - startAngle);
        fillStartAngle = juce::jmin(angle, centreAngle);
        fillEndAngle = juce::jmax(angle, centreAngle);
    }

    constexpr float ringThickness = 2.0f;
    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius,
                        0.0f, startAngle, endAngle, true);
    g.setColour(trackColour);
    g.strokePath(track, juce::PathStrokeType(ringThickness,
                                              juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    if (std::abs(fillEndAngle - fillStartAngle) > 0.0001f)
    {
        juce::Path fill;
        fill.addCentredArc(centre.x, centre.y, radius, radius,
                           0.0f, fillStartAngle, fillEndAngle, true);
        g.setColour(indicatorColour);
        g.strokePath(fill, juce::PathStrokeType(ringThickness,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    g.setColour(bodyColour);
    g.fillEllipse(centre.x - radius * 0.72f,
                  centre.y - radius * 0.72f,
                  radius * 1.44f,
                  radius * 1.44f);
    g.setColour(indicatorColour);
    g.drawLine(centre.x, centre.y,
               centre.x + std::sin(angle) * radius * 0.58f,
               centre.y - std::cos(angle) * radius * 0.58f,
               2.0f);
}

void DuskAudioProcessorEditor::LookAndFeel::drawLinearSlider(
    juce::Graphics& graphics, int x, int y, int width, int height,
    float sliderPosition, float minSliderPosition, float maxSliderPosition,
    juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (slider.getProperties().contains("animatedNormalised"))
    {
        const float animated = juce::jlimit(
            0.0f, 1.0f, static_cast<float>(
                slider.getProperties()["animatedNormalised"]));
        sliderPosition = style == juce::Slider::LinearVertical
            ? static_cast<float>(y + height - 1)
                - animated * static_cast<float>(height - 2)
            : static_cast<float>(x + 1)
                + animated * static_cast<float>(width - 2);
    }
    if (style != juce::Slider::LinearVertical
        && style != juce::Slider::LinearHorizontal)
    {
        juce::LookAndFeel_V4::drawLinearSlider(
            graphics, x, y, width, height, sliderPosition,
            minSliderPosition, maxSliderPosition, style, slider);
        return;
    }

    const bool enabled = slider.isEnabled();
    const auto accent = enabled
        ? (static_cast<bool>(slider.getProperties().getWithDefault(
               "themeHsl", false))
               ? slider.findColour(juce::Slider::rotarySliderFillColourId)
               : duskTheme::ink(*this, slider.findColour(
                     juce::Slider::rotarySliderFillColourId)))
        : duskTheme::ink(*this, juce::Colour(0xff555b63));
    if (style == juce::Slider::LinearHorizontal)
    {
        const float left = static_cast<float>(x + 1);
        const float right = static_cast<float>(x + width - 1);
        const float centreX = 0.5f * (left + right);
        const float centreY = static_cast<float>(y + height / 2);
        graphics.setColour(enabled
            ? duskTheme::ink(*this, juce::Colour(0xffb5bac0)).withAlpha(0.86f)
            : duskTheme::ink(*this, juce::Colour(0xff555b63)).withAlpha(0.58f));
        graphics.drawLine(left, centreY, right, centreY, 1.25f);
        graphics.drawLine(centreX, centreY - 4.0f,
                          centreX, centreY + 4.0f, 1.0f);
        graphics.setColour(accent);
        graphics.fillRoundedRectangle(sliderPosition - 2.0f,
                                      centreY - 6.0f,
                                      4.0f, 12.0f, 1.0f);
        return;
    }

    const float centreX = static_cast<float>(x + width / 2);
    const float top = static_cast<float>(y + 1);
    const float bottom = static_cast<float>(y + height - 1);
    const float centreY = 0.5f * (top + bottom);
    graphics.setColour(enabled
        ? duskTheme::ink(*this, knobTrackColour).withAlpha(0.90f)
        : duskTheme::ink(*this, juce::Colour(0xff555b63)).withAlpha(0.58f));
    graphics.drawLine(centreX, top, centreX, bottom, 1.25f);
    graphics.setColour(accent.withAlpha(enabled ? 0.92f : 0.42f));
    graphics.drawLine(centreX, centreY, centreX, sliderPosition, 2.6f);
    graphics.setColour(enabled
        ? duskTheme::ink(*this, knobTrackColour).withAlpha(0.90f)
        : duskTheme::ink(*this, juce::Colour(0xff555b63)).withAlpha(0.58f));
    graphics.drawLine(centreX - 4.0f, centreY,
                      centreX + 4.0f, centreY, 1.0f);
    graphics.setColour(accent);
    graphics.fillRoundedRectangle(centreX - 6.0f,
                                  sliderPosition - 2.0f,
                                  12.0f, 4.0f, 1.0f);
}

void DuskAudioProcessorEditor::LookAndFeel::drawToggleButton(
    juce::Graphics& g, juce::ToggleButton& button,
    bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool ledOnly = static_cast<bool>(button.getProperties().getWithDefault("ledOnly", false));
    const bool statusLedOnly = static_cast<bool>(
        button.getProperties().getWithDefault("statusLedOnly", false));
    const bool snowflakeIcon = static_cast<bool>(
        button.getProperties().getWithDefault("snowflakeIcon", false));
    const bool listIcon = static_cast<bool>(
        button.getProperties().getWithDefault("listIcon", false));
    const bool swapFiltersIcon = static_cast<bool>(
        button.getProperties().getWithDefault("swapFiltersIcon", false));
    const bool themeGearIcon = static_cast<bool>(
        button.getProperties().getWithDefault("themeGearIcon", false));
    const int presetArrowDirection = static_cast<int>(
        button.getProperties().getWithDefault("presetArrowDirection", 0));
    const bool saveIcon = static_cast<bool>(
        button.getProperties().getWithDefault("saveIcon", false));
    const bool saveAsIcon = static_cast<bool>(
        button.getProperties().getWithDefault("saveAsIcon", false));
    const bool folderIcon = static_cast<bool>(
        button.getProperties().getWithDefault("folderIcon", false));
    const bool rangeLinkIcon = static_cast<bool>(
        button.getProperties().getWithDefault("rangeLinkIcon", false));
    const bool midiIcon = static_cast<bool>(
        button.getProperties().getWithDefault("midiLearnIcon", false));
    const bool yellowActive = static_cast<bool>(
        button.getProperties().getWithDefault("yellowActive", false));
    const bool randomIcon = static_cast<bool>(
        button.getProperties().getWithDefault("randomIcon", false));
    const bool mixLockIcon = static_cast<bool>(
        button.getProperties().getWithDefault("mixLockIcon", false));
    const bool sequencerLabelStyle = static_cast<bool>(
        button.getProperties().getWithDefault("sequencerLabelStyle", false));
    const bool compactFilterRadio = static_cast<bool>(
        button.getProperties().getWithDefault("compactFilterRadio", false));
    const bool compactRadioToggle = static_cast<bool>(
        button.getProperties().getWithDefault("compactRadioToggle", false));
    const bool standardTextButton = static_cast<bool>(
        button.getProperties().getWithDefault("standardTextButton", false));
    const bool viewSwitcherBorder = static_cast<bool>(
        button.getProperties().getWithDefault("viewSwitcherBorder", false));
    const bool invisibleButton = static_cast<bool>(
        button.getProperties().getWithDefault("invisibleButton", false));
    if (invisibleButton)
        return;
    const bool dimmed = sequencerDimmed(button);
    if (dimmed)
    {
        shouldDrawButtonAsHighlighted = false;
        shouldDrawButtonAsDown = false;
    }
    if (compactRadioToggle)
    {
        dca::compactRadio::draw(g, button,
                                shouldDrawButtonAsHighlighted,
                                shouldDrawButtonAsDown,
                                [this](juce::Colour colour)
                                {
                                    return duskTheme::ink(*this, colour);
                                });
        return;
    }
    const bool active = static_cast<bool>(button.getProperties().getWithDefault(
        "animatedToggleState", button.getToggleState()));
    const bool enabled = button.isEnabled() && ! dimmed;
    auto activeColour = ledOnly
        ? duskTheme::ink(*this, juce::Colour(0xffff9363))
        : duskTheme::ink(*this, controlAccentColour);
    const auto configuredColour = button.getProperties()
        .getWithDefault("activeColour", juce::var()).toString();
    if (configuredColour.isNotEmpty())
        activeColour = duskTheme::ink(
            *this, juce::Colour::fromString(configuredColour));

    if (shouldDrawButtonAsHighlighted)
        activeColour = activeColour.brighter(0.10f);
    if (shouldDrawButtonAsDown)
        activeColour = activeColour.darker(0.15f);

    if (viewSwitcherBorder)
    {
        const auto selectorBounds = bounds.reduced(0.5f);
        g.setColour(shouldDrawButtonAsHighlighted
            ? duskTheme::ink(*this, knobLabelColour).withAlpha(0.92f)
            : duskTheme::ink(*this, juce::Colour(0xff59616a)));
        g.drawRoundedRectangle(selectorBounds, 3.0f,
                               shouldDrawButtonAsDown ? 1.5f : 1.0f);
        return;
    }

    if (rangeLinkIcon)
    {
        paintCircularLinkButton(g, button, active, enabled, shouldDrawButtonAsHighlighted,
                                shouldDrawButtonAsDown);
        return;
    }

    if (snowflakeIcon || listIcon || themeGearIcon || swapFiltersIcon
        || presetArrowDirection != 0
        || saveIcon || saveAsIcon || folderIcon
        || randomIcon || mixLockIcon || standardTextButton || midiIcon)
    {
        const auto buttonBounds = bounds.reduced(0.5f);
        if (! mixLockIcon)
        {
            g.setColour(active && enabled
                            ? (yellowActive ? duskTheme::ink(*this, juce::Colour(0xff47432c))
                                            : activeColour.darker(0.32f))
                                         : duskTheme::ink(*this, juce::Colour(0xff242a30)));
            g.fillRoundedRectangle(buttonBounds, 3.0f);
            g.setColour(active && enabled
                            ? (yellowActive ? duskTheme::ink(*this, knobIndicatorColour)
                                            : activeColour.brighter(0.12f))
                                         : (shouldDrawButtonAsHighlighted
                                                ? duskTheme::ink(*this, knobLabelColour)
                                                : duskTheme::ink(*this, juce::Colour(0xff59616a))));
            g.drawRoundedRectangle(buttonBounds, 3.0f, 1.0f);
        }

        const auto iconColour = mixLockIcon
            ? (active && enabled ? activeColour
                                 : duskTheme::ink(*this, juce::Colour(0xff69717b)))
            : presetArrowDirection != 0
            ? duskTheme::ink(*this, knobIndicatorColour).withAlpha(enabled ? 0.9f : 0.2f)
            : (enabled
                   ? (active ? (yellowActive
                                    ? duskTheme::ink(*this, knobIndicatorColour).brighter(0.12f)
                                    : juce::Colours::white)
                             : duskTheme::ink(*this, knobValueColour))
                   : duskTheme::ink(*this, knobLabelColour).darker(0.45f));
        g.setColour(iconColour);
        if (mixLockIcon)
        {
            const auto centre = bounds.getCentre();
            const auto body = juce::Rectangle<float>(10.0f, 8.0f)
                .withCentre(centre.translated(0.0f, 2.5f));
            const auto shackle = juce::Rectangle<float>(7.0f, 8.0f)
                .withCentre(centre.translated(0.0f, -2.0f));
            g.drawRoundedRectangle(shackle, 3.5f, 1.5f);
            g.fillRoundedRectangle(body, 1.5f);
            g.setColour(duskTheme::ink(*this, juce::Colour(0xff242a30)));
            g.fillEllipse(centre.x - 1.0f, centre.y + 1.0f,
                          2.0f, 2.0f);
        }
        else if (swapFiltersIcon)
        {
            // Two opposing horizontal arrows, in the shared monochrome ink.
            const auto c = bounds.getCentre();
            juce::Path arrows;
            arrows.startNewSubPath(c.x - 7.0f, c.y - 3.5f);
            arrows.lineTo(c.x + 7.0f, c.y - 3.5f);
            arrows.startNewSubPath(c.x + 3.5f, c.y - 7.0f);
            arrows.lineTo(c.x + 7.0f, c.y - 3.5f);
            arrows.lineTo(c.x + 3.5f, c.y);
            arrows.startNewSubPath(c.x + 7.0f, c.y + 3.5f);
            arrows.lineTo(c.x - 7.0f, c.y + 3.5f);
            arrows.startNewSubPath(c.x - 3.5f, c.y);
            arrows.lineTo(c.x - 7.0f, c.y + 3.5f);
            arrows.lineTo(c.x - 3.5f, c.y + 7.0f);
            g.strokePath(arrows, juce::PathStrokeType(1.5f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else if (midiIcon)
        {
            dusk::artwork::drawMidiLearnIcon(g, bounds, iconColour);
        }
        else if (randomIcon)
        {
            g.setFont(juce::Font(juce::FontOptions(
                15.0f, juce::Font::bold)));
            g.drawText("!!!", button.getLocalBounds(),
                       juce::Justification::centred, false);
        }
        else if (standardTextButton)
        {
            g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
            g.drawFittedText(button.getButtonText(),
                             (static_cast<bool>(button.getProperties().getWithDefault("hasSequencerPower", false))
                                 ? button.getLocalBounds().withTrimmedLeft(16)
                                 : button.getLocalBounds()).reduced(5, 2),
                             juce::Justification::centred, 1);
        }
        else if (snowflakeIcon)
        {
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight())
                               * 0.275f;
            for (int axis = 0; axis < 3; ++axis)
            {
                const float angle = static_cast<float>(axis)
                                  * juce::MathConstants<float>::pi / 3.0f;
                const juce::Point<float> direction(std::cos(angle),
                                                    std::sin(angle));
                g.drawLine(centre.x - direction.x * radius,
                           centre.y - direction.y * radius,
                           centre.x + direction.x * radius,
                           centre.y + direction.y * radius, 1.5f);
            }
            g.fillEllipse(centre.x - 1.25f, centre.y - 1.25f, 2.5f, 2.5f);
        }
        else if (themeGearIcon)
        {
            duskTheme::drawGearIcon(g, bounds);
        }
        else if (listIcon)
        {
            const float left = bounds.getX() + bounds.getWidth() * 0.26f;
            const float lineLeft = bounds.getX() + bounds.getWidth() * 0.43f;
            const float lineRight = bounds.getRight() - bounds.getWidth() * 0.22f;
            for (int row = 0; row < 3; ++row)
            {
                const float y = bounds.getY() + bounds.getHeight()
                              * (0.31f + static_cast<float>(row) * 0.19f);
                g.fillEllipse(left - 1.25f, y - 1.25f, 2.5f, 2.5f);
                g.drawLine(lineLeft, y, lineRight, y, 1.5f);
            }
        }
        else if (presetArrowDirection != 0)
        {
            const auto centre = bounds.getCentre();
            const float arrowScale = static_cast<bool>(
                button.getProperties().getWithDefault(
                    "compactPresetArrow", false)) ? 0.75f : 1.0f;
            const float innerOffset = 2.0f * arrowScale;
            const float pointOffset = 3.0f * arrowScale;
            const float halfHeight = 7.0f * arrowScale;
            juce::Path arrow;
            if (presetArrowDirection < 0)
            {
                arrow.startNewSubPath(centre.x + innerOffset,
                                      centre.y - halfHeight);
                arrow.lineTo(centre.x - pointOffset, centre.y);
                arrow.lineTo(centre.x + innerOffset,
                             centre.y + halfHeight);
            }
            else
            {
                arrow.startNewSubPath(centre.x - innerOffset,
                                      centre.y - halfHeight);
                arrow.lineTo(centre.x + pointOffset, centre.y);
                arrow.lineTo(centre.x - innerOffset,
                             centre.y + halfHeight);
            }
            g.strokePath(arrow, juce::PathStrokeType(2.0f * arrowScale));
        }
        else if (folderIcon)
        {
            const auto icon = juce::Rectangle<float>(14.0f, 10.0f)
                .withCentre(bounds.getCentre().translated(0.0f, 1.0f));
            g.fillRoundedRectangle(icon, 1.5f);
            g.fillRect(icon.getX() + 1.5f, icon.getY() - 2.0f,
                       5.0f, 3.0f);
        }
        else
        {
            const auto icon = bounds.withSizeKeepingCentre(14.0f, 14.0f);

            g.drawRoundedRectangle(icon, 1.5f, 1.4f);
            g.fillRect(icon.getX() + 3.0f, icon.getY(),
                       icon.getWidth() - 6.0f, 5.0f);
            g.setColour(duskTheme::ink(*this, juce::Colour(0xff242a30)));
            g.fillRect(icon.getX() + 5.0f, icon.getY() + 1.0f,
                       icon.getWidth() - 9.0f, 3.0f);
            g.setColour(iconColour);
            g.drawRect(icon.getX() + 3.5f, icon.getBottom() - 7.0f,
                       icon.getWidth() - 7.0f, 5.0f, 1.2f);

            if (saveAsIcon)
            {
                const auto pencilStart = juce::Point<float>(
                    icon.getRight() - 4.0f, icon.getBottom() + 2.5f);
                const auto pencilEnd = juce::Point<float>(
                    icon.getRight() + 3.0f, icon.getBottom() - 4.5f);
                g.drawLine({ pencilStart, pencilEnd }, 2.8f);
                g.fillEllipse(pencilEnd.x - 1.6f, pencilEnd.y - 1.6f,
                              3.2f, 3.2f);
                g.drawLine(pencilStart.x - 1.3f, pencilStart.y + 1.3f,
                           pencilStart.x + 1.3f, pencilStart.y - 1.3f,
                           1.3f);
            }
        }
        return;
    }

    const bool centredLed = ledOnly || statusLedOnly;
    const float configuredLedDiameter = static_cast<float>(
        button.getProperties().getWithDefault("ledDiameter", -1.0f));
    const float diameter = configuredLedDiameter > 0.0f
                         ? configuredLedDiameter
                         : centredLed
                             ? juce::jmin(bounds.getWidth(),
                                          bounds.getHeight()) - 6.0f
                             : dca::compactRadio::labelLedDiameter(button);
    const juce::Font toggleFont(compactFilterRadio
        ? juce::FontOptions(9.0f, juce::Font::bold)
        : sequencerLabelStyle
            ? juce::FontOptions(10.5f, juce::Font::bold)
            : juce::FontOptions(11.0f));
    const float textWidth = statusLedOnly ? 0.0f
        : juce::GlyphArrangement::getStringWidth(toggleFont, button.getButtonText());
    const float contentWidth = diameter + 5.0f + textWidth;
    const float contentX = bounds.getCentreX() - contentWidth * 0.5f;
    const float fixedLedCentreX = static_cast<float>(button.getProperties()
        .getWithDefault("fixedLedCentreX", -1.0f));
    const juce::Point<float> centre = centredLed
        ? bounds.getCentre()
        : juce::Point<float>(fixedLedCentreX >= 0.0f
                                 ? fixedLedCentreX
                                 : contentX + diameter * 0.5f,
                             bounds.getCentreY());
    const auto ledBounds = juce::Rectangle<float>(diameter, diameter).withCentre(centre);
    const bool dimLabelLed = ! centredLed && sequencerLabelStyle && sequencerDimmed(button);
    if (dimLabelLed)
        g.beginTransparencyLayer(sequencerDisabledOpacity);
    if (active && enabled)
    {
        g.setColour(activeColour.withAlpha(0.20f));
        g.fillEllipse(dca::compactRadio::unclippedGlow(ledBounds, bounds));
    }

    if (statusLedOnly)
    {
        const auto disabledActiveColour = activeColour.darker(0.72f);
        g.setColour(enabled
            ? (active ? activeColour : duskTheme::ink(*this, juce::Colour(0xff343940)))
            : (active ? disabledActiveColour : duskTheme::ink(*this, juce::Colour(0xff282c31))));
        g.fillEllipse(ledBounds);
        g.setColour(enabled
            ? (active ? activeColour.brighter(0.30f) : duskTheme::ink(*this, juce::Colour(0xff596069)))
            : (active ? disabledActiveColour.brighter(0.12f)
                      : duskTheme::ink(*this, juce::Colour(0xff41474e))));
        g.drawEllipse(ledBounds, 1.0f);
        if (button.getButtonText().isNotEmpty())
        {
            g.setColour(enabled
                ? (active ? duskTheme::ink(*this, juce::Colour(0xff17201b)) : duskTheme::ink(*this, knobValueColour))
                : duskTheme::ink(*this, knobValueColour).darker(0.45f));
            g.setFont(juce::Font(juce::FontOptions(
                juce::jlimit(8.0f, 10.5f, diameter * 0.62f),
                juce::Font::bold)));
            g.drawText(button.getButtonText(), ledBounds.toNearestInt(),
                       juce::Justification::centred, false);
        }
        return;
    }

    if (ledOnly)
    {
        g.setColour(duskTheme::ink(*this, juce::Colour(0xff24282e)));
        g.fillEllipse(ledBounds);
        g.setColour(active ? activeColour : duskTheme::ink(*this, juce::Colour(0xff69717b)));
        g.drawEllipse(ledBounds, 1.0f);

        const float iconRadius = diameter * 0.285f;
        const float gapAngle = juce::MathConstants<float>::pi * 0.23f;
        juce::Path powerRing;
        powerRing.addCentredArc(centre.x, centre.y, iconRadius, iconRadius, 0.0f,
                               gapAngle,
                               juce::MathConstants<float>::twoPi - gapAngle,
                               true);
        g.strokePath(powerRing, juce::PathStrokeType(1.8f,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        g.drawLine(centre.x, centre.y - iconRadius * 0.82f,
                   centre.x, centre.y + iconRadius * 0.10f, 1.8f);
        return;
    }

    // Compact filter selectors use Transform's radio treatment: a dark
    // centre, grey/amber ring and a small amber dot for the selected item.
    g.setColour(compactFilterRadio
        ? duskTheme::ink(*this, juce::Colour(0xff24282e))
        : (active ? activeColour : duskTheme::ink(*this, juce::Colour(0xff343940))));
    g.fillEllipse(ledBounds);
    g.setColour(active ? activeColour.brighter(0.30f) : duskTheme::ink(*this, juce::Colour(0xff596069)));
    g.drawEllipse(ledBounds, 1.0f);
    if (compactFilterRadio && active)
    {
        g.setColour(activeColour);
        g.fillEllipse(ledBounds.reduced(2.5f));
    }

    if (dimLabelLed)
        g.endTransparencyLayer();
    g.setColour(dimLabelLed ? sequencerDisabledText(button)
        : (button.isEnabled() ? button.findColour(juce::ToggleButton::textColourId)
                              : duskTheme::ink(*this, knobLabelColour).darker(0.35f)));
    g.setFont(toggleFont);
    const int textX = juce::roundToInt(fixedLedCentreX >= 0.0f
        ? centre.x + diameter * 0.5f + 5.0f
        : contentX + diameter + 5.0f);
    g.drawFittedText(button.getButtonText(), textX, 0,
                     juce::jmax(0, button.getWidth() - textX), button.getHeight(),
                     juce::Justification::centredLeft, 1);
}

void DuskAudioProcessorEditor::LookAndFeel::drawPopupMenuItem(
    juce::Graphics& g, const juce::Rectangle<int>& area,
    bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
    bool hasSubMenu, const juce::String& text,
    const juce::String& shortcutKeyText, const juce::Drawable* icon,
    const juce::Colour* textColour)
{
    const auto insetArea = area.withTrimmedLeft(3).withTrimmedRight(3);
    juce::LookAndFeel_V4::drawPopupMenuItem(
        g, insetArea, isSeparator, isActive, isHighlighted, isTicked,
        hasSubMenu, text, shortcutKeyText, icon, textColour);
}

void DuskAudioProcessorEditor::LookAndFeel::drawPopupMenuSectionHeader(
    juce::Graphics& g, const juce::Rectangle<int>& area,
    const juce::String& sectionName)
{
    auto font = getPopupMenuFont();
    const auto itemTextBounds = area.reduced(1);
    font.setHeight(juce::jmin(
        font.getHeight(),
        static_cast<float>(itemTextBounds.getHeight()) / 1.3f));
    g.setFont(font.boldened());
    g.setColour(findColour(juce::PopupMenu::headerTextColourId));
    g.drawFittedText(sectionName, area.reduced(12, 0),
                     juce::Justification::centredLeft, 1, 1.0f);
}

void DuskAudioProcessorEditor::LookAndFeel::
getIdealPopupMenuSectionHeaderSizeWithOptions(
    const juce::String& text, int standardMenuItemHeight,
    int& idealWidth, int& idealHeight,
    const juce::PopupMenu::Options& options)
{
    const int rowHeight = options.getStandardItemHeight() > 0
        ? options.getStandardItemHeight() : standardMenuItemHeight;
    getIdealPopupMenuItemSizeWithOptions(
        text, false, rowHeight,
        idealWidth, idealHeight, options);
    if (rowHeight > 0)
        idealHeight = rowHeight;
}

void DuskAudioProcessorEditor::LookAndFeel::drawPopupMenuBackground(
    juce::Graphics& g, int width, int height)
{
    g.fillAll(duskTheme::ink(*this, juce::Colour(0xff14181d)));
    g.setColour(popupBorderColour);
    g.drawRect(0, 0, width, height, 2);
}

juce::PopupMenu::Options
DuskAudioProcessorEditor::LookAndFeel::getOptionsForComboBoxPopupMenu(
    juce::ComboBox& box, juce::Label& label)
{
    const bool useTwoColumns = static_cast<bool>(
        box.getProperties().getWithDefault("twoColumnPopup", false));
    return juce::PopupMenu::Options()
        .withTargetComponent(&box)
        .withTargetScreenArea(box.getScreenBounds())
        .withPreferredPopupDirection(
            juce::PopupMenu::Options::PopupDirection::downwards)
        .withMinimumWidth(box.getWidth())
        .withMinimumNumColumns(useTwoColumns ? 2 : 1)
        .withMaximumNumColumns(useTwoColumns ? 2 : 1)
        .withStandardItemHeight(label.getHeight());
}

class DuskAudioProcessorEditor::MidiLearnOverlay final : public juce::Component
{
public:
    explicit MidiLearnOverlay(DuskAudioProcessorEditor& e) : editor(e)
    {
        setMouseCursor(juce::MouseCursor::NormalCursor);
    }
    void refresh()
    {
        std::vector<Target> next;
        const auto add = [&](juce::Component& component, const juce::String& id, juce::Rectangle<int> local, bool circle)
        {
            if (id.isEmpty() || !component.isShowing() || !component.isEnabled()
                || !editor.processor.isMidiLearnTarget(id)) return;
            auto b = getLocalArea(&component, local).toFloat();
            if (b.isEmpty()) return;
            for (auto& t : next)
                // The master and bank power LEDs have distinct parameter IDs.
                // Combine deliberate radio/nudge groups only as before.
                if (t.id == id && id != "sequencerEnabled")
                { t.bounds = t.bounds.getUnion(b); t.circle = false; return; }
            next.push_back({ id, b, circle, editor.processor.getMidiLearnCC(id), editor.processor.getArmedMidiLearn() == id });
        };
        const auto scan = [&](const auto& self, juce::Component& parent) -> void
        {
            for (int i = 0; i < parent.getNumChildComponents(); ++i)
            {
                auto* child = parent.getChildComponent(i);
                if (child == this || !child->isShowing()) continue;
                const auto id = child->getProperties().getWithDefault("midiLearnId", juce::var()).toString();
                if (id.isNotEmpty())
                {
                    if (auto* slider = dynamic_cast<juce::Slider*>(child))
                    {
                        const auto style = slider->getSliderStyle();
                        const bool rotary = style == juce::Slider::Rotary || style == juce::Slider::RotaryHorizontalDrag
                            || style == juce::Slider::RotaryVerticalDrag || style == juce::Slider::RotaryHorizontalVerticalDrag;
                        auto b = slider->getLookAndFeel().getSliderLayout(*slider).sliderBounds;
                        if (rotary)
                        {
                            const auto size = juce::jmin(b.getWidth(), b.getHeight());
                            const int diameter = juce::jmin(size, juce::roundToInt(size * 0.8f + 7.0f));
                            b = juce::Rectangle<int>(diameter, diameter).withCentre(b.getCentre());
                        }
                        add(*child, id, b, rotary);
                    }
                    else if (dynamic_cast<CircularTextToggle*>(child) != nullptr)
                        add(*child, id, child->getLocalBounds(), true);
                    else if (static_cast<bool>(child->getProperties().getWithDefault("sequencerBankPower", false)))
                        add(*child, id, juce::Rectangle<int>(8, 8).withCentre(child->getLocalBounds().getCentre()), true);
                    else add(*child, id, child->getLocalBounds(), false);
                    continue;
                }
                self(self, *child);
            }
        };
        scan(scan, editor.content);
        if (editor.sequencerOpen && editor.sequencerPanel != nullptr) editor.sequencerPanel->visitMidiTargetDials(add);
        if (next != targets)
        {
            targets = std::move(next);
            repaint();
            updateMouseCursor();
        }
    }
    bool hitTest(int, int) override
    {
        // Receive mouse moves across the whole panel so underlying controls
        // cannot show their own hand cursor outside a MIDI target.
        return true;
    }
    juce::MouseCursor getMouseCursor() override
    {
        // JUCE queries this when the mouse moves, including inside a single
        // overlay component. Use the real local outline hit test, not a cached
        // cursor state or the rectangular bounding box of a rotary.
        return juce::MouseCursor(find(getMouseXYRelative().toFloat(), false) != nullptr
            ? juce::MouseCursor::PointingHandCursor
            : juce::MouseCursor::NormalCursor);
    }
    void mouseEnter(const juce::MouseEvent&) override { updateMouseCursor(); }
    void mouseMove(const juce::MouseEvent&) override { updateMouseCursor(); }
    void mouseDrag(const juce::MouseEvent&) override { updateMouseCursor(); }
    void mouseDown(const juce::MouseEvent& event) override
    {
        const auto* target = find(event.position);
        if (target == nullptr) return;
        const auto id = target->id;
        if (event.mods.isRightButtonDown())
        {
            editor.processor.clearMidiLearn(id);
            editor.information.setText("MIDI LEARN | Assignment cleared.", juce::dontSendNotification);
        }
        else if (event.mods.isLeftButtonDown())
        {
            editor.processor.armMidiLearn(id);
            const auto* parameter = editor.processor.parameters.getParameter(id);
            if (dusk::sequencer::baseId(id) == "sequencerStepNudge" || id == "sequencerGateNudge")
                editor.information.setText("MIDI LEARN | Turn an absolute MIDI CC knob for "
                    + juce::String(dusk::sequencer::baseId(id) == "sequencerStepNudge" ? "STEPS" : "GATE") + " nudge.",
                    juce::dontSendNotification);
            else
                editor.information.setText("MIDI LEARN | Move a MIDI controller for " + (parameter != nullptr ? parameter->getName(64) : (dusk::sequencer::baseId(id) == "sequencerWaveform" ? juce::String("WAVEFORM") : juce::String("USER"))) + ".", juce::dontSendNotification);
        }
        refresh();
    }
    void paint(juce::Graphics& g) override
    {
        for (const auto& target : targets)
        {
            const auto colour = target.armed ? duskTheme::ink(*this, juce::Colour(0xffffd46a)) : duskTheme::ink(*this, juce::Colour(0xff69bfff));
            g.setColour(colour.withAlpha(target.cc >= 0 || target.armed ? 1.0f : 0.7f));
            if (target.circle) g.drawEllipse(target.bounds, 1.5f);
            else g.drawRoundedRectangle(target.bounds, 2.0f, 1.3f);
            if (target.cc >= 0)
            {
                const auto badge = juce::Rectangle<float>(22.0f, 12.0f).withCentre(
                    { target.bounds.getCentreX(), target.bounds.getBottom() - 3.0f });
                g.setColour(duskTheme::ink(*this, juce::Colour(0xff316b9f)));
                g.fillRoundedRectangle(badge, 3.0f);
                g.setColour(duskTheme::ink(*this, juce::Colour(0xffa8d8ff)));
                g.drawRoundedRectangle(badge, 3.0f, 0.8f);
                g.setColour(juce::Colours::white);
                g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
                g.drawText(juce::String(target.cc), badge.toNearestInt(), juce::Justification::centred, false);
            }
        }
    }
private:
    struct Target
    {
        juce::String id;
        juce::Rectangle<float> bounds;
        bool circle;
        int cc;
        bool armed;
        bool operator==(const Target& t) const { return id == t.id && bounds == t.bounds && circle == t.circle && cc == t.cc && armed == t.armed; }
    };
    const Target* find(juce::Point<float> point, bool includeBadge = true) const
    {
        for (auto it = targets.rbegin(); it != targets.rend(); ++it)
        {
            bool inside = it->bounds.contains(point);
            if (inside && it->circle)
            {
                const auto centre = it->bounds.getCentre();
                const auto dx = point.x - centre.x;
                const auto dy = point.y - centre.y;
                const auto radius = it->bounds.getWidth() * 0.5f;
                inside = dx * dx + dy * dy <= radius * radius;
            }
            if (inside || (includeBadge && it->cc >= 0
                && juce::Rectangle<float>(22.0f, 12.0f)
                    .withCentre({ it->bounds.getCentreX(),
                                  it->bounds.getBottom() - 3.0f })
                    .contains(point)))
                return &*it;
        }
        return nullptr;
    }
    DuskAudioProcessorEditor& editor;
    std::vector<Target> targets;
};

DuskAudioProcessorEditor::DuskAudioProcessorEditor(DuskAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), responseDisplay(p)
{
    const auto storedSettings = loadInterfaceSettings();
    const auto presetsDirectory = DuskAudioProcessor::getPresetsDirectory();
    loadFavouritePresets();
    const auto storedPresetFile = processor.getCurrentPresetFile();
    const auto storedPresetFolder = storedPresetFile.getParentDirectory();
    if (storedPresetFile != juce::File()
        && (storedPresetFolder == presetsDirectory
            || storedPresetFolder.isAChildOf(presetsDirectory)))
    {
        currentPresetFile = storedPresetFile;
        selectedPresetFolder = storedPresetFolder;
    }

    const auto decodeSoftwareArtwork = [](const void* data, size_t size)
    {
        const auto decoded = juce::ImageFileFormat::loadFrom(data, size);
        if (!decoded.isValid()) return juce::Image();
        juce::Image software(decoded.getFormat(), decoded.getWidth(), decoded.getHeight(), true, juce::SoftwareImageType());
        juce::Graphics graphics(software);
        graphics.drawImageAt(decoded, 0, 0);
        return software;
    };
#if defined(DCA_HAS_BACKGROUND_PNG) && DCA_HAS_BACKGROUND_PNG
    backgroundImage = decodeSoftwareArtwork(
        BinaryData::background_png, static_cast<size_t>(BinaryData::background_pngSize));
#elif defined(DCA_HAS_BACKGROUND_JPG) && DCA_HAS_BACKGROUND_JPG
    backgroundImage = decodeSoftwareArtwork(
        BinaryData::background_jpg, static_cast<size_t>(BinaryData::background_jpgSize));
#endif
    logoDrawable = juce::Drawable::createFromImageData(
        BinaryData::dusk_logo_png,
        static_cast<size_t>(BinaryData::dusk_logo_pngSize));
    lookAndFeel.setThemePalette(processor.componentPalette());
    setLookAndFeel(&lookAndFeel);
    addAndMakeVisible(content);
    content.addMouseListener(this, true);
    content.setInterceptsMouseClicks(false, true);

    logoMenuButton.setName("GUI Zoom");
    logoMenuButton.getProperties().set(contextHelpTitleProperty, "GUI Zoom");
    logoMenuButton.getProperties().set("invisibleButton", true);
    logoMenuButton.setClickingTogglesState(false);
    logoMenuButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    logoMenuButton.setTooltip(
        "Click the Dusk logo to choose a GUI zoom factor from 75% to 300%");
    logoMenuButton.onClick = [this] { showLogoZoomMenu(); };
    content.addAndMakeVisible(logoMenuButton);

    versionLabel.setText("v1.34.4", juce::dontSendNotification);
    versionLabel.setJustificationType(juce::Justification::centred);
    versionLabel.setColour(juce::Label::textColourId, knobIndicatorColour);
    versionLabel.setFont(juce::Font(juce::FontOptions(8.5f,
                                                     juce::Font::bold)));
    content.addAndMakeVisible(versionLabel);

    const auto configureViewButton = [this](
        juce::ToggleButton& button, const juce::String& tooltip,
        juce::Colour activeColour)
    {
        button.setClickingTogglesState(false);
        button.setInterceptsMouseClicks(false, false);
        button.getProperties().set("fixedLedCentreX", 10.0f);
        button.getProperties().set(
            "activeColour", activeColour.toString());
        button.setColour(juce::ToggleButton::textColourId, knobValueColour);
        button.setTooltip(tooltip);
        content.addAndMakeVisible(button);
    };
    configureViewButton(
        filterViewButton, "Show the main controls for Filter 1 and Filter 2",
        controlAccentColour);
    configureViewButton(
        designerViewButton,
        "Show both context-sensitive Filter Mode Designer areas",
        bipolarLedColour);
    if (storedSettings.mainView.equalsIgnoreCase("Designer"))
        mainView = MainView::designer;
    filterViewButton.setToggleState(mainView == MainView::filter,
                                    juce::dontSendNotification);
    designerViewButton.setToggleState(mainView == MainView::designer,
                                      juce::dontSendNotification);
    viewSwitcherButton.setName("Filter / Designer");
    viewSwitcherButton.getProperties().set(
        contextHelpTitleProperty, "Filter / Designer");
    viewSwitcherButton.getProperties().set("viewSwitcherBorder", true);
    viewSwitcherButton.setClickingTogglesState(false);
    viewSwitcherButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    viewSwitcherButton.setTooltip(
        "Click anywhere in this selector to switch between the Filter and Designer views");
    viewSwitcherButton.onClick = [this]
    {
        setMainView(mainView == MainView::filter
            ? MainView::designer : MainView::filter);
    };
    content.addAndMakeVisible(viewSwitcherButton);

    filter1DriveDial = addDial(
        "filter1Drive", "DRIVE",
        "Filter 1 distortion amount. Placement determines whether its harmonics are created before or after the selected architecture.");
    filter2DriveDial = addDial(
        "filter2Drive", "DRIVE",
        "Filter 2 distortion amount. This engine owns its distortion type, amount and placement independently from Filter 1.");
    filter1CutoffDial = addDial(
        "filter1Cutoff", "CUTOFF",
        "Filter 1 cutoff or centre frequency from 20 Hz to 20 kHz for the selected response Type.");
    filter2CutoffDial = addDial(
        "filter2Cutoff", "CUTOFF",
        "Filter 2 cutoff or centre frequency from 20 Hz to 20 kHz for the selected response Type.");
    filter1ResonanceDial = addDial(
        "filter1Resonance", "RES",
        "Filter 1 resonance. Higher values strengthen the selected architecture's cutoff feedback and peak; each architecture maps it through its own stable resonance structure.");
    filter2ResonanceDial = addDial(
        "filter2Resonance", "RES",
        "Filter 2 resonance. Each filter and architecture keeps completely independent state and settings.");
    filter1ResonanceShapeDial = addDial(
        "filter1ResonanceShape", "RS SHP",
        "Shape Filter 1's resonance response. Turn left for a restrained, gradual build or right for an earlier, more aggressive peak. The centre position preserves the original Clean SVF response.");
    filter2ResonanceShapeDial = addDial(
        "filter2ResonanceShape", "RS SHP",
        "Shape Filter 2's resonance response independently. Negative values soften the build, positive values make it more immediate, and zero preserves the original response.");
    filter1ResonanceShapeDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2ResonanceShapeDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1BassLossDial = addDial(
        "filter1BassLoss", "BS LOSS",
        "Model Filter 1's resonance-linked low-end thinning. At 0% the current Clean SVF response is unchanged; higher values progressively reduce deep bass as effective resonance rises.");
    filter2BassLossDial = addDial(
        "filter2BassLoss", "BS LOSS",
        "Model Filter 2's resonance-linked low-end thinning independently. The effect follows Resonance and Resonance Shape, and naturally disappears at the non-resonant 6 dB slope.");
    filter1BassLossDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2BassLossDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1ResonanceLimitDial = addDial(
        "filter1ResonanceLimit", "RS LMT",
        "Set Filter 1's maximum available resonance independently from the basic RES position. Lower values create a restrained model; 100% preserves the current full range.");
    filter2ResonanceLimitDial = addDial(
        "filter2ResonanceLimit", "RS LMT",
        "Set Filter 2's maximum available resonance. This model-level ceiling applies consistently to LPF, BPF, HPF, Notch and Peak responses.");
    filter1ResonanceLimitDial->slider.setDoubleClickReturnValue(true, 100.0);
    filter2ResonanceLimitDial->slider.setDoubleClickReturnValue(true, 100.0);
    filter1CoreSaturationDial = addDial(
        "filter1CoreSaturation", "CR SAT",
        "Add memory-safe saturation to Filter 1's completed core signal. The upper range is deliberately pronounced; 0% remains exactly transparent.");
    filter2CoreSaturationDial = addDial(
        "filter2CoreSaturation", "CR SAT",
        "Add independent memory-safe saturation to Filter 2. It preserves the linear small-signal response while becoming strongly coloured near maximum.");
    filter1CoreSaturationDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2CoreSaturationDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1SaturationAsymmetryDial = addDial(
        "filter1SaturationAsymmetry", "ASYM",
        "Give Filter 1 different positive and negative saturation thresholds. 0% is symmetrical; Core Sat must be above 0%.");
    filter2SaturationAsymmetryDial = addDial(
        "filter2SaturationAsymmetry", "ASYM",
        "Reverse Filter 2's stronger saturation polarity by moving left or right. The asymmetric difference remains DC-blocked.");
    filter1SaturationAsymmetryDial->slider.setDoubleClickReturnValue(
        true, 0.0);
    filter2SaturationAsymmetryDial->slider.setDoubleClickReturnValue(
        true, 0.0);
    filter1PoleSpreadDial = addDial(
        "filter1PoleSpread", "POLES",
        "Separate Filter 1's cascaded poles by up to three octaves above 12 dB/octave, strongly broadening and reshaping the transition.");
    filter2PoleSpreadDial = addDial(
        "filter2PoleSpread", "POLES",
        "Separate Filter 2's cascaded poles above 12 dB/octave independently. The response graph shows the resulting transition shape; the control has no effect at 12 dB/octave or below.");
    filter1PoleSpreadDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2PoleSpreadDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1FeedbackDial = addDial(
        "filter1Feedback", "FDBK",
        "Return Filter 1's previous completed output into its core. Higher values intensify resonance and can become self-sustaining; the dedicated bounded return keeps the feedback state controlled.");
    filter2FeedbackDial = addDial(
        "filter2Feedback", "FDBK",
        "Return Filter 2's previous completed output into its core independently. The response display follows the linear feedback response before nonlinear limiting takes over.");
    filter1FeedbackDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2FeedbackDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1FeedbackLimitDial = addDial(
        "filter1FeedbackLimit", "FB LMT",
        "Set Filter 1's feedback-return ceiling from 0.1 to 8. Lower values compress oscillation earlier; Feedback must be above 0%.");
    filter2FeedbackLimitDial = addDial(
        "filter2FeedbackLimit", "FB LMT",
        "Set Filter 2's feedback-return ceiling independently. The limiter preserves a unity small-signal response, so the graph shows Feedback while this control shapes high-level behaviour.");
    filter1FeedbackLimitDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2FeedbackLimitDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter1LadderStageSaturationDial = addDial(
        "filter1LadderStageSaturation", "STG SAT",
        "Saturate every Filter 1 Ladder stage. The upper range now compresses strongly while retaining unity small-signal response.");
    filter2LadderStageSaturationDial = addDial(
        "filter2LadderStageSaturation", "STG SAT",
        "Set Filter 2 Ladder stage saturation independently. This is internal architecture colour, separate from the selectable Pre/Post distortion bank.");
    filter1LadderFeedbackSaturationDial = addDial(
        "filter1LadderFeedbackSaturation", "FB SAT",
        "Strongly soft-limit Filter 1's Ladder resonance return. It becomes pronounced with high Resonance while 0% remains linear.");
    filter2LadderFeedbackSaturationDial = addDial(
        "filter2LadderFeedbackSaturation", "FB SAT",
        "Saturate Filter 2's Ladder resonance return independently. This changes feedback character rather than stage colour and has no effect while Resonance is 0%.");
    filter1LadderResonanceCompensationDial = addDial(
        "filter1LadderResonanceCompensation", "RS CMP",
        "Restore Filter 1 Ladder level as Resonance rises, reaching four-times input gain at the maximum combined setting.");
    filter2LadderResonanceCompensationDial = addDial(
        "filter2LadderResonanceCompensation", "RS CMP",
        "Compensate Filter 2 Ladder resonance independently. The response graph follows this low-level gain compensation exactly.");
    filter1LadderStageSaturationDial->slider.setDoubleClickReturnValue(
        true, 35.0);
    filter2LadderStageSaturationDial->slider.setDoubleClickReturnValue(
        true, 35.0);
    filter1LadderFeedbackSaturationDial->slider.setDoubleClickReturnValue(
        true, 0.0);
    filter2LadderFeedbackSaturationDial->slider.setDoubleClickReturnValue(
        true, 0.0);
    filter1LadderResonanceCompensationDial->slider
        .setDoubleClickReturnValue(true, 50.0);
    filter2LadderResonanceCompensationDial->slider
        .setDoubleClickReturnValue(true, 50.0);
    filter1OtaCellDriveDial = addDial(
        "filter1OtaCellDrive", "CELL DR",
        "Drive Filter 1's OTA cells internally. The upper range now compresses aggressively while 0% remains linear.");
    filter2OtaCellDriveDial = addDial(
        "filter2OtaCellDrive", "CELL DR",
        "Drive Filter 2's OTA cells independently. This is architecture colour inside the integrator chain, separate from the selectable Pre/Post distortion bank.");
    filter1OtaFeedbackDampingDial = addDial(
        "filter1OtaFeedbackDamping", "FB DMP",
        "Darken and progressively restrain Filter 1's OTA resonance return. Resonance must be above 0% for an audible result.");
    filter2OtaFeedbackDampingDial = addDial(
        "filter2OtaFeedbackDamping", "FB DMP",
        "Darken Filter 2's OTA resonance return independently. It has no audible effect while Resonance is 0% and is included in the calculated response.");
    filter1OtaResonanceCompensationDial = addDial(
        "filter1OtaResonanceCompensation", "RS CMP",
        "Restore Filter 1 OTA level as Resonance rises, reaching four-times input gain at the maximum combined setting.");
    filter2OtaResonanceCompensationDial = addDial(
        "filter2OtaResonanceCompensation", "RS CMP",
        "Restore Filter 2 OTA resonance level independently. The response display follows this low-level compensation exactly.");
    filter1OtaCellDriveDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2OtaCellDriveDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1OtaFeedbackDampingDial->slider.setDoubleClickReturnValue(
        true, 35.0);
    filter2OtaFeedbackDampingDial->slider.setDoubleClickReturnValue(
        true, 35.0);
    filter1OtaResonanceCompensationDial->slider
        .setDoubleClickReturnValue(true, 50.0);
    filter2OtaResonanceCompensationDial->slider
        .setDoubleClickReturnValue(true, 50.0);
    filter1CombFrequencyDial = addDial(
        "filter1CombFrequency", "FREQ",
        "Set Filter 1 Comb's fundamental delay frequency from 20 Hz to 8 kHz. The focused range keeps the upper half useful while harmonic notches or peaks repeat above it.");
    filter2CombFrequencyDial = addDial(
        "filter2CombFrequency", "FREQ",
        "Set Filter 2 Comb's fundamental delay frequency independently from Filter 1.");
    filter1CombFeedbackDial = addDial(
        "filter1CombFeedback", "FDBK",
        "Set Filter 1 Comb's delayed-signal amount. Feedback mode recirculates it; Feedforward and All-pass use the same amount without sharing state.");
    filter2CombFeedbackDial = addDial(
        "filter2CombFeedback", "FDBK",
        "Set Filter 2 Comb's delayed-signal amount independently. High settings remain bounded below unity gain.");
    filter1CombDampingDial = addDial(
        "filter1CombDamping", "DAMPING",
        "Darken Filter 1 Comb's delayed branch. Higher values shorten bright ringing and soften repeated high-frequency teeth.");
    filter2CombDampingDial = addDial(
        "filter2CombDamping", "DAMPING",
        "Darken Filter 2 Comb's delayed branch independently from Filter 1.");
    filter1CombFineTuneDial = addDial(
        "filter1CombFineTune", "FINE",
        "Tune Filter 1 Comb by plus or minus 100 cents without changing its displayed base Frequency.");
    filter2CombFineTuneDial = addDial(
        "filter2CombFineTune", "FINE",
        "Tune Filter 2 Comb by plus or minus 100 cents independently.");
    filter1CombPolarityDial = addDial(
        "filter1CombPolarity", "POLAR",
        "Move Filter 1 Comb continuously between negative and positive delayed polarity. The centre removes the delayed branch.");
    filter2CombPolarityDial = addDial(
        "filter2CombPolarity", "POLAR",
        "Set Filter 2 Comb's delayed polarity independently; zero removes its comb effect.");
    filter1CombStereoSpreadDial = addDial(
        "filter1CombStereoSpread", "STEREO",
        "Detune Filter 1 Comb oppositely across left and right by up to 100 cents for a wider stereo pattern.");
    filter2CombStereoSpreadDial = addDial(
        "filter2CombStereoSpread", "STEREO",
        "Detune Filter 2 Comb across the stereo field independently from Filter 1.");
    filter1CombDispersionDial = addDial(
        "filter1CombDispersion", "DISP",
        "Add phase dispersion inside Filter 1 Comb's delayed branch, smearing its evenly spaced resonance pattern.");
    filter2CombDispersionDial = addDial(
        "filter2CombDispersion", "DISP",
        "Add independent phase dispersion to Filter 2 Comb's delayed branch.");
    filter1CombLoopSaturationDial = addDial(
        "filter1CombLoopSaturation", "LP SAT",
        "Saturate Filter 1 Comb's delayed branch while preserving its small-signal level at 0%. High settings compress ringing strongly.");
    filter2CombLoopSaturationDial = addDial(
        "filter2CombLoopSaturation", "LP SAT",
        "Saturate Filter 2 Comb's delayed branch independently from the selectable distortion model.");
    filter1CombFeedbackLimitDial = addDial(
        "filter1CombFeedbackLimit", "FB LMT",
        "Set Filter 1 Comb's high-level feedback ceiling. Lower values restrain ringing earlier without changing the graph's small-signal response.");
    filter2CombFeedbackLimitDial = addDial(
        "filter2CombFeedbackLimit", "FB LMT",
        "Set Filter 2 Comb's high-level feedback ceiling independently.");
    for (auto* dial : { filter1CombFineTuneDial, filter2CombFineTuneDial,
                        filter1CombPolarityDial, filter2CombPolarityDial,
                        filter1CombStereoSpreadDial,
                        filter2CombStereoSpreadDial })
    {
        dial->slider.setDoubleClickReturnValue(true,
            dial == filter1CombPolarityDial
                || dial == filter2CombPolarityDial ? 100.0 : 0.0);
    }
    for (auto* dial : { filter1CombDispersionDial, filter2CombDispersionDial,
                        filter1CombLoopSaturationDial,
                        filter2CombLoopSaturationDial })
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1CombFeedbackLimitDial->slider.setDoubleClickReturnValue(true, 100.0);
    filter2CombFeedbackLimitDial->slider.setDoubleClickReturnValue(true, 100.0);
    filter1FormantVowelDial = addDial(
        "filter1FormantVowel", "VOWEL",
        "Morph Filter 1 continuously through A, E, I, O and U formant positions. Intermediate positions blend all three resonant bands smoothly.");
    filter2FormantVowelDial = addDial(
        "filter2FormantVowel", "VOWEL",
        "Morph Filter 2 independently through the five vocal positions and every intermediate sound.");
    filter1FormantShiftDial = addDial(
        "filter1FormantShift", "SHIFT",
        "Shift all three Filter 1 formants together by plus or minus 24 semitones without changing their vowel relationship.");
    filter2FormantShiftDial = addDial(
        "filter2FormantShift", "SHIFT",
        "Shift Filter 2's complete vocal spectrum independently by plus or minus two octaves.");
    filter1FormantFocusDial = addDial(
        "filter1FormantFocus", "FOCUS",
        "Change Filter 1 from broad, gentle vocal colour to narrower and more prominent formant peaks. Designer Width changes bandwidth without changing peak emphasis.");
    filter2FormantFocusDial = addDial(
        "filter2FormantFocus", "FOCUS",
        "Set Filter 2's formant sharpness and prominence independently; higher values create more focused vowel peaks.");
    filter1FormantOneLevelDial = addDial(
        "filter1FormantOneLevel", "F1 LVL",
        "Set the lowest Filter 1 formant band's contribution from silent to twice its natural level.");
    filter2FormantOneLevelDial = addDial(
        "filter2FormantOneLevel", "F1 LVL",
        "Set Filter 2's lowest formant band level independently.");
    filter1FormantTwoLevelDial = addDial(
        "filter1FormantTwoLevel", "F2 LVL",
        "Set Filter 1's middle formant band level; this band carries much of the vowel identity.");
    filter2FormantTwoLevelDial = addDial(
        "filter2FormantTwoLevel", "F2 LVL",
        "Set Filter 2's middle formant band level independently.");
    filter1FormantThreeLevelDial = addDial(
        "filter1FormantThreeLevel", "F3 LVL",
        "Set Filter 1's highest formant band level to control vocal presence and articulation.");
    filter2FormantThreeLevelDial = addDial(
        "filter2FormantThreeLevel", "F3 LVL",
        "Set Filter 2's highest formant band level independently.");
    filter1FormantBandwidthDial = addDial(
        "filter1FormantBandwidth", "WIDTH",
        "Scale all Filter 1 formant bandwidths from 50% to 200% while preserving their individual vowel proportions.");
    filter2FormantBandwidthDial = addDial(
        "filter2FormantBandwidth", "WIDTH",
        "Scale Filter 2's three formant bandwidths independently from its main Focus control.");
    filter1FormantSpreadDial = addDial(
        "filter1FormantSpread", "SPREAD",
        "Move Filter 1's outer formants oppositely by up to 6 semitones around the middle band.");
    filter2FormantSpreadDial = addDial(
        "filter2FormantSpread", "SPREAD",
        "Move Filter 2's outer formants oppositely by up to 6 semitones around the middle band.");
    filter1FormantTiltDial = addDial(
        "filter1FormantTilt", "TILT",
        "Tilt Filter 1's formant balance from low and throaty to high and bright without moving the band frequencies.");
    filter2FormantTiltDial = addDial(
        "filter2FormantTilt", "TILT",
        "Tilt Filter 2's formant balance independently from dark to bright.");
    for (auto* dial : { filter1FormantShiftDial, filter2FormantShiftDial,
                        filter1FormantSpreadDial, filter2FormantSpreadDial,
                        filter1FormantTiltDial, filter2FormantTiltDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    filter1FormantVowelDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2FormantVowelDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1FormantFocusDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2FormantFocusDial->slider.setDoubleClickReturnValue(true, 50.0);
    for (auto* dial : { filter1FormantOneLevelDial,
                        filter2FormantOneLevelDial,
                        filter1FormantTwoLevelDial,
                        filter2FormantTwoLevelDial,
                        filter1FormantThreeLevelDial,
                        filter2FormantThreeLevelDial,
                        filter1FormantBandwidthDial,
                        filter2FormantBandwidthDial })
        dial->slider.setDoubleClickReturnValue(true, 100.0);
    filter1PhaserFrequencyDial = addDial(
        "filter1PhaserFrequency", "FREQ",
        "Move Filter 1 Phaser's all-pass cascade from 20 Hz to 20 kHz. This directly sweeps the notch pattern without requiring an internal LFO.");
    filter2PhaserFrequencyDial = addDial(
        "filter2PhaserFrequency", "FREQ",
        "Move Filter 2 Phaser's complete notch pattern independently from Filter 1.");
    filter1PhaserFeedbackDial = addDial(
        "filter1PhaserFeedback", "FDBK",
        "Feed Filter 1 Phaser's cascade output back with positive or negative polarity. Higher magnitudes sharpen and colour the notches.");
    filter2PhaserFeedbackDial = addDial(
        "filter2PhaserFeedback", "FDBK",
        "Set Filter 2 Phaser feedback and polarity independently while its loop remains bounded below unity gain.");
    filter1PhaserDepthDial = addDial(
        "filter1PhaserDepth", "DEPTH",
        "Blend Filter 1's dry and phase-shifted paths internally. Zero is transparent; 100% produces the deepest phase-cancellation notches.");
    filter2PhaserDepthDial = addDial(
        "filter2PhaserDepth", "DEPTH",
        "Set Filter 2 Phaser notch depth independently from the plugin's global Mix control.");
    filter1PhaserStagesDial = addDial(
        "filter1PhaserStages", "STAGES",
        "Continuously blend Filter 1 between 2 and 12 all-pass stages. More stages create a denser multi-notch response.");
    filter2PhaserStagesDial = addDial(
        "filter2PhaserStages", "STAGES",
        "Set Filter 2's all-pass stage density independently without resetting any stage state.");
    filter1PhaserSpreadDial = addDial(
        "filter1PhaserSpread", "SPREAD",
        "Set Filter 1's nominal paired-stage spread (0.3-6 octaves) around Frequency; Skew and frequency limits affect actual spacing.");
    filter2PhaserSpreadDial = addDial(
        "filter2PhaserSpread", "SPREAD",
        "Set Filter 2's nominal paired-stage spread (0.3-6 octaves); Skew and frequency limits affect actual spacing.");
    filter1PhaserSkewDial = addDial(
        "filter1PhaserSkew", "SKEW",
        "Redistribute Filter 1's stage frequencies toward or away from the centre while retaining paired low and high stages.");
    filter2PhaserSkewDial = addDial(
        "filter2PhaserSkew", "SKEW",
        "Skew Filter 2's stage distribution independently to reshape the notch spacing.");
    filter1PhaserDampingDial = addDial(
        "filter1PhaserDamping", "FB DMP",
        "Darken Filter 1's feedback return. Higher values soften bright feedback while leaving the direct all-pass cascade intact.");
    filter2PhaserDampingDial = addDial(
        "filter2PhaserDamping", "FB DMP",
        "Darken Filter 2's Phaser feedback return independently.");
    filter1PhaserStageSaturationDial = addDial(
        "filter1PhaserStageSaturation", "STG SAT",
        "Drive every Filter 1 all-pass stage strongly. The loop guard removes only excess cumulative gain from the feedback return.");
    filter2PhaserStageSaturationDial = addDial(
        "filter2PhaserStageSaturation", "STG SAT",
        "Drive every Filter 2 all-pass stage independently. Its strong cumulative output remains available without sustaining feedback squeal.");
    filter1PhaserStereoDial = addDial(
        "filter1PhaserStereo", "STEREO",
        "Shift Filter 1's left and right Phaser patterns oppositely by up to 9 semitones per channel.");
    filter2PhaserStereoDial = addDial(
        "filter2PhaserStereo", "STEREO",
        "Set Filter 2's opposite-channel pitch offset in semitones per channel; zero aligns both.");
    for (auto* dial : { filter1PhaserFeedbackDial,
                        filter2PhaserFeedbackDial,
                        filter1PhaserSkewDial, filter2PhaserSkewDial,
                        filter1PhaserStereoDial, filter2PhaserStereoDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    filter1PhaserFrequencyDial->slider.setDoubleClickReturnValue(true, 1000.0);
    filter2PhaserFrequencyDial->slider.setDoubleClickReturnValue(true, 1000.0);
    filter1PhaserDepthDial->slider.setDoubleClickReturnValue(true, 75.0);
    filter2PhaserDepthDial->slider.setDoubleClickReturnValue(true, 75.0);
    filter1PhaserStagesDial->slider.setDoubleClickReturnValue(true, 6.0);
    filter2PhaserStagesDial->slider.setDoubleClickReturnValue(true, 6.0);
    filter1PhaserSpreadDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2PhaserSpreadDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter1PhaserDampingDial->slider.setDoubleClickReturnValue(true, 20.0);
    filter2PhaserDampingDial->slider.setDoubleClickReturnValue(true, 20.0);
    filter1PhaserStageSaturationDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2PhaserStageSaturationDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1ModalFrequencyDial = addDial(
        "filter1ModalFrequency", "FREQ",
        "Set Filter 1 Modal Resonator's fundamental from 20 Hz to 4 kHz. The other modes are derived from this base frequency.");
    filter2ModalFrequencyDial = addDial(
        "filter2ModalFrequency", "FREQ",
        "Set Filter 2 Modal Resonator's fundamental independently from Filter 1.");
    filter1ModalDecayDial = addDial(
        "filter1ModalDecay", "DECAY",
        "Set Filter 1's fundamental ringing time from 20 ms to 5 seconds. Designer Decay Tilt and Damping reshape the upper modes.");
    filter2ModalDecayDial = addDial(
        "filter2ModalDecay", "DECAY",
        "Set Filter 2's modal ringing time independently from Filter 1.");
    filter1ModalBodyDial = addDial(
        "filter1ModalBody", "BODY",
        "Blend Filter 1 continuously from the direct signal to its eight-mode resonant body before the global Mix control.");
    filter2ModalBodyDial = addDial(
        "filter2ModalBody", "BODY",
        "Set Filter 2's internal resonant-body blend independently from the plugin's global Mix control.");
    filter1ModalModesDial = addDial(
        "filter1ModalModes", "MODES",
        "Continuously add up to eight Filter 1 resonant modes. Fractional settings fade the next mode in smoothly.");
    filter2ModalModesDial = addDial(
        "filter2ModalModes", "MODES",
        "Set Filter 2's active resonant-mode count independently.");
    filter1ModalRatioDial = addDial(
        "filter1ModalRatio", "RATIO",
        "Morph Filter 1's mode spacing from a harmonic series to irregular metallic ratios.");
    filter2ModalRatioDial = addDial(
        "filter2ModalRatio", "RATIO",
        "Morph Filter 2's mode ratios independently from harmonic to metallic.");
    filter1ModalInharmonicityDial = addDial(
        "filter1ModalInharmonicity", "INHARM",
        "Compress or stretch Filter 1's upper-mode ratios while leaving the fundamental fixed.");
    filter2ModalInharmonicityDial = addDial(
        "filter2ModalInharmonicity", "INHARM",
        "Compress or stretch Filter 2's upper-mode ratios independently.");
    filter1ModalDecayTiltDial = addDial(
        "filter1ModalDecayTilt", "DCY TILT",
        "Tilt Filter 1's decay times toward shorter or longer upper-mode ringing.");
    filter2ModalDecayTiltDial = addDial(
        "filter2ModalDecayTilt", "DCY TILT",
        "Tilt Filter 2's upper-mode decay times independently.");
    filter1ModalDampingDial = addDial(
        "filter1ModalDamping", "DAMP",
        "Apply progressively stronger high-mode damping to Filter 1 without shortening its fundamental decay.");
    filter2ModalDampingDial = addDial(
        "filter2ModalDamping", "DAMP",
        "Apply independent high-mode damping to Filter 2.");
    filter1ModalExcitationDial = addDial(
        "filter1ModalExcitation", "EXCITE",
        "Tilt Filter 1's excitation toward lower wooden modes or brighter upper metallic modes.");
    filter2ModalExcitationDial = addDial(
        "filter2ModalExcitation", "EXCITE",
        "Tilt Filter 2's modal excitation balance independently from dark to bright.");
    for (auto* dial : { filter1ModalInharmonicityDial,
                        filter2ModalInharmonicityDial,
                        filter1ModalDecayTiltDial, filter2ModalDecayTiltDial,
                        filter1ModalExcitationDial,
                        filter2ModalExcitationDial })
    {
        dial->slider.setDoubleClickReturnValue(true,
            dial == filter1ModalDecayTiltDial
                || dial == filter2ModalDecayTiltDial ? -25.0 : 0.0);
    }
    filter1ModalFrequencyDial->slider.setDoubleClickReturnValue(true, 220.0);
    filter2ModalFrequencyDial->slider.setDoubleClickReturnValue(true, 220.0);
    filter1ModalDecayDial->slider.setDoubleClickReturnValue(true, 800.0);
    filter2ModalDecayDial->slider.setDoubleClickReturnValue(true, 800.0);
    filter1ModalBodyDial->slider.setDoubleClickReturnValue(true, 75.0);
    filter2ModalBodyDial->slider.setDoubleClickReturnValue(true, 75.0);
    filter1ModalModesDial->slider.setDoubleClickReturnValue(true, 6.0);
    filter2ModalModesDial->slider.setDoubleClickReturnValue(true, 6.0);
    filter1ModalRatioDial->slider.setDoubleClickReturnValue(true, 40.0);
    filter2ModalRatioDial->slider.setDoubleClickReturnValue(true, 40.0);
    filter1ModalDampingDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2ModalDampingDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1SallenKeyQCurveDial = addDial(
        "filter1SallenKeyQCurve", "Q CRV",
        "Reshape how Filter 1 Resonance drives the active Sallen-Key cells. Negative values reserve high Q for the knob's upper range; positive values bring it in earlier.");
    filter2SallenKeyQCurveDial = addDial(
        "filter2SallenKeyQCurve", "Q CRV",
        "Reshape Filter 2's Sallen-Key Resonance response independently.");
    filter1SallenKeyCellGainDial = addDial(
        "filter1SallenKeyCellGain", "CELL GN",
        "Increase Filter 1's active-cell positive feedback gain, raising available Q and making Resonance more pronounced.");
    filter2SallenKeyCellGainDial = addDial(
        "filter2SallenKeyCellGain", "CELL GN",
        "Set Filter 2's active-cell gain and maximum Q independently.");
    filter1SallenKeyStageCouplingDial = addDial(
        "filter1SallenKeyStageCoupling", "STG CPL",
        "Distribute Filter 1's resonance from the first Sallen-Key cell into later cells. Higher settings create a denser multi-stage peak.");
    filter2SallenKeyStageCouplingDial = addDial(
        "filter2SallenKeyStageCoupling", "STG CPL",
        "Set how strongly Filter 2's later active cells share its resonance.");
    filter1SallenKeyComponentVariationDial = addDial(
        "filter1SallenKeyComponentVariation", "CMP VAR",
        "Spread Filter 1's cell frequencies as if its resistor and capacitor ratios differ. Opposite directions reverse the deterministic spread pattern.");
    filter2SallenKeyComponentVariationDial = addDial(
        "filter2SallenKeyComponentVariation", "CMP VAR",
        "Spread Filter 2's component ratios and cell frequencies independently.");
    filter1SallenKeyOpAmpSaturationDial = addDial(
        "filter1SallenKeyOpAmpSaturation", "OP SAT",
        "Add bounded op-amp-style saturation after every Filter 1 active cell without rewriting or clearing its filter state.");
    filter2SallenKeyOpAmpSaturationDial = addDial(
        "filter2SallenKeyOpAmpSaturation", "OP SAT",
        "Set Filter 2's per-cell nonlinear saturation independently.");
    filter1SallenKeyHighFrequencyDampingDial = addDial(
        "filter1SallenKeyHighFrequencyDamping", "HF DMP",
        "Reduce upper-cell Q and gently lower later cell frequencies in Filter 1, softening bright resonant buildup.");
    filter2SallenKeyHighFrequencyDampingDial = addDial(
        "filter2SallenKeyHighFrequencyDamping", "HF DMP",
        "Damp Filter 2's later active cells independently.");
    for (auto* dial : { filter1SallenKeyQCurveDial,
                        filter2SallenKeyQCurveDial,
                        filter1SallenKeyComponentVariationDial,
                        filter2SallenKeyComponentVariationDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    filter1SallenKeyCellGainDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2SallenKeyCellGainDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1SallenKeyStageCouplingDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2SallenKeyStageCouplingDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter1SallenKeyOpAmpSaturationDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2SallenKeyOpAmpSaturationDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1SallenKeyHighFrequencyDampingDial->slider.setDoubleClickReturnValue(true, 20.0);
    filter2SallenKeyHighFrequencyDampingDial->slider.setDoubleClickReturnValue(true, 20.0);
    filter1DiodeLadderSaturationDial = addDial(
        "filter1DiodeLadderSaturation", "DLD SAT",
        "Shape Filter 1 inside every diode-coupled ladder stage, adding progressively stronger compression and diode colour.");
    filter2DiodeLadderSaturationDial = addDial(
        "filter2DiodeLadderSaturation", "DLD SAT",
        "Set Filter 2's per-stage diode saturation independently.");
    filter1DiodeLadderFeedbackClipDial = addDial(
        "filter1DiodeLadderFeedbackClip", "FB CLIP",
        "Clip Filter 1's resonance feedback path independently from its stage saturation for sharper, bounded peaks.");
    filter2DiodeLadderFeedbackClipDial = addDial(
        "filter2DiodeLadderFeedbackClip", "FB CLIP",
        "Set Filter 2's nonlinear feedback clipping independently.");
    filter1DiodeLadderBiasDial = addDial(
        "filter1DiodeLadderBias", "BIAS",
        "Bias Filter 1's diode curves toward opposite positive or negative thresholds while DC protection keeps the output centred.");
    filter2DiodeLadderBiasDial = addDial(
        "filter2DiodeLadderBias", "BIAS",
        "Set Filter 2's diode asymmetry direction and strength independently.");
    filter1DiodeLadderStageTiltDial = addDial(
        "filter1DiodeLadderStageTilt", "STG TLT",
        "Spread Filter 1's ladder-stage frequencies around Cutoff; negative and positive settings reverse the internal tilt.");
    filter2DiodeLadderStageTiltDial = addDial(
        "filter2DiodeLadderStageTilt", "STG TLT",
        "Tilt Filter 2's internal ladder-stage frequencies independently.");
    filter1DiodeLadderResonanceLossDial = addDial(
        "filter1DiodeLadderResonanceLoss", "RES LS",
        "Reduce Filter 1's available feedback progressively as Resonance rises, changing peak strength and stability.");
    filter2DiodeLadderResonanceLossDial = addDial(
        "filter2DiodeLadderResonanceLoss", "RES LS",
        "Set Filter 2's resonance-dependent feedback loss independently.");
    filter1DiodeLadderResonanceCompensationDial = addDial(
        "filter1DiodeLadderResonanceCompensation", "RS CMP",
        "Restore Filter 1 level as Resonance increases without removing the diode ladder's feedback behaviour.");
    filter2DiodeLadderResonanceCompensationDial = addDial(
        "filter2DiodeLadderResonanceCompensation", "RS CMP",
        "Set Filter 2's resonance-linked level compensation independently.");
    for (auto* dial : { filter1DiodeLadderBiasDial,
                        filter2DiodeLadderBiasDial,
                        filter1DiodeLadderStageTiltDial,
                        filter2DiodeLadderStageTiltDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    filter1DiodeLadderSaturationDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2DiodeLadderSaturationDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1DiodeLadderFeedbackClipDial->slider.setDoubleClickReturnValue(true, 25.0);
    filter2DiodeLadderFeedbackClipDial->slider.setDoubleClickReturnValue(true, 25.0);
    filter1DiodeLadderResonanceLossDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2DiodeLadderResonanceLossDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1DiodeLadderResonanceCompensationDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2DiodeLadderResonanceCompensationDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter1SteinerDiodeDriveDial = addDial(
        "filter1SteinerDiodeDrive", "DIO DRV",
        "Drive Filter 1's Steiner-Parker diode multimode core from clean to strongly compressed and coloured.");
    filter2SteinerDiodeDriveDial = addDial(
        "filter2SteinerDiodeDrive", "DIO DRV",
        "Set Filter 2's Steiner-Parker diode drive independently.");
    filter1SteinerFeedbackClipDial = addDial(
        "filter1SteinerFeedbackClip", "FB CLIP",
        "Clip Filter 1's Steiner-Parker resonance return for a sharper, bounded nonlinear peak.");
    filter2SteinerFeedbackClipDial = addDial(
        "filter2SteinerFeedbackClip", "FB CLIP",
        "Set Filter 2's Steiner-Parker feedback clipping independently.");
    filter1SteinerBiasDial = addDial(
        "filter1SteinerBias", "BIAS",
        "Bias Filter 1's positive and negative diode thresholds in opposite directions while DC protection keeps the output centred.");
    filter2SteinerBiasDial = addDial(
        "filter2SteinerBias", "BIAS",
        "Set Filter 2's Steiner-Parker diode asymmetry independently.");
    filter1SteinerPoleSpreadDial = addDial(
        "filter1SteinerPoleSpread", "POLES",
        "Spread Filter 1's cascaded Steiner-Parker cell frequencies around Cutoff; opposite directions reverse the pattern.");
    filter2SteinerPoleSpreadDial = addDial(
        "filter2SteinerPoleSpread", "POLES",
        "Spread Filter 2's Steiner-Parker cell frequencies independently.");
    filter1SteinerResonanceCurveDial = addDial(
        "filter1SteinerResonanceCurve", "RS CRV",
        "Reshape Filter 1 Resonance so high-Q behaviour arrives later or earlier across the knob range.");
    filter2SteinerResonanceCurveDial = addDial(
        "filter2SteinerResonanceCurve", "RS CRV",
        "Reshape Filter 2's Steiner-Parker Resonance response independently.");
    filter1SteinerResonanceCompensationDial = addDial(
        "filter1SteinerResonanceCompensation", "RS CMP",
        "Restore Filter 1 level progressively as Steiner-Parker Resonance increases.");
    filter2SteinerResonanceCompensationDial = addDial(
        "filter2SteinerResonanceCompensation", "RS CMP",
        "Set Filter 2's Steiner-Parker resonance compensation independently.");
    for (auto* dial : { filter1SteinerBiasDial, filter2SteinerBiasDial,
                        filter1SteinerPoleSpreadDial,
                        filter2SteinerPoleSpreadDial,
                        filter1SteinerResonanceCurveDial,
                        filter2SteinerResonanceCurveDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    filter1SteinerDiodeDriveDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2SteinerDiodeDriveDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1SteinerFeedbackClipDial->slider.setDoubleClickReturnValue(true, 30.0);
    filter2SteinerFeedbackClipDial->slider.setDoubleClickReturnValue(true, 30.0);
    filter1SteinerResonanceCompensationDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2SteinerResonanceCompensationDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter1VactrolRiseDial = addDial(
        "filter1VactrolRise", "RISE",
        "Set Filter 1's optical opening time constant (0.5-80 ms) when Cutoff rises.");
    filter2VactrolRiseDial = addDial(
        "filter2VactrolRise", "RISE",
        "Set Filter 2's optical opening time constant (0.5-80 ms).");
    filter1VactrolFallDial = addDial(
        "filter1VactrolFall", "FALL",
        "Set Filter 1's base optical closing time constant (5 ms-1.5 s); Memory and signal energy extend it.");
    filter2VactrolFallDial = addDial(
        "filter2VactrolFall", "FALL",
        "Set Filter 2's base optical closing time constant (5 ms-1.5 s); Memory and signal energy extend it.");
    filter1VactrolMemoryDial = addDial(
        "filter1VactrolMemory", "MEM",
        "Lengthen Filter 1's closing response according to recent signal energy, recreating optocoupler memory.");
    filter2VactrolMemoryDial = addDial(
        "filter2VactrolMemory", "MEM",
        "Set Filter 2's signal-dependent optical memory independently.");
    filter1VactrolLevelCouplingDial = addDial(
        "filter1VactrolLevelCoupling", "LEVEL",
        "Couple Filter 1 level to Cutoff so closing the filter also reduces amplitude like a low-pass gate.");
    filter2VactrolLevelCouplingDial = addDial(
        "filter2VactrolLevelCoupling", "LEVEL",
        "Set Filter 2's low-pass-gate level coupling independently.");
    filter1VactrolWarmthDial = addDial(
        "filter1VactrolWarmth", "WARM",
        "Add smooth bounded optical-circuit colour to Filter 1 after its cascaded filter cells.");
    filter2VactrolWarmthDial = addDial(
        "filter2VactrolWarmth", "WARM",
        "Set Filter 2's vactrol warmth independently.");
    filter1VactrolBleedDial = addDial(
        "filter1VactrolBleed", "BLEED",
        "Set how much Filter 1 signal remains when LPG level coupling closes at low Cutoff settings.");
    filter2VactrolBleedDial = addDial(
        "filter2VactrolBleed", "BLEED",
        "Set Filter 2's closed low-pass-gate bleed independently.");
    filter1VactrolRiseDial->slider.setDoubleClickReturnValue(true, 20.0);
    filter2VactrolRiseDial->slider.setDoubleClickReturnValue(true, 20.0);
    filter1VactrolFallDial->slider.setDoubleClickReturnValue(true, 45.0);
    filter2VactrolFallDial->slider.setDoubleClickReturnValue(true, 45.0);
    filter1VactrolMemoryDial->slider.setDoubleClickReturnValue(true, 40.0);
    filter2VactrolMemoryDial->slider.setDoubleClickReturnValue(true, 40.0);
    filter1VactrolLevelCouplingDial->slider.setDoubleClickReturnValue(true, 65.0);
    filter2VactrolLevelCouplingDial->slider.setDoubleClickReturnValue(true, 65.0);
    filter1VactrolWarmthDial->slider.setDoubleClickReturnValue(true, 25.0);
    filter2VactrolWarmthDial->slider.setDoubleClickReturnValue(true, 25.0);
    filter1VactrolBleedDial->slider.setDoubleClickReturnValue(true, 8.0);
    filter2VactrolBleedDial->slider.setDoubleClickReturnValue(true, 8.0);
    filter1Korg35ChipDriveDial = addDial(
        "filter1Korg35ChipDrive", "CHIP DR",
        "Drive Filter 1's Korg-35-style nonlinear two-pole cells from clean to compressed and aggressive.");
    filter2Korg35ChipDriveDial = addDial(
        "filter2Korg35ChipDrive", "CHIP DR",
        "Set Filter 2's Korg-35 cell drive independently.");
    filter1Korg35FeedbackClipDial = addDial(
        "filter1Korg35FeedbackClip", "FB CLIP",
        "Clip Filter 1's resonance feedback path for a harder, bounded MS-20-style peak.");
    filter2Korg35FeedbackClipDial = addDial(
        "filter2Korg35FeedbackClip", "FB CLIP",
        "Set Filter 2's Korg-35 feedback clipping independently.");
    filter1Korg35BiasDial = addDial(
        "filter1Korg35Bias", "BIAS",
        "Bias Filter 1's drive and feedback nonlinearities toward either polarity; DC protection keeps the output centred.");
    filter2Korg35BiasDial = addDial(
        "filter2Korg35Bias", "BIAS",
        "Set Filter 2's Korg-35 nonlinear bias independently.");
    filter1Korg35FeedbackToneDial = addDial(
        "filter1Korg35FeedbackTone", "FB TN",
        "Set Filter 1's feedback high-pass cutoff (20 Hz-2 kHz) for thinner, more cutting resonance.");
    filter2Korg35FeedbackToneDial = addDial(
        "filter2Korg35FeedbackTone", "FB TN",
        "Set Filter 2's feedback high-pass cutoff (20 Hz-2 kHz).");
    filter1Korg35BassLossDial = addDial(
        "filter1Korg35BassLoss", "BS LOSS",
        "Increase Filter 1's characteristic resonance-linked low-frequency loss without changing the feedback amount.");
    filter2Korg35BassLossDial = addDial(
        "filter2Korg35BassLoss", "BS LOSS",
        "Set Filter 2's resonance-linked bass loss independently.");
    filter1Korg35ResonanceCompensationDial = addDial(
        "filter1Korg35ResonanceCompensation", "RS CMP",
        "Restore Filter 1 level progressively as Korg-35 Resonance increases.");
    filter2Korg35ResonanceCompensationDial = addDial(
        "filter2Korg35ResonanceCompensation", "RS CMP",
        "Set Filter 2's Korg-35 resonance compensation independently.");
    filter1Korg35ChipDriveDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2Korg35ChipDriveDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1Korg35FeedbackClipDial->slider.setDoubleClickReturnValue(true, 30.0);
    filter2Korg35FeedbackClipDial->slider.setDoubleClickReturnValue(true, 30.0);
    filter1Korg35BiasDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter2Korg35BiasDial->slider.setDoubleClickReturnValue(true, 0.0);
    filter1Korg35FeedbackToneDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2Korg35FeedbackToneDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1Korg35BassLossDial->slider.setDoubleClickReturnValue(true, 45.0);
    filter2Korg35BassLossDial->slider.setDoubleClickReturnValue(true, 45.0);
    filter1Korg35ResonanceCompensationDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter2Korg35ResonanceCompensationDial->slider.setDoubleClickReturnValue(true, 50.0);
    filter1SpectralCentreDial = addDial(
        "filter1SpectralCentre", "FREQ",
        "Move Filter 1's complete zero-latency Spectral Bank from 40 Hz to 8 kHz without changing its internal spacing.");
    filter2SpectralCentreDial = addDial(
        "filter2SpectralCentre", "FREQ",
        "Move Filter 2's complete Spectral Bank independently.");
    filter1SpectralSpanDial = addDial(
        "filter1SpectralSpan", "SPAN",
        "Set the total Filter 1 bank width from half an octave to six octaves around Frequency.");
    filter2SpectralSpanDial = addDial(
        "filter2SpectralSpan", "SPAN",
        "Set Filter 2's Spectral Bank span independently.");
    filter1SpectralDepthDial = addDial(
        "filter1SpectralDepth", "DEPTH",
        "Blend Filter 1 from the direct signal to the weighted Spectral Bank before the global Mix control.");
    filter2SpectralDepthDial = addDial(
        "filter2SpectralDepth", "DEPTH",
        "Set Filter 2's internal Spectral Bank blend independently.");
    filter1SpectralBandsDial = addDial(
        "filter1SpectralBands", "BANDS",
        "Continuously add Filter 1 analysis bands from the centre outward; fractional values fade the next band smoothly.");
    filter2SpectralBandsDial = addDial(
        "filter2SpectralBands", "BANDS",
        "Set Filter 2's active Spectral Bank count independently.");
    filter1SpectralWidthDial = addDial(
        "filter1SpectralWidth", "WIDTH",
        "Set Filter 1's band Q (0.55-10); higher Q makes narrower spectral peaks.");
    filter2SpectralWidthDial = addDial(
        "filter2SpectralWidth", "WIDTH",
        "Set Filter 2's band Q (0.55-10); higher Q makes narrower spectral peaks.");
    filter1SpectralPatternDial = addDial(
        "filter1SpectralPattern", "PTRN",
        "Set the nominal number of emphasis cycles across Filter 1's full frequency bank (0.5-4).");
    filter2SpectralPatternDial = addDial(
        "filter2SpectralPattern", "PTRN",
        "Set the nominal emphasis cycles across Filter 2's full frequency bank (0.5-4).");
    filter1SpectralShiftDial = addDial(
        "filter1SpectralShift", "SHIFT",
        "Rotate Filter 1's emphasis pattern by up to 180 degrees without moving band frequencies.");
    filter2SpectralShiftDial = addDial(
        "filter2SpectralShift", "SHIFT",
        "Rotate Filter 2's emphasis pattern by up to 180 degrees without moving band frequencies.");
    filter1SpectralContrastDial = addDial(
        "filter1SpectralContrast", "CONTRST",
        "Increase the difference between Filter 1's emphasised and restrained spectral bands.");
    filter2SpectralContrastDial = addDial(
        "filter2SpectralContrast", "CONTRST",
        "Set Filter 2's spectral-pattern contrast independently.");
    filter1SpectralTiltDial = addDial(
        "filter1SpectralTilt", "TILT",
        "Rebalance Filter 1's bank continuously toward its lower or upper spectral bands.");
    filter2SpectralTiltDial = addDial(
        "filter2SpectralTilt", "TILT",
        "Tilt Filter 2's bank independently from dark to bright.");
    filter1SpectralCentreDial->slider.setDoubleClickReturnValue(true, 800.0);
    filter2SpectralCentreDial->slider.setDoubleClickReturnValue(true, 800.0);
    filter1SpectralSpanDial->slider.setDoubleClickReturnValue(true, 4.0);
    filter2SpectralSpanDial->slider.setDoubleClickReturnValue(true, 4.0);
    filter1SpectralDepthDial->slider.setDoubleClickReturnValue(true, 100.0);
    filter2SpectralDepthDial->slider.setDoubleClickReturnValue(true, 100.0);
    filter1SpectralBandsDial->slider.setDoubleClickReturnValue(true, 8.0);
    filter2SpectralBandsDial->slider.setDoubleClickReturnValue(true, 8.0);
    filter1SpectralWidthDial->slider.setDoubleClickReturnValue(true, 45.0);
    filter2SpectralWidthDial->slider.setDoubleClickReturnValue(true, 45.0);
    filter1SpectralPatternDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter2SpectralPatternDial->slider.setDoubleClickReturnValue(true, 35.0);
    filter1SpectralContrastDial->slider.setDoubleClickReturnValue(true, 55.0);
    filter2SpectralContrastDial->slider.setDoubleClickReturnValue(true, 55.0);
    for (auto* dial : { filter1SpectralShiftDial, filter2SpectralShiftDial,
                        filter1SpectralTiltDial, filter2SpectralTiltDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    for (auto* designerDial : std::array<Dial*, 148>
         { filter1ResonanceShapeDial, filter2ResonanceShapeDial,
           filter1ResonanceLimitDial, filter2ResonanceLimitDial,
           filter1BassLossDial, filter2BassLossDial,
           filter1CoreSaturationDial, filter2CoreSaturationDial,
           filter1SaturationAsymmetryDial, filter2SaturationAsymmetryDial,
           filter1PoleSpreadDial, filter2PoleSpreadDial,
           filter1FeedbackDial, filter2FeedbackDial,
           filter1FeedbackLimitDial, filter2FeedbackLimitDial,
           filter1LadderStageSaturationDial,
           filter2LadderStageSaturationDial,
           filter1LadderFeedbackSaturationDial,
           filter2LadderFeedbackSaturationDial,
           filter1LadderResonanceCompensationDial,
           filter2LadderResonanceCompensationDial,
           filter1OtaCellDriveDial, filter2OtaCellDriveDial,
           filter1OtaFeedbackDampingDial,
           filter2OtaFeedbackDampingDial,
           filter1OtaResonanceCompensationDial,
           filter2OtaResonanceCompensationDial,
           filter1CombFineTuneDial, filter2CombFineTuneDial,
           filter1CombPolarityDial, filter2CombPolarityDial,
           filter1CombStereoSpreadDial, filter2CombStereoSpreadDial,
           filter1CombDispersionDial, filter2CombDispersionDial,
           filter1CombLoopSaturationDial, filter2CombLoopSaturationDial,
           filter1CombFeedbackLimitDial, filter2CombFeedbackLimitDial,
           filter1FormantOneLevelDial, filter2FormantOneLevelDial,
           filter1FormantTwoLevelDial, filter2FormantTwoLevelDial,
           filter1FormantThreeLevelDial, filter2FormantThreeLevelDial,
           filter1FormantBandwidthDial, filter2FormantBandwidthDial,
           filter1FormantSpreadDial, filter2FormantSpreadDial,
           filter1FormantTiltDial, filter2FormantTiltDial,
           filter1PhaserStagesDial, filter2PhaserStagesDial,
           filter1PhaserSpreadDial, filter2PhaserSpreadDial,
           filter1PhaserSkewDial, filter2PhaserSkewDial,
           filter1PhaserDampingDial, filter2PhaserDampingDial,
           filter1PhaserStageSaturationDial,
           filter2PhaserStageSaturationDial,
           filter1PhaserStereoDial, filter2PhaserStereoDial,
           filter1ModalModesDial, filter2ModalModesDial,
           filter1ModalRatioDial, filter2ModalRatioDial,
           filter1ModalInharmonicityDial,
           filter2ModalInharmonicityDial,
           filter1ModalDecayTiltDial, filter2ModalDecayTiltDial,
           filter1ModalDampingDial, filter2ModalDampingDial,
           filter1ModalExcitationDial, filter2ModalExcitationDial,
           filter1SallenKeyQCurveDial, filter2SallenKeyQCurveDial,
           filter1SallenKeyCellGainDial, filter2SallenKeyCellGainDial,
           filter1SallenKeyStageCouplingDial,
           filter2SallenKeyStageCouplingDial,
           filter1SallenKeyComponentVariationDial,
           filter2SallenKeyComponentVariationDial,
           filter1SallenKeyOpAmpSaturationDial,
           filter2SallenKeyOpAmpSaturationDial,
           filter1SallenKeyHighFrequencyDampingDial,
           filter2SallenKeyHighFrequencyDampingDial,
           filter1DiodeLadderSaturationDial,
           filter2DiodeLadderSaturationDial,
           filter1DiodeLadderFeedbackClipDial,
           filter2DiodeLadderFeedbackClipDial,
           filter1DiodeLadderBiasDial, filter2DiodeLadderBiasDial,
           filter1DiodeLadderStageTiltDial,
           filter2DiodeLadderStageTiltDial,
           filter1DiodeLadderResonanceLossDial,
           filter2DiodeLadderResonanceLossDial,
           filter1DiodeLadderResonanceCompensationDial,
           filter2DiodeLadderResonanceCompensationDial,
           filter1SteinerDiodeDriveDial, filter2SteinerDiodeDriveDial,
           filter1SteinerFeedbackClipDial, filter2SteinerFeedbackClipDial,
           filter1SteinerBiasDial, filter2SteinerBiasDial,
           filter1SteinerPoleSpreadDial, filter2SteinerPoleSpreadDial,
           filter1SteinerResonanceCurveDial,
           filter2SteinerResonanceCurveDial,
           filter1SteinerResonanceCompensationDial,
           filter2SteinerResonanceCompensationDial,
           filter1VactrolRiseDial, filter2VactrolRiseDial,
           filter1VactrolFallDial, filter2VactrolFallDial,
           filter1VactrolMemoryDial, filter2VactrolMemoryDial,
           filter1VactrolLevelCouplingDial,
           filter2VactrolLevelCouplingDial,
           filter1VactrolWarmthDial, filter2VactrolWarmthDial,
           filter1VactrolBleedDial, filter2VactrolBleedDial,
           filter1Korg35ChipDriveDial, filter2Korg35ChipDriveDial,
           filter1Korg35FeedbackClipDial, filter2Korg35FeedbackClipDial,
           filter1Korg35BiasDial, filter2Korg35BiasDial,
           filter1Korg35FeedbackToneDial, filter2Korg35FeedbackToneDial,
           filter1Korg35BassLossDial, filter2Korg35BassLossDial,
           filter1Korg35ResonanceCompensationDial,
           filter2Korg35ResonanceCompensationDial,
           filter1SpectralBandsDial, filter2SpectralBandsDial,
           filter1SpectralWidthDial, filter2SpectralWidthDial,
           filter1SpectralPatternDial, filter2SpectralPatternDial,
           filter1SpectralShiftDial, filter2SpectralShiftDial,
           filter1SpectralContrastDial, filter2SpectralContrastDial,
           filter1SpectralTiltDial, filter2SpectralTiltDial })
    {
        designerDial->label.setFont(juce::Font(juce::FontOptions(
            10.5f, juce::Font::bold)));
        designerDial->label.setMinimumHorizontalScale(1.0f);
        designerDial->label.fixedCaptionWidth = true;
        if (auto* parameter = processor.parameters.getParameter(
                designerDial->parameterId))
            designerDial->fullHelpTitle = parameter->getName(128);
        const auto help = contextHelpText(designerDial->getHelpTitle(),
                                          designerDial->help);
        designerDial->label.setTooltip(help);
        designerDial->slider.setTooltip(help);
    }
    filter1SlopeDial = addDial(
        "filter1Slope", "SLOPE",
        "Continuously adjust Filter 1 from 6 to 48 dB/octave using the selected architecture's own pole and stage structure.");
    filter2SlopeDial = addDial(
        "filter2Slope", "SLOPE",
        "Continuously adjust Filter 2 from 6 to 48 dB/octave independently from Filter 1.");
    filter1SlopeDial->slider.setDoubleClickReturnValue(true, 12.0);
    filter2SlopeDial->slider.setDoubleClickReturnValue(true, 12.0);
    filter1GainDial = addDial(
        "filter1Gain", "GAIN",
        "Set Filter 1 LO SHELF, HI SHELF, BELL or TILT amount from -18 to +18 dB. It replaces Slope only for those EQ Types.");
    filter2GainDial = addDial(
        "filter2Gain", "GAIN",
        "Set Filter 2's EQ Type gain independently from -18 to +18 dB.");
    for (auto* dial : { filter1GainDial, filter2GainDial })
    {
        dial->slider.setDoubleClickReturnValue(true, 0.0);
    }
    mixDial = addDial(
        "mix", "MIX",
        "Blend between the dry signal and Dusk's routed dual-filter effect path.");
    mixDial->slider.setCentreDetent(50.0);
    mixDial->slider.setDoubleClickReturnValue(true, 50.0);
    mixDial->slider.textFromValueFunction = [](double value)
    {
        const double signedValue = 2.0 * value - 100.0;
        return juce::String(signedValue, 1) + "%";
    };
    mixDial->slider.valueFromTextFunction = [](const juce::String& text)
    { return juce::jlimit(0.0, 100.0, 50.0 + 0.5 * static_cast<double>(text.getFloatValue())); };
    mixDial->slider.updateText();
    outputDial = addDial(
        "output", "OUT",
        "Adjust the final output level. The 0 dB position has a tactile detent.");
    outputDial->slider.setDoubleClickReturnValue(true, 0.0);
    themeDial = addDial(
        "", "THEME",
        "Fade from background artwork to the selected gradient.",
        false);
    themeDial->label.setJustificationType(juce::Justification::centred);
    themeDial->slider.setRange(0.0, 100.0, 0.1);
    themeDial->slider.setValue(
        processor.componentPalette().themePercent.value_or(storedSettings.themePercent),
        juce::dontSendNotification);
    processor.componentPalette().themePercent = themeDial->slider.getValue();
    processor.syncThemeVisualState();
    themeDial->slider.setDoubleClickReturnValue(true, 50.0);
    themeDial->slider.onInitReset = [this]
    {
        themeDial->slider.setValue(50.0, juce::sendNotificationSync);
    };
    themeDial->slider.setTextBoxStyle(
        juce::Slider::NoTextBox, false, 0, 0);
    themeDial->slider.getProperties().set("afterglowTopBarKnob", true);
    themeDial->slider.onValueChange = [this]
    {
        processor.componentPalette().themePercent = themeDial->slider.getValue();
        processor.syncThemeVisualState();
        information.setText(
            contextHelpText(
                "Theme",
                "Fade from background artwork to the selected gradient."),
            juce::dontSendNotification);
        repaint();
        if (sequencerPanel != nullptr)
            sequencerPanel->repaint();
    };

    componentThemeEditor = std::make_unique<
        duskTheme::ComponentThemeEditor>(
            *this, processor.componentPalette(),
            processor.componentThemeFile(),
            processor.componentThemeSettings(),
            [this] {
                refreshComponentTheme();
                processor.syncThemeVisualState();
                processor.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
            },
            [this] { return themeDial->slider.getValue(); },
            [this](const juce::String& message)
            {
                information.setText(message, juce::dontSendNotification);
            },
            [this](bool visible)
            {
                componentThemeButton.setToggleState(
                    visible, juce::dontSendNotification);
            });
    componentThemeButton.setName("Theme Editor");
    componentThemeButton.setTooltip(
        "Customise and share Dusk's component colour palette");
    componentThemeButton.setMouseCursor(
        juce::MouseCursor::PointingHandCursor);
    componentThemeButton.getProperties().set("themeGearIcon", true);
    componentThemeButton.getProperties().set("yellowActive", true);
    componentThemeButton.getProperties().set(
        "activeColour", presetAccentColour.toString());
    componentThemeButton.setClickingTogglesState(false);
    componentThemeButton.onClick = [this]
    {
        componentThemeEditor->setZoomScale(juce::jmin(
            static_cast<float>(getWidth()) / static_cast<float>(designWidth),
            static_cast<float>(getHeight()) / static_cast<float>(activeDesignHeight())));
        componentThemeEditor->show(! componentThemeEditor->isVisible());
    };
    content.addAndMakeVisible(componentThemeButton);

    swapFiltersButton.setName("Swap Filters");
    swapFiltersButton.setTooltip(
        "Exchange both filters' complete settings and sequencer targets without changing routing, global controls or MIDI Learn assignments.");
    swapFiltersButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    swapFiltersButton.getProperties().set("swapFiltersIcon", true);
    swapFiltersButton.setClickingTogglesState(false);
    swapFiltersButton.onClick = [this]
    {
        const juce::ScopedValueSetter<bool> guard(applyingFilterModel, true);
        if (! processor.swapFilterSettings())
            return;
        std::swap(selectedFactoryFilterModels[0], selectedFactoryFilterModels[1]);
        std::swap(selectedUserFilterModelFiles[0], selectedUserFilterModelFiles[1]);
        refreshFilterModelBoxes();
        updateArchitectureContext();
        for (int filter = 1; filter <= 2; ++filter)
        {
            updateFilterTypeButtons(filter);
            updateCombModeButtons(filter);
            updateDistortionPlacementButtons(filter);
        }
        updatePresetBrowserVisibility();
        information.setText(
            "SWAP FILTERS | Both filter configurations and their sequencer targets exchanged.",
            juce::dontSendNotification);
    };
    content.addAndMakeVisible(swapFiltersButton);

    browserMixDial = addDial(
        "mix", "MIX",
        "Browser copy of the main Mix control. It changes the same Mix level without becoming a sequencer target.");
    browserMixDial->parameterId.clear();
    browserMixDial->label.parameterIdProvider = {};
    browserMixDial->label.setInterceptsMouseClicks(false, false);
    browserMixDial->label.setTooltip("Browser copy of the main Mix control");
    browserMixDial->slider.setTextBoxStyle(
        juce::Slider::NoTextBox, false, 0, 0);
    browserMixDial->slider.getProperties().set("afterglowTopBarKnob", true);
    browserMixDial->slider.setCentreDetent(50.0);
    browserMixDial->slider.setDoubleClickReturnValue(true, 50.0);
    browserMixDial->slider.textFromValueFunction = [](double value)
    {
        const double signedValue = 2.0 * value - 100.0;
        return juce::String(signedValue, 1) + "%";
    };
    browserMixDial->slider.valueFromTextFunction = [](const juce::String& text)
    { return juce::jlimit(0.0, 100.0, 50.0 + 0.5 * static_cast<double>(text.getFloatValue())); };
    browserMixDial->slider.updateText();
    browserMixDial->slider.setTooltip(
        "Adjust Mix while the preset browser is open");
    browserMixDial->slider.setVisible(false);
    browserMixDial->label.setVisible(false);

    const auto configureDesignerTitle = [this](
        juce::Label& label, const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centredLeft);
        label.setColour(juce::Label::textColourId, knobValueColour);
        label.setFont(juce::Font(juce::FontOptions(
            10.5f, juce::Font::bold)));
        label.setMinimumHorizontalScale(1.0f);
        label.setInterceptsMouseClicks(false, false);
        content.addChildComponent(label);
    };
    configureDesignerTitle(designer1Placeholder, "MODE DESIGNER");
    configureDesignerTitle(designer2Placeholder, "MODE DESIGNER");

    responseDisplay.colourForFilter = [this](int filterIndex)
    {
        return filterAccent(filterIndex);
    };
    content.addAndMakeVisible(responseDisplay);

    const auto configureCombo = [this](SteppedComboBox& box,
                                        juce::Label& label,
                                        const juce::String& title,
                                        const juce::String& tooltip)
    {
        box.setJustificationType(juce::Justification::centred);
        box.setColour(juce::ComboBox::backgroundColourId,
                      juce::Colour(0xff19151f));
        box.setColour(juce::ComboBox::textColourId, knobValueColour);
        box.setColour(juce::ComboBox::outlineColourId, knobTrackColour);
        box.setColour(juce::ComboBox::arrowColourId, knobIndicatorColour);
        box.setScrollWheelEnabled(true);
        box.setName(title);
        box.getProperties().set(contextHelpTitleProperty, title);
        box.setTooltip(tooltip);
        content.addAndMakeVisible(box);
        label.setText(title.toUpperCase(), juce::dontSendNotification);
        label.setName(title);
        label.getProperties().set(contextHelpTitleProperty, title);
        label.setTooltip(tooltip);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, knobLabelColour);
        label.setFont(juce::Font(juce::FontOptions(
            10.5f, juce::Font::bold)));
        content.addAndMakeVisible(label);
    };

    juce::StringArray distortionTypeNames {
        "Soft Clip", "Saturation", "Tube", "Rectify", "Crackle",
        "Lightning", "Amp", "Bumpy", "Asym", "Razor", "Pixelated",
        "Comb", "Stressed", "Samurai", "Fresh", "Hard Clip", "Fuzz"
    };
    juce::StringArray architectureNames;
    for (const auto& descriptor : dusk::architecture::descriptors)
        architectureNames.add(descriptor.displayName);
    distortionTypeNames.sortNatural();
    routingBox.addItemList(
        { "Filter 1", "Filter 2", "1 > 2", "1 + 2", "2 > 1" }, 1);
    filter1ArchitectureBox.addItemList(architectureNames, 1);
    filter2ArchitectureBox.addItemList(architectureNames, 1);
    filter1TypeBox.addItemList(
        { "LPF", "BPF", "HPF", "NOTCH", "PEAK",
          "LO SHELF", "HI SHELF", "BELL", "TILT" }, 1);
    filter2TypeBox.addItemList(
        { "LPF", "BPF", "HPF", "NOTCH", "PEAK",
          "LO SHELF", "HI SHELF", "BELL", "TILT" }, 1);
    filter1CombModeBox.addItemList(
        { "Feedback", "Feedforward", "All-pass" }, 1);
    filter2CombModeBox.addItemList(
        { "Feedback", "Feedforward", "All-pass" }, 1);
    filter1DistortionTypeBox.addItemList(distortionTypeNames, 1);
    filter2DistortionTypeBox.addItemList(distortionTypeNames, 1);
    filter1DistortionPlacementBox.addItemList(
        { "Pre", "Internal", "Post" }, 1);
    filter2DistortionPlacementBox.addItemList(
        { "Pre", "Internal", "Post" }, 1);
    configureCombo(routingBox, routingLabel, "Routing",
        "Choose either filter alone, serial processing in either order, or parallel processing.");
    configureCombo(filter1ArchitectureBox, filter1ArchitectureLabel,
        "Architecture",
        "Choose Filter 1's genuine DSP structure. Factory and User Models configure its supported Designer controls rather than replace the architecture.");
    configureCombo(filter2ArchitectureBox, filter2ArchitectureLabel,
        "Architecture",
        "Choose Filter 2's DSP structure independently. Its Designer changes to the controls supported by the selected architecture.");
    configureCombo(filter1TypeBox, filter1TypeLabel, "Type",
        "Choose Filter 1's standard response, including four gain-controlled EQ Types.");
    configureCombo(filter2TypeBox, filter2TypeLabel, "Type",
        "Choose Filter 2's standard response independently from Filter 1.");
    configureCombo(filter1CombModeBox, filter1CombModeLabel, "Comb Mode",
        "Choose Filter 1 Comb's Feedback, Feedforward or All-pass structure. Each mode keeps independent live delay state and changes safely by crossfade.");
    configureCombo(filter2CombModeBox, filter2CombModeLabel, "Comb Mode",
        "Choose Filter 2 Comb's independent Feedback, Feedforward or All-pass structure.");
    configureCombo(filter1DistortionTypeBox, filter1DistortionTypeLabel,
        "Dist Type", "Choose Filter 1's independent distortion model.");
    configureCombo(filter2DistortionTypeBox, filter2DistortionTypeLabel,
        "Dist Type", "Choose Filter 2's independent distortion model.");
    configureCombo(filter1DistortionPlacementBox,
        filter1DistortionPlacementLabel, "Placement",
        "Place Filter 1 distortion before its input, inside its selected architecture, or after its output.");
    configureCombo(filter2DistortionPlacementBox,
        filter2DistortionPlacementLabel, "Placement",
        "Place Filter 2 distortion before its input, inside its selected architecture, or after its output.");
    configureCombo(filter1ModelBox, filter1ModelLabel, "Model",
        "Recall a Factory or User configuration of Filter 1's Architecture and Designer controls. Standard FILTER controls and Filter 2 remain unchanged.");
    configureCombo(filter2ModelBox, filter2ModelLabel, "Model",
        "Recall a Factory or User configuration of Filter 2's Architecture and Designer controls. Standard FILTER controls and Filter 1 remain unchanged.");
    filter1ModelBox.getProperties().set("twoColumnPopup", true);
    filter2ModelBox.getProperties().set("twoColumnPopup", true);
    const auto configureModelMenuButton = [this](
        juce::ToggleButton& button, int filterIndex)
    {
        const auto filterName = juce::String("Filter ")
            + juce::String(filterIndex);
        button.setName(filterName + " Model Menu");
        button.setButtonText("...");
        button.setClickingTogglesState(false);
        button.getProperties().set("standardTextButton", true);
        button.getProperties().set(
            "activeColour", knobIndicatorColour.toString());
        button.setTooltip(
            "Save the current " + filterName
            + " Architecture and Designer settings as a User Model, refresh the list, or open the Models folder");
        button.onClick = [this, filterIndex]
        {
            showFilterModelMenu(filterIndex);
        };
        content.addAndMakeVisible(button);
    };
    configureModelMenuButton(filter1ModelMenuButton, 1);
    configureModelMenuButton(filter2ModelMenuButton, 2);
    filter1ModelBox.setTextWhenNothingSelected("CUSTOM");
    filter2ModelBox.setTextWhenNothingSelected("CUSTOM");
    filter1ModelBox.onChange = [this]
    {
        handleFilterModelSelection(1);
    };
    filter2ModelBox.onChange = [this]
    {
        handleFilterModelSelection(2);
    };

    constexpr std::array<const char*, 9> filterTypeTooltips
    {{
        "Low-pass retains frequencies below Cutoff.",
        "Band-pass retains a resonant band around Cutoff using the selected architecture's available outputs and pole taps.",
        "High-pass retains frequencies above Cutoff.",
        "Notch rejects a resonant band around Cutoff.",
        "Peak produces the selected architecture's narrow resonant peak response.",
        "LO SHELF boosts or cuts frequencies below Cutoff using Gain.",
        "HI SHELF boosts or cuts frequencies above Cutoff using Gain.",
        "Bell boosts or cuts a broad parametric band around Cutoff using Resonance and Gain.",
        "Tilt rotates the tonal balance around Cutoff, cutting one side while boosting the other."
    }};
    const auto configureTypeButtons = [this, &filterTypeTooltips](
        auto& buttons, SteppedComboBox& bridge,
        const juce::String& parameterId)
    {
        for (size_t index = 0; index < buttons.size(); ++index)
        {
            auto& button = buttons[index];
            button.setMode(static_cast<int>(index));
            button.setClickingTogglesState(false);
            button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            button.setName("Type");
            button.getProperties().set(contextHelpTitleProperty, "Type");
            button.getProperties().set("midiLearnId", parameterId);
            button.setTooltip(filterTypeTooltips[index]);
            button.onClick = [this, bridgePtr = &bridge,
                              index, parameterId]
            {
                bridgePtr->setSelectedId(
                    static_cast<int>(index) + 1,
                    juce::sendNotificationSync);
                updateFilterTypeButtons(
                    parameterId == "filter2Type" ? 2 : 1);
            };
            content.addAndMakeVisible(button);
        }
    };
    configureTypeButtons(
        filter1TypeButtons, filter1TypeBox, "filter1Type");
    configureTypeButtons(
        filter2TypeButtons, filter2TypeBox, "filter2Type");

    constexpr std::array<const char*, 3> combModeNames
        {{ "FDBK", "FFWD", "ALL-PASS" }};
    constexpr std::array<const char*, 3> combModeTooltips
    {{
        "Feedback returns the delayed signal through the comb loop.",
        "Feedforward mixes the delayed signal without recirculating it.",
        "All-pass uses the comb delay primarily for phase movement."
    }};
    const auto configureCombModeButtons = [this, &combModeNames,
                                            &combModeTooltips](
        auto& buttons, SteppedComboBox& bridge,
        const juce::String& parameterId)
    {
        for (size_t index = 0; index < buttons.size(); ++index)
        {
            auto& button = buttons[index];
            button.setButtonText(combModeNames[index]);
            button.setClickingTogglesState(false);
            button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            button.setName("Comb Mode");
            button.getProperties().set(
                contextHelpTitleProperty, "Comb Mode");
            button.getProperties().set("midiLearnId", parameterId);
            dca::compactRadio::configure(button);
            button.setTooltip(combModeTooltips[index]);
            button.onClick = [this, bridgePtr = &bridge,
                              index, parameterId]
            {
                bridgePtr->setSelectedId(
                    static_cast<int>(index) + 1,
                    juce::sendNotificationSync);
                updateCombModeButtons(
                    parameterId == "filter2CombMode" ? 2 : 1);
            };
            content.addAndMakeVisible(button);
        }
    };
    configureCombModeButtons(
        filter1CombModeButtons, filter1CombModeBox, "filter1CombMode");
    configureCombModeButtons(
        filter2CombModeButtons, filter2CombModeBox, "filter2CombMode");

    constexpr std::array<const char*, 3> placementNames
        {{ "PRE", "INTERNAL", "POST" }};
    constexpr std::array<const char*, 3> placementTooltips
    {{
        "Place distortion before the filter architecture.",
        "Place distortion inside the selected filter architecture.",
        "Place distortion after the filter architecture."
    }};
    const auto configurePlacementButtons = [this, &placementNames,
                                             &placementTooltips](
        auto& buttons, SteppedComboBox& bridge,
        const juce::String& parameterId)
    {
        for (size_t index = 0; index < buttons.size(); ++index)
        {
            auto& button = buttons[index];
            button.setButtonText(placementNames[index]);
            button.setClickingTogglesState(false);
            button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            button.setName("Placement");
            button.getProperties().set(
                contextHelpTitleProperty, "Placement");
            button.getProperties().set("midiLearnId", parameterId);
            dca::compactRadio::configure(button);
            button.setTooltip(placementTooltips[index]);
            button.onClick = [this, bridgePtr = &bridge,
                              index, parameterId]
            {
                bridgePtr->setSelectedId(
                    static_cast<int>(index) + 1,
                    juce::sendNotificationSync);
                updateDistortionPlacementButtons(
                    parameterId == "filter2DistortionPlacement" ? 2 : 1);
            };
            content.addAndMakeVisible(button);
        }
    };
    configurePlacementButtons(filter1PlacementButtons,
        filter1DistortionPlacementBox, "filter1DistortionPlacement");
    configurePlacementButtons(filter2PlacementButtons,
        filter2DistortionPlacementBox, "filter2DistortionPlacement");

    routingBox.getProperties().set("midiLearnId", "routing");
    filter1ArchitectureBox.getProperties().set(
        "midiLearnId", "filter1Architecture");
    filter2ArchitectureBox.getProperties().set(
        "midiLearnId", "filter2Architecture");
    filter1TypeBox.getProperties().set("midiLearnId", "filter1Type");
    filter2TypeBox.getProperties().set("midiLearnId", "filter2Type");
    filter1CombModeBox.getProperties().set(
        "midiLearnId", "filter1CombMode");
    filter2CombModeBox.getProperties().set(
        "midiLearnId", "filter2CombMode");
    filter1DistortionTypeBox.getProperties().set(
        "midiLearnId", "filter1DistortionType");
    filter2DistortionTypeBox.getProperties().set(
        "midiLearnId", "filter2DistortionType");
    filter1DistortionPlacementBox.getProperties().set(
        "midiLearnId", "filter1DistortionPlacement");
    filter2DistortionPlacementBox.getProperties().set(
        "midiLearnId", "filter2DistortionPlacement");

    routingAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "routing", routingBox);
    filter1ArchitectureAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter1Architecture",
            filter1ArchitectureBox);
    filter2ArchitectureAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter2Architecture",
            filter2ArchitectureBox);
    filter1TypeAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter1Type", filter1TypeBox);
    filter2TypeAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter2Type", filter2TypeBox);
    filter1CombModeAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter1CombMode", filter1CombModeBox);
    filter2CombModeAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter2CombMode", filter2CombModeBox);
    filter1DistortionTypeAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter1DistortionType",
            filter1DistortionTypeBox);
    filter2DistortionTypeAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter2DistortionType",
            filter2DistortionTypeBox);
    filter1DistortionPlacementAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter1DistortionPlacement",
            filter1DistortionPlacementBox);
    filter2DistortionPlacementAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, "filter2DistortionPlacement",
            filter2DistortionPlacementBox);
    filter1DistortionPlacementBox.onChange = [this]
    {
        updateDistortionPlacementButtons(1);
    };
    filter2DistortionPlacementBox.onChange = [this]
    {
        updateDistortionPlacementButtons(2);
    };
    filter1CombModeBox.onChange = [this]
    {
        updateCombModeButtons(1);
    };
    filter2CombModeBox.onChange = [this]
    {
        updateCombModeButtons(2);
    };
    filter1ArchitectureBox.onChange = [this]
    {
        if (! applyingFilterModel)
            markFilterModelCustom(1);
        updateArchitectureContext();
        updatePresetBrowserVisibility();
    };
    filter2ArchitectureBox.onChange = [this]
    {
        if (! applyingFilterModel)
            markFilterModelCustom(2);
        updateArchitectureContext();
        updatePresetBrowserVisibility();
    };
    updateArchitectureContext();
    refreshFilterModelBoxes();

    const auto configureFilterPower = [this](
        juce::ToggleButton& button, const juce::String& filterName,
        const juce::String& number)
    {
        button.setClickingTogglesState(true);
        button.getProperties().set("statusLedOnly", true);
        button.getProperties().set("ledDiameter", 16.0f);
        button.getProperties().set(
            "activeColour", linkLedColour.toString());
        button.setButtonText(number);
        button.setName(filterName + " Power");
        button.setTooltip(
            "Switch " + filterName
            + " processing on or off. Lit amber means the filter is on.");
        content.addAndMakeVisible(button);
    };
    configureFilterPower(filter1PowerButton, "Filter 1", "1");
    configureFilterPower(filter2PowerButton, "Filter 2", "2");
    filter1PowerButton.getProperties().set(
        "midiLearnId", "filter1Enabled");
    filter2PowerButton.getProperties().set(
        "midiLearnId", "filter2Enabled");
    filter1PowerAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processor.parameters, "filter1Enabled", filter1PowerButton);
    filter2PowerAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processor.parameters, "filter2Enabled", filter2PowerButton);
    const auto configureDistortionHelp = [this](
        SteppedComboBox& box, const juce::String& filterName)
    {
        auto* const targetBox = &box;
        box.onChange = [this, targetBox, filterName]
        {
            const int type = DuskAudioProcessor::distortionAlgorithmForChoice(
                targetBox->getSelectedItemIndex());
            information.setText(
                contextHelpText(
                    filterName + " Dist Type: " + targetBox->getText(),
                    juce::String(
                        distortionSummaries[static_cast<size_t>(type)])
                        + ". "
                        + distortionDetails[static_cast<size_t>(type)]),
                juce::dontSendNotification);
        };
    };
    configureDistortionHelp(filter1DistortionTypeBox, "FILTER 1");
    configureDistortionHelp(filter2DistortionTypeBox, "FILTER 2");

    const auto configureFilterTypeHelp = [this](
        SteppedComboBox& box, const juce::String& filterName,
        int filterIndex)
    {
        auto* const targetBox = &box;
        box.onChange = [this, targetBox, filterName, filterIndex]
        {
            constexpr std::array<const char*, 9> details
            {
                "Low-pass retains frequencies below Cutoff.",
                "Band-pass retains a resonant band around Cutoff using the selected architecture's own available outputs and pole taps.",
                "High-pass retains frequencies above Cutoff.",
                "Notch rejects a resonant band around Cutoff.",
                "Peak produces the selected architecture's resonant peak response.",
                "LO SHELF boosts or cuts below Cutoff using the Gain control and a fixed 12 dB architecture core.",
                "HI SHELF boosts or cuts above Cutoff using the Gain control and a fixed 12 dB architecture core.",
                "Bell boosts or cuts a parametric band around Cutoff using Resonance for width and Gain for level.",
                "Tilt rotates the tonal balance around Cutoff, cutting one side while boosting the other with the Gain control."
            };
            const int type = juce::jlimit(
                0, static_cast<int>(details.size()) - 1,
                targetBox->getSelectedItemIndex());
            information.setText(
                contextHelpText(
                    filterName + " Type: " + targetBox->getText(),
                    details[static_cast<size_t>(type)]),
                juce::dontSendNotification);
            updateFilterTypeButtons(filterIndex);
            updatePresetBrowserVisibility();
        };
    };
    configureFilterTypeHelp(filter1TypeBox, "FILTER 1", 1);
    configureFilterTypeHelp(filter2TypeBox, "FILTER 2", 2);
    updateFilterTypeButtons(1);
    updateFilterTypeButtons(2);
    updateCombModeButtons(1);
    updateCombModeButtons(2);
    updateDistortionPlacementButtons(1);
    updateDistortionPlacementButtons(2);

    const auto trackLockedMix = [this](Dial& dial)
    {
        const auto existing = dial.slider.onValueChange;
        dial.slider.onValueChange = [this, &dial, existing]
        {
            if (existing != nullptr)
                existing();
            if (mixLockButton.getToggleState() && ! restoringLockedMix)
                lockedMixValue = dial.slider.getValue();
        };
    };
    trackLockedMix(*mixDial);
    trackLockedMix(*browserMixDial);
    mixLockButton.setClickingTogglesState(true);
    mixLockButton.setName("Mix Lock");
    mixLockButton.getProperties().set("mixLockIcon", true);
    mixLockButton.getProperties().set(
        "activeColour", knobIndicatorColour.toString());
    mixLockButton.setTooltip(
        "Lock the current Mix level so loading presets cannot change it");
    mixLockButton.onClick = [this]
    {
        if (mixLockButton.getToggleState() && mixDial != nullptr)
            lockedMixValue = mixDial->slider.getValue();
        information.setText(
            mixLockButton.getToggleState()
                ? "MIX LOCK: ON | Presets retain the current Mix level."
                : "MIX LOCK: OFF | Presets can load their saved Mix level.",
            juce::dontSendNotification);
    };
    content.addAndMakeVisible(mixLockButton);

    bypassButton.setName("Power");
    bypassButton.setTooltip("Switch Dusk processing on or off");
    bypassButton.getProperties().set("ledOnly", true);
    bypassButton.getProperties().set("ledDiameter", 24.0f);
    bypassButton.getProperties().set(
        "activeColour", powerLedColour.toString());
    bypassButton.getProperties().set("midiLearnId", "bypass");
    content.addAndMakeVisible(bypassButton);
    if (auto* parameter = processor.parameters.getParameter("bypass"))
        bypassAttachment = std::make_unique<juce::ParameterAttachment>(
            *parameter,
            [this](float value)
            {
                bypassButton.setToggleState(
                    value < 0.5f, juce::dontSendNotification);
            });
    bypassButton.onClick = [this]
    {
        // The host parameter is Bypass, while the UI presents Power.
        if (auto* parameter = processor.parameters.getParameter("bypass"))
        {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(
                bypassButton.getToggleState() ? 0.0f : 1.0f);
            parameter->endChangeGesture();
        }
    };
    if (bypassAttachment != nullptr)
        bypassAttachment->sendInitialUpdate();

    presetBrowserButton.setName("Preset Browser");
    presetBrowserButton.setTooltip("Open or close the preset browser");
    presetBrowserButton.getProperties().set("listIcon", true);
    presetBrowserButton.getProperties().set("yellowActive", true);
    presetBrowserButton.getProperties().set(
        "activeColour", presetAccentColour.toString());
    presetBrowserButton.setClickingTogglesState(true);
    presetBrowserButton.onClick = [this]
    {
        setPresetBrowserOpen(presetBrowserButton.getToggleState());
    };
    content.addAndMakeVisible(presetBrowserButton);

    const auto configurePresetStepButton = [this](
        juce::ToggleButton& button, int direction,
        const juce::String& description)
    {
        button.setName(description);
        button.setTooltip(description);
        button.getProperties().set("presetArrowDirection", direction);
        button.setClickingTogglesState(false);
        content.addAndMakeVisible(button);
    };
    configurePresetStepButton(previousPresetButton, -1, "Previous preset");
    configurePresetStepButton(nextPresetButton, 1, "Next preset");
    previousPresetButton.onClick = [this] { stepPreset(-1); };
    nextPresetButton.onClick = [this] { stepPreset(1); };

    currentPresetLabel.setJustificationType(juce::Justification::centred);
    currentPresetLabel.setColour(juce::Label::backgroundColourId,
                                 juce::Colour(0xff14181d));
    currentPresetLabel.setColour(juce::Label::outlineColourId,
                                 knobTrackColour);
    currentPresetLabel.setColour(juce::Label::textColourId,
                                 knobValueColour);
    currentPresetLabel.setFont(juce::Font(
        juce::FontOptions(10.0f, juce::Font::bold)));
    currentPresetLabel.setMinimumHorizontalScale(0.68f);
    currentPresetLabel.setInterceptsMouseClicks(true, false);
    currentPresetLabel.setName("Current Preset");
    currentPresetLabel.onStep = [this](int direction) { stepPreset(direction); };
    currentPresetLabel.onShowMenu = [this] { showPresetQuickMenu(); };
    content.addAndMakeVisible(currentPresetLabel);

    const auto configureBrowserHeading = [this](
        juce::Label& label, const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centredLeft);
        label.setColour(juce::Label::textColourId, knobLabelColour);
        label.setFont(juce::Font(juce::FontOptions(
            9.5f, juce::Font::bold)));
        content.addChildComponent(label);
    };
    configureBrowserHeading(presetFolderLabel, "FOLDERS");
    configureBrowserHeading(presetListLabel, "PRESETS");
    presetFolderTree.setRootItemVisible(false);
    presetFolderTree.setDefaultOpenness(false);
    presetFolderTree.setIndentSize(14);
    presetFolderTree.setColour(juce::TreeView::backgroundColourId,
                               juce::Colour(0xff11151a));
    presetFolderTree.setColour(juce::TreeView::linesColourId,
                               knobTrackColour);
    presetFolderTree.setColour(
        juce::TreeView::selectedItemBackgroundColourId,
        juce::Colours::transparentBlack);
    content.addChildComponent(presetFolderTree);
    presetList.setRowHeight(22);
    presetList.setColour(juce::ListBox::backgroundColourId,
                         juce::Colour(0xff11151a));
    presetList.setColour(juce::ListBox::outlineColourId, knobTrackColour);
    presetList.setOutlineThickness(1);
    presetList.onHorizontalStep = [this](int direction)
    {
        return handlePresetCursorKey(direction);
    };
    content.addChildComponent(presetList);

    const auto configureBrowserActionButton = [this](
        juce::ToggleButton& button, const juce::String& name,
        const juce::Identifier& icon)
    {
        button.setName(name);
        button.setTooltip(name);
        button.getProperties().set(icon, true);
        button.getProperties().set(
            "activeColour", presetAccentColour.toString());
        button.setClickingTogglesState(false);
        content.addChildComponent(button);
    };
    configureBrowserActionButton(
        presetSaveButton, "Save preset", juce::Identifier("saveIcon"));
    configureBrowserActionButton(
        presetSaveAsButton, "Save preset as", juce::Identifier("saveAsIcon"));
    configureBrowserActionButton(
        presetOpenFolderButton, "Open current preset folder",
        juce::Identifier("folderIcon"));
    presetSaveButton.onClick = [this] { saveCurrentPreset(); };
    presetSaveAsButton.onClick = [this] { showPresetSaveAs(); };
    presetOpenFolderButton.onClick = [this]
    {
        const auto root = DuskAudioProcessor::getPresetsDirectory();
        auto folder = selectedPresetFolder;
        if (! folder.isDirectory()
            || (folder != root && ! folder.isAChildOf(root)))
            folder = root;
        if (! folder.startAsProcess())
            information.setText(
                "PRESET FOLDER | The current folder could not be opened.",
                juce::dontSendNotification);
    };

    midiLearnButton.setName("MIDI LEARN");
    midiLearnButton.setTooltip(
        "Click a highlighted control, then move a MIDI CC controller; right-click to clear its assignment.");
    midiLearnButton.setClickingTogglesState(true);
    midiLearnButton.getProperties().set("midiLearnIcon", true);
    midiLearnButton.getProperties().set("yellowActive", true);
    midiLearnButton.getProperties().set(
        "activeColour", knobIndicatorColour.toString());
    midiLearnButton.onClick = [this]
    {
        setMidiLearnOpen(midiLearnButton.getToggleState());
    };
    content.addAndMakeVisible(midiLearnButton);

    randomButton.setClickingTogglesState(false);
    randomButton.setName("Randomise");
    randomButton.getProperties().set("randomIcon", true);
    randomButton.getProperties().set(
        "activeColour", knobIndicatorColour.toString());
    randomButton.setTooltip(
        "Randomise both filters' standard and architecture-specific controls, including Diode Ladder, plus a safe OUT level while leaving Architecture, routing, filter power, placement, Mix, main Power and the sequencer unchanged");
    randomButton.onClick = [this] { randomiseEffectParameters(); };
    content.addAndMakeVisible(randomButton);

    information.setText(
        "DUSK 1.34.4 | Theme and preset recall.",
        juce::dontSendNotification);
    information.setColour(juce::Label::textColourId,
                          juce::Colours::lightgrey);
    information.setJustificationType(juce::Justification::centredLeft);
    information.setFont(juce::FontOptions(11.5f));
    information.setMinimumHorizontalScale(1.0f);
    content.addAndMakeVisible(information);

    int lowerPanelState = processor.getEditorLowerPanelState();
    if (lowerPanelState < 0)
        lowerPanelState = storedSettings.sequencerOpen ? 1 : 0;
    sequencerOpen = (lowerPanelState & 1) != 0;
    envelopeViewSelected = (lowerPanelState & 2) != 0;
    selectedSequencerBank = lowerPanelState >> 2;
    processor.setEditorLowerPanelState(lowerPanelState);
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
    {
        auto& panel = sequencerPanels[static_cast<size_t>(bank)];
        panel = std::make_unique<SequencerPanel>(
            processor, lookAndFeel,
            [this](juce::Graphics& g, juce::Rectangle<float> area)
            {
                duskTheme::paintSurround(g, area, static_cast<float>(collapsedDesignHeight), designWidth, expandedDesignHeight,
                    backgroundImage, themeDial != nullptr ? static_cast<float>(themeDial->slider.getValue()) : 50.0f,
                    processor.componentPalette());
            },
            [this](const juce::String& helpText)
            {
                information.setText(helpText, juce::dontSendNotification);
            },
            [this] { return colourBarColour(); }, bank);
        content.addChildComponent(*panel);
        panel->setAnimate(storedSettings.sequencerAnimate);
        panel->setEnvView(envelopeViewSelected);
        panel->onEnvViewChanged=[this](bool enabled)
        {
            envelopeViewSelected = enabled;
            for(auto& other:sequencerPanels) if(other) other->setEnvView(enabled);
            storeLowerPanelState();
            updateSequencerTargetHighlights();
        };
        panel->onBankSelected = [this](int choice)
        {
            if (sequencerPanel == sequencerPanels[static_cast<size_t>(choice)].get()) return;
            if (sequencerPanel != nullptr) sequencerPanel->setVisible(false);
            selectedSequencerBank = choice;
            sequencerPanel = sequencerPanels[static_cast<size_t>(choice)].get();
            storeLowerPanelState();
            sequencerPanel->setVisible(sequencerOpen);
            sequencerPanel->timerTick();
            updateSequencerTargetHighlights();
            updateAnimatedParameterDisplays();
        };
        panel->onAnimateChanged = [this]
        {
            if (sequencerPanel == nullptr) return;
            for (auto& other : sequencerPanels) if (other != nullptr) other->setAnimate(sequencerPanel->getAnimate());
            updateAnimatedParameterDisplays();
            saveInterfaceSettings();
        };
    }
    sequencerPanel = sequencerPanels[static_cast<size_t>(selectedSequencerBank)].get();
    sequencerPanel->setVisible(sequencerOpen);

    sequencerButton.setClickingTogglesState(true);
    sequencerButton.setName("Sequencer");
    sequencerButton.setToggleState(sequencerOpen,
                                   juce::dontSendNotification);
    sequencerButton.getProperties().set("standardTextButton", true);
    sequencerButton.getProperties().set("yellowActive", true);
    sequencerButton.getProperties().set(
        "activeColour", controlAccentColour.toString());
    sequencerButton.setTooltip("Show or hide the sequencer");
    sequencerButton.onClick = [this]
    {
        setSequencerOpen(sequencerButton.getToggleState());
    };
    content.addAndMakeVisible(sequencerButton);
    sequencerButton.getProperties().set("hasSequencerPower", true);
    sequencerPowerButton.setName("Sequencer Master On");
    sequencerPowerButton.setTooltip("Enable or disable all three modulation sequencers");
    sequencerPowerButton.setClickingTogglesState(true);
    sequencerPowerButton.getProperties().set("midiLearnId", "sequencerMasterEnabled");
    sequencerPowerButton.getProperties().set("statusLedOnly", true);
    sequencerPowerButton.getProperties().set("ledDiameter", 8.0f);
    sequencerPowerButton.getProperties().set("activeColour", powerLedColour.toString());
    sequencerButton.addAndMakeVisible(sequencerPowerButton);
    sequencerPowerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "sequencerMasterEnabled", sequencerPowerButton);



    midiLearnOverlay = std::make_unique<MidiLearnOverlay>(*this);
    content.addChildComponent(*midiLearnOverlay);
    midiLearnOverlay->setVisible(false);

    updateSequencerTargetHighlights();
    updatePresetNavigationDisplay();
    updatePresetBrowserVisibility();
    updateFilterControlEnablement();
    refreshComponentTheme();
    setResizable(true, true);
    updateEditorResizeLimits();
    const float scale = static_cast<float>(
        processor.getEditorZoomPercent()) * 0.01f;
    setSize(juce::roundToInt(static_cast<float>(designWidth) * scale),
            juce::roundToInt(static_cast<float>(activeDesignHeight()) * scale));
    observedEditorWidth = getWidth();
    zoomTrackingReady = true;
    observedThemeValue = themeDial->slider.getValue();
    observedThemeRevision = processor.themeVisualRevision();
    saveInterfaceSettings();
    startTimerHz(30);
}

DuskAudioProcessorEditor::~DuskAudioProcessorEditor()
{
    closingEditor = true;
    stopTimer();
    componentThemeEditor.reset();
    juce::PopupMenu::dismissAllActiveMenus();
    presetFileChooser.reset();
    filterModelFileChooser.reset();
    if (presetOverwriteWindow != nullptr)
    {
        presetOverwriteWindow->exitModalState(0);
        presetOverwriteWindow->setLookAndFeel(nullptr);
        presetOverwriteWindow.reset();
    }
    if (presetDeleteWindow != nullptr)
    {
        presetDeleteWindow->exitModalState(0);
        presetDeleteWindow->setLookAndFeel(nullptr);
        presetDeleteWindow.reset();
    }
    processor.cancelMidiLearn();
    midiLearnOverlay.reset();
    saveInterfaceSettings();
    if (presetFolderNameWindow != nullptr)
    {
        presetFolderNameWindow->exitModalState(0);
        presetFolderNameWindow->setLookAndFeel(nullptr);
        presetFolderNameWindow.reset();
    }
    sequencerPanel = nullptr;
    for (auto& panel : sequencerPanels) panel.reset();
    content.removeMouseListener(this);
    presetFolderTree.setRootItem(nullptr);
    presetFolderRoot.reset();
    setLookAndFeel(nullptr);
}

bool DuskAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getKeyCode() == juce::KeyPress::leftKey)
        return handlePresetCursorKey(-1);
    if (key.getKeyCode() == juce::KeyPress::rightKey)
        return handlePresetCursorKey(1);
    return juce::AudioProcessorEditor::keyPressed(key);
}

void DuskAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    if (! presetBrowserOpen || ! event.mods.isPopupMenu())
        return;
    for (auto* component = event.eventComponent; component != nullptr;
         component = component->getParentComponent())
    {
        if (component != &presetList)
            continue;
        const auto relative = event.getEventRelativeTo(&presetList);
        const int row = presetList.getRowContainingPosition(
            juce::roundToInt(relative.position.x),
            juce::roundToInt(relative.position.y));
        if (row < 0)
            showPresetContextMenu({}, event.getScreenPosition());
        return;
    }
}

void DuskAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event)
{
    // The existing editor listener observes child controls. Start the same
    // target-list drag as a parameter heading, without changing a normal click.
    if (!event.mods.isLeftButtonDown() || event.getDistanceFromDragStart() < 4
        || !sequencerOpen || isDragAndDropActive()
        || (midiLearnOverlay != nullptr && midiLearnOverlay->isVisible()))
        return;

    const auto* source = event.eventComponent;
    juce::String parameterId;
    if (source == &filter1PowerButton) parameterId = "filter1Enabled";
    else if (source == &filter2PowerButton) parameterId = "filter2Enabled";
    else if (source == &bypassButton) parameterId = "bypass";
    else if (source != nullptr) parameterId=source->getProperties().getWithDefault("envDragId",juce::var()).toString();
    if (dusk::sequencer::targetChoiceForParameter(parameterId) <= 0)
        return;

    startDragging(juce::var(juce::String(sequencerTargetDragPrefix) + parameterId),
                  event.eventComponent);
}

void DuskAudioProcessorEditor::mouseEnter(const juce::MouseEvent& event)
{
    const auto isWithin = [](juce::Component* component,
                             const juce::Component& owner)
    {
        for (auto* current = component; current != nullptr;
             current = current->getParentComponent())
            if (current == &owner)
                return true;
        return false;
    };
    for (const auto& dial : dials)
        if (isWithin(event.eventComponent, dial->slider)
            || isWithin(event.eventComponent, dial->label))
        {
            information.setText(
                contextHelpText(dial->getHelpTitle(), dial->help),
                juce::dontSendNotification);
            return;
        }
    if (sequencerPanel != nullptr
        && isWithin(event.eventComponent, *sequencerPanel))
        return;
    juce::String title;
    juce::String tooltipText;
    for (auto* component = event.eventComponent;
         component != nullptr && component != &content;
         component = component->getParentComponent())
    {
        if (title.isEmpty())
            title = component->getProperties()[
                contextHelpTitleProperty].toString().trim();
        if (tooltipText.isEmpty())
            if (auto* tooltip = dynamic_cast<juce::TooltipClient*>(component))
                tooltipText = tooltip->getTooltip().trim();
    }
    if (title.isEmpty())
        for (auto* component = event.eventComponent;
             component != nullptr && component != &content;
             component = component->getParentComponent())
        {
            title = component->getName().trim();
            if (title.isNotEmpty())
                break;
        }
    if (title.isEmpty())
        for (auto* component = event.eventComponent;
             component != nullptr && component != &content;
             component = component->getParentComponent())
            if (auto* label = dynamic_cast<juce::Label*>(component))
            {
                title = label->getText().trim();
                if (title.isNotEmpty())
                    break;
            }
    if (tooltipText.isNotEmpty())
        information.setText(
            contextHelpText(title, tooltipText),
            juce::dontSendNotification);
}

DuskAudioProcessorEditor::Dial* DuskAudioProcessorEditor::addDial(
    const char* id, const char* caption, const char* description,
    bool attachToParameter)
{
    auto dial = std::make_unique<Dial>();
    dial->help = description;
    dial->parameterId = attachToParameter ? juce::String(id)
                                          : juce::String();
    dial->targetChoice = dusk::sequencer::targetChoiceForParameter(dial->parameterId);
    dial->slider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag);
    dial->slider.setTextBoxStyle(
        juce::Slider::TextBoxBelow, false, 72, 18);
    dial->slider.setMouseDragSensitivity(80);
    dial->slider.setColour(
        juce::Slider::rotarySliderFillColourId, knobIndicatorColour);
    dial->slider.setColour(
        juce::Slider::textBoxTextColourId, knobValueColour);
    dial->slider.setColour(juce::Slider::textBoxBackgroundColourId,
                           juce::Colours::transparentBlack);
    dial->slider.setColour(juce::Slider::textBoxOutlineColourId,
                           juce::Colours::transparentBlack);
    dial->label.setText(caption, juce::dontSendNotification);
    auto* pointer = dial.get();
    dial->label.parameterIdProvider = [pointer]
    {
        return pointer->parameterId;
    };
    if (attachToParameter)
        dial->slider.getProperties().set("midiLearnId", id);
    dial->label.setTooltip(
        "Drag " + juce::String(caption) + " onto a sequencer target slot");
    dial->label.setJustificationType(juce::Justification::centredTop);
    dial->label.setInterceptsMouseClicks(true, false);
    dial->label.setColour(juce::Label::textColourId, knobLabelColour);
    dial->label.setFont(juce::Font(juce::FontOptions(
        10.5f, juce::Font::bold)));
    content.addAndMakeVisible(dial->slider);
    content.addAndMakeVisible(dial->label);
    if (attachToParameter)
    {
        dial->attachment = std::make_unique<SliderAttachment>(
            processor.parameters, id, dial->slider);
        if (auto* parameter = processor.parameters.getParameter(id))
        {
            dial->slider.configureSmoothTravel(*parameter);
            dial->slider.configureBipolarDetent();
            const double initValue = parameter->convertFrom0to1(
                parameter->getDefaultValue());
            pointer->slider.onInitReset = [pointer, initValue]
            {
                pointer->slider.setValue(
                    initValue, juce::sendNotificationSync);
            };
        }
    }
    if (attachToParameter)
        pointer->slider.onSavedStateReset = [this, pointer]
        {
            return restoreDialFromSavedState(*pointer);
        };
    pointer->slider.onValueChange = [this, pointer]
    {
        information.setText(
            contextHelpText(pointer->getHelpTitle(), pointer->help),
            juce::dontSendNotification);
        int filterIndex = 0;
        if (! applyingFilterModel
            && isFilterModelParameter(pointer->parameterId, filterIndex))
            markFilterModelCustom(filterIndex);
    };
    dials.push_back(std::move(dial));
    return pointer;
}

bool DuskAudioProcessorEditor::restoreDialFromSavedState(Dial& dial)
{
    if (dial.parameterId.isEmpty())
        return false;
    const auto saved = processor.getSavedParameterValue(dial.parameterId);
    if (! saved.has_value())
        return false;
    dial.slider.setValue(*saved, juce::sendNotificationSync);
    information.setText(
        "RESTORED: " + dial.getHelpTitle() + " = "
            + dial.slider.getTextFromValue(dial.slider.getValue())
            + "\nReturned to the value stored in the current saved state.",
        juce::dontSendNotification);
    return true;
}

void DuskAudioProcessorEditor::refreshComponentTheme()
{
    auto& palette = processor.componentPalette();
    if (themeDial != nullptr)
    {
        // Loaded/default themes override the current slider; old themes without
        // a blend leave it unchanged. Do not post an asynchronous slider event.
        themeDial->slider.setValue(palette.themePercent.value_or(themeDial->slider.getValue()),
                                   juce::dontSendNotification);
        palette.themePercent = themeDial->slider.getValue();
        themeDial->slider.repaint();
    }
    lookAndFeel.setThemePalette(palette);
    for (auto& panel : sequencerPanels) if (panel != nullptr) panel->refreshComponentTheme(palette);
    const auto apply = [&](const auto& self,
                           juce::Component& component) -> void
    {
        const auto update = [&](int id)
        {
            if (! component.isColourSpecified(id))
                return;
            const juce::Identifier key(
                "themeFactory_" + juce::String(id));
            auto& properties = component.getProperties();
            if (! properties.contains(key))
                properties.set(key,
                               component.findColour(id).toString());
            const auto base = juce::Colour::fromString(
                properties[key].toString());
            component.setColour(id,
                duskTheme::mapColour(palette, base));
        };
        if (auto* label = dynamic_cast<ParameterDragLabel*>(&component))
            label->refreshThemeColour();
        else if (dynamic_cast<juce::Label*>(&component) != nullptr)
        {
            update(juce::Label::textColourId);
            update(juce::Label::backgroundColourId);
            update(juce::Label::outlineColourId);
        }
        if (dynamic_cast<juce::Slider*>(&component) != nullptr)
        {
            update(juce::Slider::textBoxTextColourId);
            update(juce::Slider::textBoxBackgroundColourId);
            update(juce::Slider::textBoxOutlineColourId);
        }
        else if (dynamic_cast<juce::ComboBox*>(&component) != nullptr)
        {
            update(juce::ComboBox::backgroundColourId);
            update(juce::ComboBox::textColourId);
            update(juce::ComboBox::outlineColourId);
            update(juce::ComboBox::arrowColourId);
        }
        else
        {
            if (dynamic_cast<juce::ToggleButton*>(&component) != nullptr)
                update(juce::ToggleButton::textColourId);
            if (dynamic_cast<juce::ListBox*>(&component) != nullptr)
            {
                update(juce::ListBox::backgroundColourId);
                update(juce::ListBox::outlineColourId);
            }
            else if (dynamic_cast<juce::TreeView*>(&component) != nullptr)
            {
                update(juce::TreeView::backgroundColourId);
                update(juce::TreeView::linesColourId);
            }
            else
                for (int index = 0;
                     index < component.getNumChildComponents(); ++index)
                    self(self, *component.getChildComponent(index));
        }
        component.repaint();
    };
    apply(apply, content);
    repaint();
}

juce::Colour DuskAudioProcessorEditor::colourBarColour() const
{
    return duskTheme::colour(
        processor.componentPalette(), duskTheme::effectTop);
}

juce::Colour DuskAudioProcessorEditor::filterAccent(int filterIndex) const
{
    return filterColourForId(filterIndex, 0);
}

juce::Colour DuskAudioProcessorEditor::panelColour(int filterIndex) const
{
    const float amount = themeDial != nullptr
        ? juce::jlimit(0.0f, 1.0f,
            static_cast<float>(themeDial->slider.getValue() * 0.01))
        : 1.0f;
    return juce::Colour(0xff24292f).interpolatedWith(
        filterAccent(filterIndex), amount);
}

void DuskAudioProcessorEditor::updateContextSensitiveHelp()
{
    repaint();
}

int DuskAudioProcessorEditor::architectureChoiceForFilter(
    int filterIndex) const
{
    const auto* value = processor.parameters.getRawParameterValue(
        filterIndex == 2 ? "filter2Architecture" : "filter1Architecture");
    return dusk::architecture::normaliseChoice(value != nullptr
        ? juce::roundToInt(value->load()) : 0);
}

void DuskAudioProcessorEditor::updateArchitectureContext()
{
    const std::array<int, 2> choices {
        architectureChoiceForFilter(1), architectureChoiceForFilter(2)
    };
    const std::array<juce::Label*, 2> designerTitles {
        &designer1Placeholder, &designer2Placeholder
    };
    for (int index = 0; index < 2; ++index)
    {
        const auto& descriptor = dusk::architecture::descriptorForChoice(
            choices[static_cast<size_t>(index)]);
        designerTitles[static_cast<size_t>(index)]->setText(
            juce::String(descriptor.displayName).toUpperCase(),
            juce::dontSendNotification);
    }
    displayedArchitectureChoices = choices;
}

void DuskAudioProcessorEditor::updateFilterTypeButtons(int filterIndex)
{
    auto& bridge = filterIndex == 2 ? filter2TypeBox : filter1TypeBox;
    auto& buttons = filterIndex == 2 ? filter2TypeButtons
                                     : filter1TypeButtons;
    int selected = bridge.getSelectedId();
    if (selected <= 0)
        if (const auto* value = processor.parameters.getRawParameterValue(
                filterIndex == 2 ? "filter2Type" : "filter1Type"))
            selected = juce::roundToInt(value->load()) + 1;
    selected = juce::jlimit(1, static_cast<int>(buttons.size()), selected);
    for (size_t index = 0; index < buttons.size(); ++index)
    {
        auto& button = buttons[index];
        button.setToggleState(
            selected == static_cast<int>(index) + 1,
            juce::dontSendNotification);
        button.repaint();
    }
}

void DuskAudioProcessorEditor::updateCombModeButtons(int filterIndex)
{
    auto& bridge = filterIndex == 2 ? filter2CombModeBox
                                    : filter1CombModeBox;
    auto& buttons = filterIndex == 2 ? filter2CombModeButtons
                                     : filter1CombModeButtons;
    int selected = bridge.getSelectedId();
    if (selected <= 0)
        if (const auto* value = processor.parameters.getRawParameterValue(
                filterIndex == 2 ? "filter2CombMode" : "filter1CombMode"))
            selected = juce::roundToInt(value->load()) + 1;
    selected = juce::jlimit(1, static_cast<int>(buttons.size()), selected);
    for (size_t index = 0; index < buttons.size(); ++index)
    {
        auto& button = buttons[index];
        button.setToggleState(
            selected == static_cast<int>(index) + 1,
            juce::dontSendNotification);
        button.repaint();
    }
}

void DuskAudioProcessorEditor::updateDistortionPlacementButtons(
    int filterIndex)
{
    auto& bridge = filterIndex == 2 ? filter2DistortionPlacementBox
                                    : filter1DistortionPlacementBox;
    auto& buttons = filterIndex == 2 ? filter2PlacementButtons
                                     : filter1PlacementButtons;
    int selected = bridge.getSelectedId();
    if (selected <= 0)
        if (const auto* value = processor.parameters.getRawParameterValue(
                filterIndex == 2 ? "filter2DistortionPlacement"
                                 : "filter1DistortionPlacement"))
            selected = juce::roundToInt(value->load()) + 1;
    selected = juce::jlimit(1, static_cast<int>(buttons.size()), selected);
    for (size_t index = 0; index < buttons.size(); ++index)
    {
        auto& button = buttons[index];
        button.setToggleState(
            selected == static_cast<int>(index) + 1,
            juce::dontSendNotification);
        button.repaint();
    }
}

bool DuskAudioProcessorEditor::isFilterModelParameter(
    const juce::String& parameterId, int& filterIndex) const
{
    filterIndex = parameterId.startsWith("filter1") ? 1
        : (parameterId.startsWith("filter2") ? 2 : 0);
    if (filterIndex == 0)
        return false;
    const auto suffix = parameterId.substring(7);
    const int architecture = architectureChoiceForFilter(filterIndex);
    if (architecture == static_cast<int>(dusk::architecture::Id::ladder))
    {
        for (const auto* candidate : ladderModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture == static_cast<int>(dusk::architecture::Id::ota))
    {
        for (const auto* candidate : otaModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture == static_cast<int>(dusk::architecture::Id::comb))
    {
        for (const auto* candidate : combModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::formant))
    {
        for (const auto* candidate : formantModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::phaser))
    {
        for (const auto* candidate : phaserModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::modal))
    {
        for (const auto* candidate : modalModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::sallenKey))
    {
        for (const auto* candidate : sallenKeyModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::diodeLadder))
    {
        for (const auto* candidate : diodeLadderModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::steinerParker))
    {
        for (const auto* candidate : steinerModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::vactrolLpg))
    {
        for (const auto* candidate : vactrolModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::korg35))
    {
        for (const auto* candidate : korg35ModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::spectralBank))
    {
        for (const auto* candidate : spectralModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    else
    {
        for (const auto* candidate : cleanModelParameterSuffixes)
            if (suffix == candidate)
                return true;
    }
    return false;
}

void DuskAudioProcessorEditor::markFilterModelCustom(int filterIndex)
{
    if (! filterModelBoxesReady || applyingFilterModel)
        return;
    const auto index = static_cast<size_t>(juce::jlimit(1, 2, filterIndex) - 1);
    selectedFactoryFilterModels[index].clear();
    selectedUserFilterModelFiles[index] = juce::File();
    auto& box = filterIndex == 2 ? filter2ModelBox : filter1ModelBox;
    box.setSelectedId(0, juce::dontSendNotification);
    box.setTextWhenNothingSelected("CUSTOM");
}

void DuskAudioProcessorEditor::refreshFilterModelBoxes()
{
    userFilterModelFiles.clear();
    const auto directory = DuskAudioProcessor::getModelsDirectory();
    directory.createDirectory();
    directory.findChildFiles(userFilterModelFiles, juce::File::findFiles,
                             false, "*" + juce::String(modelFileExtension));
    std::sort(userFilterModelFiles.begin(), userFilterModelFiles.end(),
        [](const juce::File& left, const juce::File& right)
        {
            return left.getFileNameWithoutExtension().compareNatural(
                       right.getFileNameWithoutExtension(), true) < 0;
        });

    filterModelBoxesReady = false;
    for (int filterIndex = 1; filterIndex <= 2; ++filterIndex)
    {
        auto& box = filterIndex == 2 ? filter2ModelBox : filter1ModelBox;
        box.clear(juce::dontSendNotification);
        box.addSectionHeading("FACTORY / CLEAN SVF");
        for (size_t index = 0; index < cleanFactoryModels.size(); ++index)
            box.addItem(cleanFactoryModels[index].name,
                        cleanFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / LADDER");
        for (size_t index = 0; index < ladderFactoryModels.size(); ++index)
            box.addItem(ladderFactoryModels[index].name,
                        ladderFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / OTA");
        for (size_t index = 0; index < otaFactoryModels.size(); ++index)
            box.addItem(otaFactoryModels[index].name,
                        otaFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / COMB");
        for (size_t index = 0; index < combFactoryModels.size(); ++index)
            box.addItem(combFactoryModels[index].name,
                        combFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / FORMANT");
        for (size_t index = 0; index < formantFactoryModels.size(); ++index)
            box.addItem(formantFactoryModels[index].name,
                        formantFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / PHASER");
        for (size_t index = 0; index < phaserFactoryModels.size(); ++index)
            box.addItem(phaserFactoryModels[index].name,
                        phaserFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / MODAL");
        for (size_t index = 0; index < modalFactoryModels.size(); ++index)
            box.addItem(modalFactoryModels[index].name,
                        modalFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / SALLEN-KEY");
        for (size_t index = 0; index < sallenKeyFactoryModels.size(); ++index)
            box.addItem(sallenKeyFactoryModels[index].name,
                        sallenKeyFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / DIODE LADDER");
        for (size_t index = 0; index < diodeLadderFactoryModels.size(); ++index)
            box.addItem(diodeLadderFactoryModels[index].name,
                        diodeLadderFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / STEINER-PARKER");
        for (size_t index = 0; index < steinerFactoryModels.size(); ++index)
            box.addItem(steinerFactoryModels[index].name,
                        steinerFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / VACTROL-LPG");
        for (size_t index = 0; index < vactrolFactoryModels.size(); ++index)
            box.addItem(vactrolFactoryModels[index].name,
                        vactrolFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / KORG-35/MS-20");
        for (size_t index = 0; index < korg35FactoryModels.size(); ++index)
            box.addItem(korg35FactoryModels[index].name,
                        korg35FactoryModelIdBase
                            + static_cast<int>(index) + 1);
        box.addSectionHeading("FACTORY / SPECTRAL BANK");
        for (size_t index = 0; index < spectralFactoryModels.size(); ++index)
            box.addItem(spectralFactoryModels[index].name,
                        spectralFactoryModelIdBase
                            + static_cast<int>(index) + 1);
        if (! userFilterModelFiles.isEmpty())
        {
            box.addSectionHeading("USER");
            for (int index = 0; index < userFilterModelFiles.size(); ++index)
                box.addItem(
                    userFilterModelFiles[index].getFileNameWithoutExtension(),
                    userFilterModelIdBase + index + 1);
        }
        box.setTextWhenNothingSelected("CUSTOM");

        const auto stateIndex = static_cast<size_t>(filterIndex - 1);
        int selectedId = 0;
        const auto selectedUser = selectedUserFilterModelFiles[stateIndex];
        if (selectedUser != juce::File())
            for (int index = 0; index < userFilterModelFiles.size(); ++index)
                if (userFilterModelFiles[index] == selectedUser)
                {
                    selectedId = userFilterModelIdBase + index + 1;
                    break;
                }
        if (selectedId == 0
            && selectedFactoryFilterModels[stateIndex].isNotEmpty())
        {
            for (size_t index = 0; index < cleanFactoryModels.size(); ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == cleanFactoryModels[index].name)
                    selectedId = cleanFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < ladderFactoryModels.size(); ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == ladderFactoryModels[index].name)
                    selectedId = ladderFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < otaFactoryModels.size(); ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == otaFactoryModels[index].name)
                    selectedId = otaFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < combFactoryModels.size(); ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == combFactoryModels[index].name)
                    selectedId = combFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < formantFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == formantFactoryModels[index].name)
                    selectedId = formantFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < phaserFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == phaserFactoryModels[index].name)
                    selectedId = phaserFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < modalFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == modalFactoryModels[index].name)
                    selectedId = modalFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < sallenKeyFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == sallenKeyFactoryModels[index].name)
                    selectedId = sallenKeyFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < diodeLadderFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == diodeLadderFactoryModels[index].name)
                    selectedId = diodeLadderFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < steinerFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == steinerFactoryModels[index].name)
                    selectedId = steinerFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < vactrolFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == vactrolFactoryModels[index].name)
                    selectedId = vactrolFactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < korg35FactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == korg35FactoryModels[index].name)
                    selectedId = korg35FactoryModelIdBase
                        + static_cast<int>(index) + 1;
            for (size_t index = 0; index < spectralFactoryModels.size();
                 ++index)
                if (selectedFactoryFilterModels[stateIndex]
                        == spectralFactoryModels[index].name)
                    selectedId = spectralFactoryModelIdBase
                        + static_cast<int>(index) + 1;
        }
        box.setSelectedId(selectedId, juce::dontSendNotification);
    }
    filterModelBoxesReady = true;
}

void DuskAudioProcessorEditor::applyFactoryFilterModel(
    int filterIndex, int selectedId)
{
    const auto parameterId = [filterIndex](const char* suffix)
    {
        return juce::String("filter") + juce::String(filterIndex) + suffix;
    };
    const auto stateIndex = static_cast<size_t>(filterIndex - 1);
    juce::String modelName;
    const juce::ScopedValueSetter<bool> guard(applyingFilterModel, true);

    const int cleanIndex = selectedId - cleanFactoryModelIdBase - 1;
    const int ladderIndex = selectedId - ladderFactoryModelIdBase - 1;
    const int otaIndex = selectedId - otaFactoryModelIdBase - 1;
    const int combIndex = selectedId - combFactoryModelIdBase - 1;
    const int formantIndex = selectedId - formantFactoryModelIdBase - 1;
    const int phaserIndex = selectedId - phaserFactoryModelIdBase - 1;
    const int modalIndex = selectedId - modalFactoryModelIdBase - 1;
    const int sallenKeyIndex = selectedId - sallenKeyFactoryModelIdBase - 1;
    const int diodeLadderIndex = selectedId
        - diodeLadderFactoryModelIdBase - 1;
    const int steinerIndex = selectedId - steinerFactoryModelIdBase - 1;
    const int vactrolIndex = selectedId - vactrolFactoryModelIdBase - 1;
    const int korg35Index = selectedId - korg35FactoryModelIdBase - 1;
    const int spectralIndex = selectedId - spectralFactoryModelIdBase - 1;
    if (juce::isPositiveAndBelow(
            cleanIndex, static_cast<int>(cleanFactoryModels.size())))
    {
        const auto& model = cleanFactoryModels[static_cast<size_t>(cleanIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::cleanSvf));
        for (size_t index = 0; index < cleanModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(cleanModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 ladderIndex,
                 static_cast<int>(ladderFactoryModels.size())))
    {
        const auto& model = ladderFactoryModels[
            static_cast<size_t>(ladderIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::ladder));
        for (size_t index = 0; index < ladderModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(ladderModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 otaIndex, static_cast<int>(otaFactoryModels.size())))
    {
        const auto& model = otaFactoryModels[static_cast<size_t>(otaIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::ota));
        for (size_t index = 0; index < otaModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(otaModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 combIndex, static_cast<int>(combFactoryModels.size())))
    {
        const auto& model = combFactoryModels[static_cast<size_t>(combIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::comb));
        for (size_t index = 0; index < combModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(combModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 formantIndex,
                 static_cast<int>(formantFactoryModels.size())))
    {
        const auto& model = formantFactoryModels[
            static_cast<size_t>(formantIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::formant));
        for (size_t index = 0; index < formantModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(formantModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 phaserIndex,
                 static_cast<int>(phaserFactoryModels.size())))
    {
        const auto& model = phaserFactoryModels[
            static_cast<size_t>(phaserIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::phaser));
        for (size_t index = 0; index < phaserModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(phaserModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 modalIndex,
                 static_cast<int>(modalFactoryModels.size())))
    {
        const auto& model = modalFactoryModels[
            static_cast<size_t>(modalIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::modal));
        for (size_t index = 0; index < modalModelParameterSuffixes.size();
             ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(modalModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 sallenKeyIndex,
                 static_cast<int>(sallenKeyFactoryModels.size())))
    {
        const auto& model = sallenKeyFactoryModels[
            static_cast<size_t>(sallenKeyIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::sallenKey));
        for (size_t index = 0;
             index < sallenKeyModelParameterSuffixes.size(); ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(sallenKeyModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 diodeLadderIndex,
                 static_cast<int>(diodeLadderFactoryModels.size())))
    {
        const auto& model = diodeLadderFactoryModels[
            static_cast<size_t>(diodeLadderIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::diodeLadder));
        for (size_t index = 0;
             index < diodeLadderModelParameterSuffixes.size(); ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(diodeLadderModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 steinerIndex,
                 static_cast<int>(steinerFactoryModels.size())))
    {
        const auto& model = steinerFactoryModels[
            static_cast<size_t>(steinerIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::steinerParker));
        for (size_t index = 0;
             index < steinerModelParameterSuffixes.size(); ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(steinerModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 vactrolIndex,
                 static_cast<int>(vactrolFactoryModels.size())))
    {
        const auto& model = vactrolFactoryModels[
            static_cast<size_t>(vactrolIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::vactrolLpg));
        for (size_t index = 0;
             index < vactrolModelParameterSuffixes.size(); ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(vactrolModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 korg35Index,
                 static_cast<int>(korg35FactoryModels.size())))
    {
        const auto& model = korg35FactoryModels[
            static_cast<size_t>(korg35Index)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::korg35));
        for (size_t index = 0;
             index < korg35ModelParameterSuffixes.size(); ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(korg35ModelParameterSuffixes[index])),
                model.values[index]);
    }
    else if (juce::isPositiveAndBelow(
                 spectralIndex,
                 static_cast<int>(spectralFactoryModels.size())))
    {
        const auto& model = spectralFactoryModels[
            static_cast<size_t>(spectralIndex)];
        modelName = model.name;
        setParameterActualValue(processor.parameters.getParameter(
            parameterId("Architecture")),
            static_cast<float>(dusk::architecture::Id::spectralBank));
        for (size_t index = 0;
             index < spectralModelParameterSuffixes.size(); ++index)
            setParameterActualValue(processor.parameters.getParameter(
                parameterId(spectralModelParameterSuffixes[index])),
                model.values[index]);
    }
    if (modelName.isEmpty())
        return;

    selectedFactoryFilterModels[stateIndex] = modelName;
    selectedUserFilterModelFiles[stateIndex] = juce::File();
    updateArchitectureContext();
    updatePresetBrowserVisibility();
    information.setText(contextHelpText(
        "Filter " + juce::String(filterIndex) + " Model: " + modelName,
        "Factory Architecture and Designer values were recalled and remain fully editable. Standard FILTER controls were not changed."),
        juce::dontSendNotification);
}

juce::Result DuskAudioProcessorEditor::loadUserFilterModel(
    int filterIndex, const juce::File& modelFile)
{
    if (! modelFile.existsAsFile())
        return juce::Result::fail("The User Model file no longer exists.");
    const auto xml = juce::XmlDocument::parse(modelFile);
    if (xml == nullptr || ! xml->hasTagName("DuskFilterModel")
        || xml->getIntAttribute("version", 0) != 1)
        return juce::Result::fail("This is not a current Dusk User Model.");
    const int architecture = xml->getIntAttribute("architecture", -1);
    if (architecture < 0
        || architecture >= static_cast<int>(
            dusk::architecture::descriptors.size()))
        return juce::Result::fail("The User Model Architecture is invalid.");

    std::vector<std::pair<juce::String, float>> settings;
    const auto appendRequiredSettings = [&settings, &xml](
        const auto& expected)
    {
        for (const auto* requiredSuffix : expected)
        {
            const juce::XmlElement* match = nullptr;
            for (auto* parameterXml
                 : xml->getChildWithTagNameIterator("Parameter"))
                if (parameterXml->getStringAttribute("id").trim()
                    == requiredSuffix)
                {
                    match = parameterXml;
                    break;
                }
            if (match == nullptr || ! match->hasAttribute("value"))
                return false;
            const double value = match->getDoubleAttribute("value");
            if (! std::isfinite(value))
                return false;
            settings.emplace_back(requiredSuffix,
                                  static_cast<float>(value));
        }
        return true;
    };
    bool complete = false;
    if (architecture == static_cast<int>(dusk::architecture::Id::ladder))
        complete = appendRequiredSettings(ladderModelParameterSuffixes);
    else if (architecture == static_cast<int>(dusk::architecture::Id::ota))
        complete = appendRequiredSettings(otaModelParameterSuffixes);
    else if (architecture == static_cast<int>(dusk::architecture::Id::comb))
        complete = appendRequiredSettings(combModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::formant))
        complete = appendRequiredSettings(formantModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::phaser))
        complete = appendRequiredSettings(phaserModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::modal))
        complete = appendRequiredSettings(modalModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::sallenKey))
        complete = appendRequiredSettings(sallenKeyModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::diodeLadder))
        complete = appendRequiredSettings(diodeLadderModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::steinerParker))
        complete = appendRequiredSettings(steinerModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::vactrolLpg))
        complete = appendRequiredSettings(vactrolModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::korg35))
        complete = appendRequiredSettings(korg35ModelParameterSuffixes);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::spectralBank))
        complete = appendRequiredSettings(spectralModelParameterSuffixes);
    else
        complete = appendRequiredSettings(cleanModelParameterSuffixes);
    if (! complete)
        return juce::Result::fail(
            "The User Model is missing required Designer values or contains an invalid value.");

    const auto parameterId = [filterIndex](const juce::String& suffix)
    {
        return juce::String("filter") + juce::String(filterIndex) + suffix;
    };
    const juce::ScopedValueSetter<bool> guard(applyingFilterModel, true);
    setParameterActualValue(processor.parameters.getParameter(
        parameterId("Architecture")), static_cast<float>(architecture));
    for (const auto& [suffix, value] : settings)
        setParameterActualValue(
            processor.parameters.getParameter(parameterId(suffix)), value);
    updateArchitectureContext();
    updatePresetBrowserVisibility();
    return juce::Result::ok();
}

juce::Result DuskAudioProcessorEditor::saveFilterModelToFile(
    int filterIndex, const juce::File& modelFile)
{
    const auto root = DuskAudioProcessor::getModelsDirectory();
    if (modelFile.getParentDirectory() != root)
        return juce::Result::fail(
            "User Models must be saved directly inside the Dusk Models folder.");
    if (! root.isDirectory() && root.createDirectory().failed())
        return juce::Result::fail("The Models folder could not be created.");

    const int architecture = architectureChoiceForFilter(filterIndex);
    auto xml = std::make_unique<juce::XmlElement>("DuskFilterModel");
    xml->setAttribute("version", 1);
    xml->setAttribute("architecture", architecture);
    const auto parameterId = [filterIndex](const char* suffix)
    {
        return juce::String("filter") + juce::String(filterIndex) + suffix;
    };
    const auto addSetting = [this, &xml, &parameterId](const char* suffix)
    {
        auto* parameter = processor.parameters.getParameter(
            parameterId(suffix));
        if (parameter == nullptr)
            return;
        auto* element = xml->createNewChildElement("Parameter");
        element->setAttribute("id", suffix);
        element->setAttribute("value",
            static_cast<double>(parameter->convertFrom0to1(
                parameter->getValue())));
    };
    if (architecture == static_cast<int>(dusk::architecture::Id::ladder))
        for (const auto* suffix : ladderModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture == static_cast<int>(dusk::architecture::Id::ota))
        for (const auto* suffix : otaModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture == static_cast<int>(dusk::architecture::Id::comb))
        for (const auto* suffix : combModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::formant))
        for (const auto* suffix : formantModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::phaser))
        for (const auto* suffix : phaserModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::modal))
        for (const auto* suffix : modalModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::sallenKey))
        for (const auto* suffix : sallenKeyModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::diodeLadder))
        for (const auto* suffix : diodeLadderModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::steinerParker))
        for (const auto* suffix : steinerModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::vactrolLpg))
        for (const auto* suffix : vactrolModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::korg35))
        for (const auto* suffix : korg35ModelParameterSuffixes)
            addSetting(suffix);
    else if (architecture
             == static_cast<int>(dusk::architecture::Id::spectralBank))
        for (const auto* suffix : spectralModelParameterSuffixes)
            addSetting(suffix);
    else
        for (const auto* suffix : cleanModelParameterSuffixes)
            addSetting(suffix);

    const juce::TemporaryFile temporaryFile(modelFile);
    if (! temporaryFile.getFile().replaceWithText(xml->toString())
        || ! temporaryFile.overwriteTargetFileWithTemporary())
        return juce::Result::fail("The User Model could not be written safely.");
    return juce::Result::ok();
}

void DuskAudioProcessorEditor::showSaveFilterModelAs(int filterIndex)
{
    if (modelChooserActive)
        return;
    modelChooserActive = true;
    const auto root = DuskAudioProcessor::getModelsDirectory();
    root.createDirectory();
    filterModelFileChooser = std::make_unique<juce::FileChooser>(
        "Save Filter " + juce::String(filterIndex) + " User Model",
        root.getChildFile("Custom Model" + juce::String(modelFileExtension)),
        "*" + juce::String(modelFileExtension));
    const juce::Component::SafePointer<DuskAudioProcessorEditor> safeThis(this);
    filterModelFileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode
            | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting,
        [safeThis, filterIndex](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;
            auto file = chooser.getResult();
            if (file != juce::File())
            {
                if (! file.hasFileExtension(modelFileExtension))
                    file = file.withFileExtension(modelFileExtension);
                const auto result = safeThis->saveFilterModelToFile(
                    filterIndex, file);
                if (result.wasOk())
                {
                    const auto index = static_cast<size_t>(filterIndex - 1);
                    const auto otherIndex = static_cast<size_t>(2 - filterIndex);
                    if (safeThis->selectedUserFilterModelFiles[otherIndex]
                        == file)
                    {
                        safeThis->selectedUserFilterModelFiles[otherIndex]
                            = juce::File();
                        safeThis->selectedFactoryFilterModels[otherIndex]
                            .clear();
                    }
                    safeThis->selectedUserFilterModelFiles[index] = file;
                    safeThis->selectedFactoryFilterModels[index].clear();
                    safeThis->refreshFilterModelBoxes();
                    safeThis->information.setText(contextHelpText(
                        "Filter " + juce::String(filterIndex)
                            + " User Model Saved",
                        file.getFileNameWithoutExtension()
                            + " now recalls this Architecture and its Designer values for either filter."),
                        juce::dontSendNotification);
                }
                else
                    safeThis->information.setText(contextHelpText(
                        "User Model Save Failed", result.getErrorMessage()),
                        juce::dontSendNotification);
            }
            safeThis->modelChooserActive = false;
            safeThis->filterModelFileChooser.reset();
        });
}

void DuskAudioProcessorEditor::showFilterModelMenu(int filterIndex)
{
    juce::PopupMenu menu;
    menu.setLookAndFeel(&lookAndFeel);
    menu.addItem(1, "Save Current as User Model...");
    menu.addItem(2, "Refresh User Models");
    menu.addItem(3, "Open Models Folder");
    auto* target = filterIndex == 2 ? &filter2ModelMenuButton
                                    : &filter1ModelMenuButton;
    const juce::Component::SafePointer<DuskAudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(
        juce::PopupMenu::Options()
            .withTargetComponent(target)
            .withMinimumWidth(210)
            .withStandardItemHeight(22),
        [safeThis, filterIndex](int result)
        {
            if (safeThis == nullptr || result == 0)
                return;
            if (result == 1)
                safeThis->showSaveFilterModelAs(filterIndex);
            else if (result == 2)
            {
                safeThis->refreshFilterModelBoxes();
                safeThis->information.setText(contextHelpText(
                    "User Models", "The shared User Model list was refreshed."),
                    juce::dontSendNotification);
            }
            else if (result == 3)
            {
                const auto directory = DuskAudioProcessor::getModelsDirectory();
                directory.createDirectory();
                if (! directory.startAsProcess())
                    safeThis->information.setText(contextHelpText(
                        "Models Folder", "The Models folder could not be opened."),
                        juce::dontSendNotification);
            }
        });
}

void DuskAudioProcessorEditor::handleFilterModelSelection(int filterIndex)
{
    if (! filterModelBoxesReady || applyingFilterModel)
        return;
    auto& box = filterIndex == 2 ? filter2ModelBox : filter1ModelBox;
    const int selectedId = box.getSelectedId();
    if ((selectedId > cleanFactoryModelIdBase
         && selectedId <= cleanFactoryModelIdBase
            + static_cast<int>(cleanFactoryModels.size()))
        || (selectedId > ladderFactoryModelIdBase
            && selectedId <= ladderFactoryModelIdBase
                + static_cast<int>(ladderFactoryModels.size()))
        || (selectedId > otaFactoryModelIdBase
            && selectedId <= otaFactoryModelIdBase
                + static_cast<int>(otaFactoryModels.size()))
        || (selectedId > combFactoryModelIdBase
            && selectedId <= combFactoryModelIdBase
                + static_cast<int>(combFactoryModels.size()))
        || (selectedId > formantFactoryModelIdBase
            && selectedId <= formantFactoryModelIdBase
                + static_cast<int>(formantFactoryModels.size()))
        || (selectedId > phaserFactoryModelIdBase
            && selectedId <= phaserFactoryModelIdBase
                + static_cast<int>(phaserFactoryModels.size()))
        || (selectedId > modalFactoryModelIdBase
            && selectedId <= modalFactoryModelIdBase
                + static_cast<int>(modalFactoryModels.size()))
        || (selectedId > sallenKeyFactoryModelIdBase
            && selectedId <= sallenKeyFactoryModelIdBase
                + static_cast<int>(sallenKeyFactoryModels.size()))
        || (selectedId > diodeLadderFactoryModelIdBase
            && selectedId <= diodeLadderFactoryModelIdBase
                + static_cast<int>(diodeLadderFactoryModels.size()))
        || (selectedId > steinerFactoryModelIdBase
            && selectedId <= steinerFactoryModelIdBase
                + static_cast<int>(steinerFactoryModels.size()))
        || (selectedId > vactrolFactoryModelIdBase
            && selectedId <= vactrolFactoryModelIdBase
                + static_cast<int>(vactrolFactoryModels.size()))
        || (selectedId > korg35FactoryModelIdBase
            && selectedId <= korg35FactoryModelIdBase
                + static_cast<int>(korg35FactoryModels.size()))
        || (selectedId > spectralFactoryModelIdBase
            && selectedId <= spectralFactoryModelIdBase
                + static_cast<int>(spectralFactoryModels.size())))
    {
        applyFactoryFilterModel(filterIndex, selectedId);
        return;
    }

    const int userIndex = selectedId - userFilterModelIdBase - 1;
    if (! juce::isPositiveAndBelow(userIndex, userFilterModelFiles.size()))
        return;
    const auto file = userFilterModelFiles[userIndex];
    const auto result = loadUserFilterModel(filterIndex, file);
    if (result.failed())
    {
        markFilterModelCustom(filterIndex);
        information.setText(contextHelpText(
            "User Model Load Failed", result.getErrorMessage()),
            juce::dontSendNotification);
        return;
    }
    const auto stateIndex = static_cast<size_t>(filterIndex - 1);
    selectedUserFilterModelFiles[stateIndex] = file;
    selectedFactoryFilterModels[stateIndex].clear();
    information.setText(contextHelpText(
        "Filter " + juce::String(filterIndex) + " User Model: "
            + file.getFileNameWithoutExtension(),
        "Architecture and Designer values were recalled and remain editable; standard FILTER controls were not changed."),
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::setMainView(MainView view)
{
    mainView = view;
    filterViewButton.setToggleState(mainView == MainView::filter,
                                    juce::dontSendNotification);
    designerViewButton.setToggleState(mainView == MainView::designer,
                                      juce::dontSendNotification);
    updateArchitectureContext();
    updatePresetBrowserVisibility();
    if (mainView == MainView::designer)
        information.setText(
            "DESIGNER | Each side follows its filter's selected DSP architecture.\nClean SVF, Ladder, OTA, Comb, Formant, Phaser, Modal Resonator, Sallen-Key, Diode Ladder, Steiner-Parker, Vactrol/LPG, Korg-35/MS-20 and Spectral Bank expose only their own controls.",
            juce::dontSendNotification);
    else
        information.setText(
            "FILTER VIEW | Standard architectures use nine Types; LO SHELF, HI SHELF, BELL and TILT replace Slope with Gain.\nThe graph shows F1, F2 and the routing-aware combined small-signal response.",
            juce::dontSendNotification);
    saveInterfaceSettings();
}

juce::Rectangle<float> DuskAudioProcessorEditor::renderedLogoBounds() const
{
    if (logoDrawable == nullptr)
        return {};
    return juce::RectanglePlacement(
        juce::RectanglePlacement::xLeft
            | juce::RectanglePlacement::yMid
            | juce::RectanglePlacement::onlyReduceInSize)
        .appliedTo(logoDrawable->getDrawableBounds(),
                   juce::Rectangle<float>(22.0f, 5.0f, 280.0f, 43.0f));
}

void DuskAudioProcessorEditor::showLogoZoomMenu()
{
    if (zoomMenuOpen)
    {
        // The completion callback clears this after either a selection or
        // the focus-loss dismissal caused by toggling the logo again.
        juce::PopupMenu::dismissAllActiveMenus();
        return;
    }
    zoomMenuOpen = true;
    const int currentPercent = juce::jlimit(
        75, 300, juce::roundToInt(
            100.0f * static_cast<float>(getWidth())
                / static_cast<float>(designWidth)));
    constexpr std::array<int, 10> zoomChoices
        { 75, 100, 125, 150, 175, 200, 225, 250, 275, 300 };
    juce::PopupMenu menu;
    menu.setLookAndFeel(&lookAndFeel);
    menu.addSectionHeader("GUI Zoom: " + juce::String(currentPercent) + "%");
    for (const int percent : zoomChoices)
    {
        menu.addItem(percent, juce::String(percent) + "%", true,
                     currentPercent == percent);
    }
    menu.addSeparator();
    menu.addItem(1001, "Set as Default");
    juce::Component::SafePointer<DuskAudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(
        juce::PopupMenu::Options()
            .withTargetComponent(&logoMenuButton)
            .withTargetScreenArea(logoMenuButton.getScreenBounds())
            .withPreferredPopupDirection(
                juce::PopupMenu::Options::PopupDirection::downwards)
            .withMinimumWidth(75)
            .withMaximumNumColumns(1)
            .withStandardItemHeight(19),
        [safeThis](int result)
        {
            if (safeThis == nullptr)
                return;
            safeThis->zoomMenuOpen = false;
            if (result >= 75 && result <= 300)
                safeThis->setZoomPercent(result);
            else if (result == 1001)
                safeThis->saveInterfaceSettings(true);
        });
}

void DuskAudioProcessorEditor::setZoomPercent(int requestedPercent)
{
    processor.setEditorZoomPercent(requestedPercent);
    const int percent = processor.getEditorZoomPercent();
    const float scale = static_cast<float>(percent) * 0.01f;
    if (componentThemeEditor != nullptr)
        componentThemeEditor->setZoomScale(scale);
    setSize(juce::roundToInt(static_cast<float>(designWidth) * scale),
            juce::roundToInt(static_cast<float>(activeDesignHeight()) * scale));
    observedEditorWidth = getWidth();
    stableSettingsTicks = 0;
    settingsDirty = false;
    resized();
    information.setText(
        "GUI ZOOM | " + juce::String(percent) + "%\n"
            + juce::String(getWidth()) + " x "
            + juce::String(getHeight()) + " px",
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::setPresetBrowserOpen(bool shouldOpen)
{
    if (shouldOpen && midiLearnOpen)
        setMidiLearnOpen(false);
    presetBrowserOpen = shouldOpen;
    presetBrowserButton.setToggleState(shouldOpen,
                                       juce::dontSendNotification);
    if (shouldOpen)
    {
        const auto root = DuskAudioProcessor::getPresetsDirectory();
        root.createDirectory();
        if (! selectedPresetFolder.isDirectory()
            || (selectedPresetFolder != root
                && ! selectedPresetFolder.isAChildOf(root)))
            selectedPresetFolder = root;
        rebuildPresetFolderTree();
        information.setText(
            "PRESET BROWSER | Choose a folder, then click a preset to load it.\nSAVE overwrites the current preset; SAVE AS creates a new preset or copy.",
            juce::dontSendNotification);
    }
    updatePresetBrowserVisibility();
}

void DuskAudioProcessorEditor::setMidiLearnOpen(bool shouldOpen)
{
    if (midiLearnOverlay == nullptr)
        return;
    midiLearnOpen = shouldOpen;
    midiLearnButton.setToggleState(shouldOpen, juce::dontSendNotification);
    midiLearnOverlay->setVisible(shouldOpen);
    if (shouldOpen)
    {
        midiLearnOverlay->setBounds(content.getLocalBounds());
        midiLearnOverlay->toFront(false);
        midiLearnButton.toFront(false);
        midiLearnOverlay->refresh();
        information.setText(
            "MIDI LEARN | Click a highlighted control, then move a MIDI CC controller. Right-click to clear.",
            juce::dontSendNotification);
    }
    else
        processor.cancelMidiLearn();
}

void DuskAudioProcessorEditor::updatePresetBrowserVisibility()
{
    const bool showFilterControls = ! presetBrowserOpen
                                 && mainView == MainView::filter;
    const bool showDesignerControls = ! presetBrowserOpen
                                   && mainView == MainView::designer;
    const bool filter1UsesCleanSvf = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::cleanSvf);
    const bool filter2UsesCleanSvf = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::cleanSvf);
    const bool filter1UsesLadder = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::ladder);
    const bool filter2UsesLadder = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::ladder);
    const bool filter1UsesOta = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::ota);
    const bool filter2UsesOta = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::ota);
    const bool filter1UsesComb = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::comb);
    const bool filter2UsesComb = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::comb);
    const bool filter1UsesFormant = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::formant);
    const bool filter2UsesFormant = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::formant);
    const bool filter1UsesPhaser = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::phaser);
    const bool filter2UsesPhaser = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::phaser);
    const bool filter1UsesModal = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::modal);
    const bool filter2UsesModal = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::modal);
    const bool filter1UsesSallenKey = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::sallenKey);
    const bool filter2UsesSallenKey = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::sallenKey);
    const bool filter1UsesDiodeLadder = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::diodeLadder);
    const bool filter2UsesDiodeLadder = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::diodeLadder);
    const bool filter1UsesSteiner = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::steinerParker);
    const bool filter2UsesSteiner = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::steinerParker);
    const bool filter1UsesVactrol = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::vactrolLpg);
    const bool filter2UsesVactrol = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::vactrolLpg);
    const bool filter1UsesKorg35 = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::korg35);
    const bool filter2UsesKorg35 = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::korg35);
    const bool filter1UsesSpectral = architectureChoiceForFilter(1)
        == static_cast<int>(dusk::architecture::Id::spectralBank);
    const bool filter2UsesSpectral = architectureChoiceForFilter(2)
        == static_cast<int>(dusk::architecture::Id::spectralBank);
    const auto typeUsesGain = [this](int filterIndex)
    {
        const auto* value = processor.parameters.getRawParameterValue(
            filterIndex == 2 ? "filter2Type" : "filter1Type");
        return value != nullptr && juce::roundToInt(value->load()) >= 5;
    };
    const bool filter1TypeUsesGain = typeUsesGain(1);
    const bool filter2TypeUsesGain = typeUsesGain(2);
    for (const auto& dial : dials)
    {
        bool visible = false;
        if (dial.get() == browserMixDial)
            visible = presetBrowserOpen;
        else if (! presetBrowserOpen)
            visible = dial.get() == themeDial
                || dial.get() == mixDial
                || dial.get() == outputDial
                || (showFilterControls
                    && (dial.get() == filter1DriveDial
                        || dial.get() == filter2DriveDial
                        || (! filter1UsesComb && ! filter1UsesFormant
                            && ! filter1UsesPhaser && ! filter1UsesModal
                            && ! filter1UsesSpectral
                            && (dial.get() == filter1CutoffDial
                                || dial.get() == filter1ResonanceDial
                                || (! filter1TypeUsesGain
                                    && dial.get() == filter1SlopeDial)
                                || (filter1TypeUsesGain
                                    && dial.get() == filter1GainDial)))
                        || (! filter2UsesComb && ! filter2UsesFormant
                            && ! filter2UsesPhaser && ! filter2UsesModal
                            && ! filter2UsesSpectral
                            && (dial.get() == filter2CutoffDial
                                || dial.get() == filter2ResonanceDial
                                || (! filter2TypeUsesGain
                                    && dial.get() == filter2SlopeDial)
                                || (filter2TypeUsesGain
                                    && dial.get() == filter2GainDial)))
                        || (filter1UsesComb
                            && (dial.get() == filter1CombFrequencyDial
                                || dial.get() == filter1CombFeedbackDial
                                || dial.get() == filter1CombDampingDial))
                        || (filter2UsesComb
                            && (dial.get() == filter2CombFrequencyDial
                                || dial.get() == filter2CombFeedbackDial
                                || dial.get() == filter2CombDampingDial))
                        || (filter1UsesFormant
                            && (dial.get() == filter1FormantVowelDial
                                || dial.get() == filter1FormantShiftDial
                                || dial.get() == filter1FormantFocusDial))
                        || (filter2UsesFormant
                            && (dial.get() == filter2FormantVowelDial
                                || dial.get() == filter2FormantShiftDial
                                || dial.get() == filter2FormantFocusDial))
                        || (filter1UsesPhaser
                            && (dial.get() == filter1PhaserFrequencyDial
                                || dial.get() == filter1PhaserFeedbackDial
                                || dial.get() == filter1PhaserDepthDial))
                        || (filter2UsesPhaser
                            && (dial.get() == filter2PhaserFrequencyDial
                                || dial.get() == filter2PhaserFeedbackDial
                                || dial.get() == filter2PhaserDepthDial))
                        || (filter1UsesModal
                            && (dial.get() == filter1ModalFrequencyDial
                                || dial.get() == filter1ModalDecayDial
                                || dial.get() == filter1ModalBodyDial))
                        || (filter2UsesModal
                            && (dial.get() == filter2ModalFrequencyDial
                                || dial.get() == filter2ModalDecayDial
                                || dial.get() == filter2ModalBodyDial))
                        || (filter1UsesSpectral
                            && (dial.get() == filter1SpectralCentreDial
                                || dial.get() == filter1SpectralSpanDial
                                || dial.get() == filter1SpectralDepthDial))
                        || (filter2UsesSpectral
                            && (dial.get() == filter2SpectralCentreDial
                                || dial.get() == filter2SpectralSpanDial
                                || dial.get() == filter2SpectralDepthDial))))
                || (showDesignerControls
                    && ((filter1UsesCleanSvf
                            && (dial.get() == filter1ResonanceShapeDial
                                || dial.get() == filter1ResonanceLimitDial
                                || dial.get() == filter1BassLossDial
                                || dial.get() == filter1CoreSaturationDial
                                || dial.get() == filter1SaturationAsymmetryDial
                                || dial.get() == filter1PoleSpreadDial
                                || dial.get() == filter1FeedbackDial
                                || dial.get() == filter1FeedbackLimitDial))
                        || (filter2UsesCleanSvf
                            && (dial.get() == filter2ResonanceShapeDial
                                || dial.get() == filter2ResonanceLimitDial
                                || dial.get() == filter2BassLossDial
                                || dial.get() == filter2CoreSaturationDial
                                || dial.get() == filter2SaturationAsymmetryDial
                                || dial.get() == filter2PoleSpreadDial
                                || dial.get() == filter2FeedbackDial
                                || dial.get() == filter2FeedbackLimitDial))
                        || (filter1UsesLadder
                            && (dial.get()
                                    == filter1LadderStageSaturationDial
                                || dial.get()
                                    == filter1LadderFeedbackSaturationDial
                                || dial.get()
                                    == filter1LadderResonanceCompensationDial))
                        || (filter2UsesLadder
                            && (dial.get()
                                    == filter2LadderStageSaturationDial
                                || dial.get()
                                    == filter2LadderFeedbackSaturationDial
                                || dial.get()
                                    == filter2LadderResonanceCompensationDial))
                        || (filter1UsesOta
                            && (dial.get() == filter1OtaCellDriveDial
                                || dial.get()
                                    == filter1OtaFeedbackDampingDial
                                || dial.get()
                                    == filter1OtaResonanceCompensationDial))
                        || (filter2UsesOta
                            && (dial.get() == filter2OtaCellDriveDial
                                || dial.get()
                                    == filter2OtaFeedbackDampingDial
                                || dial.get()
                                    == filter2OtaResonanceCompensationDial))
                        || (filter1UsesComb
                            && (dial.get() == filter1CombFineTuneDial
                                || dial.get() == filter1CombPolarityDial
                                || dial.get() == filter1CombStereoSpreadDial
                                || dial.get() == filter1CombDispersionDial
                                || dial.get() == filter1CombLoopSaturationDial
                                || dial.get() == filter1CombFeedbackLimitDial))
                        || (filter2UsesComb
                            && (dial.get() == filter2CombFineTuneDial
                                || dial.get() == filter2CombPolarityDial
                                || dial.get() == filter2CombStereoSpreadDial
                                || dial.get() == filter2CombDispersionDial
                                || dial.get() == filter2CombLoopSaturationDial
                                || dial.get() == filter2CombFeedbackLimitDial))
                        || (filter1UsesFormant
                            && (dial.get() == filter1FormantOneLevelDial
                                || dial.get() == filter1FormantTwoLevelDial
                                || dial.get() == filter1FormantThreeLevelDial
                                || dial.get() == filter1FormantBandwidthDial
                                || dial.get() == filter1FormantSpreadDial
                                || dial.get() == filter1FormantTiltDial))
                        || (filter2UsesFormant
                            && (dial.get() == filter2FormantOneLevelDial
                                || dial.get() == filter2FormantTwoLevelDial
                                || dial.get() == filter2FormantThreeLevelDial
                                || dial.get() == filter2FormantBandwidthDial
                                || dial.get() == filter2FormantSpreadDial
                                || dial.get() == filter2FormantTiltDial))
                        || (filter1UsesPhaser
                            && (dial.get() == filter1PhaserStagesDial
                                || dial.get() == filter1PhaserSpreadDial
                                || dial.get() == filter1PhaserSkewDial
                                || dial.get() == filter1PhaserDampingDial
                                || dial.get()
                                    == filter1PhaserStageSaturationDial
                                || dial.get() == filter1PhaserStereoDial))
                        || (filter2UsesPhaser
                            && (dial.get() == filter2PhaserStagesDial
                                || dial.get() == filter2PhaserSpreadDial
                                || dial.get() == filter2PhaserSkewDial
                                || dial.get() == filter2PhaserDampingDial
                                || dial.get()
                                    == filter2PhaserStageSaturationDial
                                || dial.get() == filter2PhaserStereoDial))
                        || (filter1UsesModal
                            && (dial.get() == filter1ModalModesDial
                                || dial.get() == filter1ModalRatioDial
                                || dial.get()
                                    == filter1ModalInharmonicityDial
                                || dial.get() == filter1ModalDecayTiltDial
                                || dial.get() == filter1ModalDampingDial
                                || dial.get() == filter1ModalExcitationDial))
                        || (filter2UsesModal
                            && (dial.get() == filter2ModalModesDial
                                || dial.get() == filter2ModalRatioDial
                                || dial.get()
                                    == filter2ModalInharmonicityDial
                                || dial.get() == filter2ModalDecayTiltDial
                                || dial.get() == filter2ModalDampingDial
                                || dial.get() == filter2ModalExcitationDial))
                        || (filter1UsesSallenKey
                            && (dial.get() == filter1SallenKeyQCurveDial
                                || dial.get()
                                    == filter1SallenKeyCellGainDial
                                || dial.get()
                                    == filter1SallenKeyStageCouplingDial
                                || dial.get()
                                    == filter1SallenKeyComponentVariationDial
                                || dial.get()
                                    == filter1SallenKeyOpAmpSaturationDial
                                || dial.get()
                                    == filter1SallenKeyHighFrequencyDampingDial))
                        || (filter2UsesSallenKey
                            && (dial.get() == filter2SallenKeyQCurveDial
                                || dial.get()
                                    == filter2SallenKeyCellGainDial
                                || dial.get()
                                    == filter2SallenKeyStageCouplingDial
                                || dial.get()
                                    == filter2SallenKeyComponentVariationDial
                                || dial.get()
                                    == filter2SallenKeyOpAmpSaturationDial
                                || dial.get()
                                    == filter2SallenKeyHighFrequencyDampingDial))
                        || (filter1UsesDiodeLadder
                            && (dial.get()
                                    == filter1DiodeLadderSaturationDial
                                || dial.get()
                                    == filter1DiodeLadderFeedbackClipDial
                                || dial.get() == filter1DiodeLadderBiasDial
                                || dial.get()
                                    == filter1DiodeLadderStageTiltDial
                                || dial.get()
                                    == filter1DiodeLadderResonanceLossDial
                                || dial.get()
                                    == filter1DiodeLadderResonanceCompensationDial))
                        || (filter2UsesDiodeLadder
                            && (dial.get()
                                    == filter2DiodeLadderSaturationDial
                                || dial.get()
                                    == filter2DiodeLadderFeedbackClipDial
                                || dial.get() == filter2DiodeLadderBiasDial
                                || dial.get()
                                    == filter2DiodeLadderStageTiltDial
                                || dial.get()
                                    == filter2DiodeLadderResonanceLossDial
                                || dial.get()
                                    == filter2DiodeLadderResonanceCompensationDial))
                        || (filter1UsesSteiner
                            && (dial.get() == filter1SteinerDiodeDriveDial
                                || dial.get()
                                    == filter1SteinerFeedbackClipDial
                                || dial.get() == filter1SteinerBiasDial
                                || dial.get()
                                    == filter1SteinerPoleSpreadDial
                                || dial.get()
                                    == filter1SteinerResonanceCurveDial
                                || dial.get()
                                    == filter1SteinerResonanceCompensationDial))
                        || (filter2UsesSteiner
                            && (dial.get() == filter2SteinerDiodeDriveDial
                                || dial.get()
                                    == filter2SteinerFeedbackClipDial
                                || dial.get() == filter2SteinerBiasDial
                                || dial.get()
                                    == filter2SteinerPoleSpreadDial
                                || dial.get()
                                    == filter2SteinerResonanceCurveDial
                                || dial.get()
                                    == filter2SteinerResonanceCompensationDial))
                        || (filter1UsesVactrol
                            && (dial.get() == filter1VactrolRiseDial
                                || dial.get() == filter1VactrolFallDial
                                || dial.get() == filter1VactrolMemoryDial
                                || dial.get()
                                    == filter1VactrolLevelCouplingDial
                                || dial.get() == filter1VactrolWarmthDial
                                || dial.get() == filter1VactrolBleedDial))
                        || (filter2UsesVactrol
                            && (dial.get() == filter2VactrolRiseDial
                                || dial.get() == filter2VactrolFallDial
                                || dial.get() == filter2VactrolMemoryDial
                                || dial.get()
                                    == filter2VactrolLevelCouplingDial
                                || dial.get() == filter2VactrolWarmthDial
                                || dial.get() == filter2VactrolBleedDial))
                        || (filter1UsesKorg35
                            && (dial.get() == filter1Korg35ChipDriveDial
                                || dial.get()
                                    == filter1Korg35FeedbackClipDial
                                || dial.get() == filter1Korg35BiasDial
                                || dial.get()
                                    == filter1Korg35FeedbackToneDial
                                || dial.get() == filter1Korg35BassLossDial
                                || dial.get()
                                    == filter1Korg35ResonanceCompensationDial))
                        || (filter2UsesKorg35
                            && (dial.get() == filter2Korg35ChipDriveDial
                                || dial.get()
                                    == filter2Korg35FeedbackClipDial
                                || dial.get() == filter2Korg35BiasDial
                                || dial.get()
                                    == filter2Korg35FeedbackToneDial
                                || dial.get() == filter2Korg35BassLossDial
                                || dial.get()
                                    == filter2Korg35ResonanceCompensationDial))
                        || (filter1UsesSpectral
                            && (dial.get() == filter1SpectralBandsDial
                                || dial.get() == filter1SpectralWidthDial
                                || dial.get() == filter1SpectralPatternDial
                                || dial.get() == filter1SpectralShiftDial
                                || dial.get() == filter1SpectralContrastDial
                                || dial.get() == filter1SpectralTiltDial))
                        || (filter2UsesSpectral
                            && (dial.get() == filter2SpectralBandsDial
                                || dial.get() == filter2SpectralWidthDial
                                || dial.get() == filter2SpectralPatternDial
                                || dial.get() == filter2SpectralShiftDial
                                || dial.get() == filter2SpectralContrastDial
                                || dial.get() == filter2SpectralTiltDial))));
        dial->slider.setVisible(visible);
        dial->label.setVisible(visible);
    }

    for (auto* component : std::array<juce::Component*, 16>
         { &filter1ArchitectureBox, &filter2ArchitectureBox,
           &filter1ArchitectureLabel, &filter2ArchitectureLabel,
           &filter1TypeLabel, &filter2TypeLabel,
           &filter1CombModeBox, &filter2CombModeBox,
           &filter1CombModeLabel, &filter2CombModeLabel,
           &filter1DistortionTypeBox, &filter2DistortionTypeBox,
           &filter1DistortionTypeLabel, &filter2DistortionTypeLabel,
           &filter1DistortionPlacementLabel,
           &filter2DistortionPlacementLabel })
        component->setVisible(showFilterControls);
    filter1TypeBox.setVisible(false);
    filter2TypeBox.setVisible(false);
    filter1DistortionPlacementBox.setVisible(false);
    filter2DistortionPlacementBox.setVisible(false);
    const bool showFilter1Types = showFilterControls
        && ! filter1UsesComb && ! filter1UsesFormant && ! filter1UsesPhaser
        && ! filter1UsesModal && ! filter1UsesSpectral;
    const bool showFilter2Types = showFilterControls
        && ! filter2UsesComb && ! filter2UsesFormant && ! filter2UsesPhaser
        && ! filter2UsesModal && ! filter2UsesSpectral;
    filter1TypeLabel.setVisible(showFilter1Types);
    filter2TypeLabel.setVisible(showFilter2Types);
    for (auto& button : filter1TypeButtons)
        button.setVisible(showFilter1Types);
    for (auto& button : filter2TypeButtons)
        button.setVisible(showFilter2Types);
    for (auto& button : filter1PlacementButtons)
        button.setVisible(showFilterControls);
    for (auto& button : filter2PlacementButtons)
        button.setVisible(showFilterControls);
    filter1CombModeBox.setVisible(false);
    filter1CombModeLabel.setVisible(showFilterControls && filter1UsesComb);
    filter2CombModeBox.setVisible(false);
    filter2CombModeLabel.setVisible(showFilterControls && filter2UsesComb);
    for (auto& button : filter1CombModeButtons)
        button.setVisible(showFilterControls && filter1UsesComb);
    for (auto& button : filter2CombModeButtons)
        button.setVisible(showFilterControls && filter2UsesComb);
    responseDisplay.setVisible(! presetBrowserOpen);
    filter1PowerButton.setVisible(! presetBrowserOpen);
    filter2PowerButton.setVisible(! presetBrowserOpen);
    designer1Placeholder.setVisible(showDesignerControls);
    designer2Placeholder.setVisible(showDesignerControls);
    for (auto* component : std::array<juce::Component*, 6>
         { &filter1ModelBox, &filter2ModelBox,
           &filter1ModelLabel, &filter2ModelLabel,
           &filter1ModelMenuButton, &filter2ModelMenuButton })
        component->setVisible(showDesignerControls);
    routingBox.setVisible(true);
    routingLabel.setVisible(true);
    information.setVisible(! presetBrowserOpen);
    midiLearnButton.setVisible(! presetBrowserOpen);
    randomButton.setVisible(! presetBrowserOpen);
    mixLockButton.setVisible(! presetBrowserOpen);
    presetFolderLabel.setVisible(presetBrowserOpen);
    presetListLabel.setVisible(presetBrowserOpen);
    presetFolderTree.setVisible(presetBrowserOpen);
    presetList.setVisible(presetBrowserOpen);
    presetSaveButton.setVisible(presetBrowserOpen);
    presetSaveAsButton.setVisible(presetBrowserOpen);
    presetOpenFolderButton.setVisible(presetBrowserOpen);
    resized();
    repaint();
}

void DuskAudioProcessorEditor::updateFilterControlEnablement()
{
    const auto isEnabled = [this](const char* parameterId)
    {
        const auto* value = processor.parameters.getRawParameterValue(
            parameterId);
        return value == nullptr || value->load() >= 0.5f;
    };
    const std::array<bool, 2> enabled {
        isEnabled("filter1Enabled"), isEnabled("filter2Enabled")
    };
    const std::array<int, 2> enabledState {
        enabled[0] ? 1 : 0, enabled[1] ? 1 : 0
    };
    if (enabledState == displayedFilterEnabled)
        return;
    displayedFilterEnabled = enabledState;

    for (const auto& dial : dials)
    {
        int filterIndex = -1;
        if (dial->parameterId.startsWith("filter1"))
            filterIndex = 0;
        else if (dial->parameterId.startsWith("filter2"))
            filterIndex = 1;
        if (filterIndex < 0)
            continue;

        const bool filterIsActive = enabled[static_cast<size_t>(filterIndex)];
        dial->slider.setEnabled(true);
        dial->label.setEnabled(true);
        dial->slider.setAlpha(filterIsActive ? 1.0f : 0.48f);
        dial->label.setAlpha(filterIsActive ? 1.0f : 0.48f);
    }

    const std::array<juce::Component*, 14> filter1Controls {
        &filter1ArchitectureBox, &filter1ArchitectureLabel,
        &filter1TypeBox, &filter1TypeLabel,
        &filter1CombModeBox, &filter1CombModeLabel,
        &filter1DistortionTypeBox, &filter1DistortionTypeLabel,
        &filter1DistortionPlacementBox,
        &filter1DistortionPlacementLabel,
        &filter1ModelBox, &filter1ModelLabel,
        &filter1ModelMenuButton, &designer1Placeholder
    };
    const std::array<juce::Component*, 14> filter2Controls {
        &filter2ArchitectureBox, &filter2ArchitectureLabel,
        &filter2TypeBox, &filter2TypeLabel,
        &filter2CombModeBox, &filter2CombModeLabel,
        &filter2DistortionTypeBox, &filter2DistortionTypeLabel,
        &filter2DistortionPlacementBox,
        &filter2DistortionPlacementLabel,
        &filter2ModelBox, &filter2ModelLabel,
        &filter2ModelMenuButton, &designer2Placeholder
    };
    for (auto* component : filter1Controls)
    {
        component->setEnabled(true);
        component->setAlpha(enabled[0] ? 1.0f : 0.48f);
    }
    for (auto* component : filter2Controls)
    {
        component->setEnabled(true);
        component->setAlpha(enabled[1] ? 1.0f : 0.48f);
    }
    for (auto& button : filter1TypeButtons)
    {
        button.setEnabled(true);
        button.setAlpha(enabled[0] ? 1.0f : 0.48f);
    }
    for (auto& button : filter2TypeButtons)
    {
        button.setEnabled(true);
        button.setAlpha(enabled[1] ? 1.0f : 0.48f);
    }
    for (auto& button : filter1CombModeButtons)
    {
        button.setEnabled(true);
        button.setAlpha(enabled[0] ? 1.0f : 0.48f);
    }
    for (auto& button : filter2CombModeButtons)
    {
        button.setEnabled(true);
        button.setAlpha(enabled[1] ? 1.0f : 0.48f);
    }
    for (auto& button : filter1PlacementButtons)
    {
        button.setEnabled(true);
        button.setAlpha(enabled[0] ? 1.0f : 0.48f);
    }
    for (auto& button : filter2PlacementButtons)
    {
        button.setEnabled(true);
        button.setAlpha(enabled[1] ? 1.0f : 0.48f);
    }

    content.repaint();
}

void DuskAudioProcessorEditor::updateEditorResizeLimits()
{
    const int designHeight = activeDesignHeight();
    // Round the minimum down to accommodate integer-pixel rounding by
    // both JUCE and the host at 75% (e.g. 694.5 x 397.5 when expanded).
    // Derive the limits from the current design, not a previous layout.
    if (auto* editorConstrainer = getConstrainer())
        editorConstrainer->setFixedAspectRatio(
            static_cast<double>(designWidth) / static_cast<double>(designHeight));
    setResizeLimits(designWidth * 3 / 4, designHeight * 3 / 4,
                    designWidth * 3, designHeight * 3);
}

void DuskAudioProcessorEditor::storeLowerPanelState()
{
    const auto state = (selectedSequencerBank << 2) | (envelopeViewSelected ? 2 : 0)
        | (sequencerOpen ? 1 : 0);
    if (processor.getEditorLowerPanelState() != state)
    {
        processor.setEditorLowerPanelState(state);
        processor.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
    }
}

void DuskAudioProcessorEditor::restoreLowerPanelView()
{
    const auto state = processor.getEditorLowerPanelState();
    if (state < 0) return;
    const int bank = state >> 2;
    const bool env = (state & 2) != 0;
    if (env == envelopeViewSelected && bank == selectedSequencerBank
        && sequencerOpen == ((state & 1) != 0)) return;
    if (sequencerPanel != nullptr) sequencerPanel->setVisible(false);
    envelopeViewSelected = env;
    selectedSequencerBank = bank;
    for (auto& panel : sequencerPanels) if (panel) panel->setEnvView(env);
    sequencerPanel = sequencerPanels[static_cast<size_t>(bank)].get();
    setSequencerOpen((state & 1) != 0);
    if (sequencerPanel != nullptr) sequencerPanel->setVisible(sequencerOpen);
    updateSequencerTargetHighlights();
}

void DuskAudioProcessorEditor::setSequencerOpen(bool shouldOpen)
{
    if (sequencerOpen == shouldOpen)
        return;

    const float scale = juce::jlimit(
        0.75f, 3.0f,
        static_cast<float>(getWidth()) / static_cast<float>(designWidth));
    sequencerOpen = shouldOpen;
    storeLowerPanelState();
    sequencerButton.setToggleState(shouldOpen, juce::dontSendNotification);
    if (sequencerPanel != nullptr)
        sequencerPanel->setVisible(shouldOpen);
    updateEditorResizeLimits();
    setSize(juce::roundToInt(static_cast<float>(designWidth) * scale),
            juce::roundToInt(static_cast<float>(activeDesignHeight()) * scale));
    saveInterfaceSettings();
    resized();
    repaint();
}

void DuskAudioProcessorEditor::updateSequencerTargetHighlights()
{
    if (sequencerPanel == nullptr)
        return;

    const auto highlights = processor.getTargetHighlights();
    for (const auto& dial : dials)
    {
        const auto choice = dial->label.parameterIdProvider != nullptr ? dial->targetChoice : 0;
        const int bank = highlights.sequencerOwners[static_cast<size_t>(choice)].bank;
        const bool envAssigned = highlights.envelopeOwners[static_cast<size_t>(dusk::sequencer::canonicalTargetChoice(choice))];
        dial->label.setTargetAppearance(bank >= 0 || envAssigned, bank>=0?processor.sequencerColour(bank):processor.envelopeColour());
    }
    sequencerPanel->updateTargetHighlights();
}

void DuskAudioProcessorEditor::updateAnimatedParameterDisplays()
{
    const bool animate = sequencerPanel != nullptr
                      && sequencerPanel->getAnimate();
    for (const auto& dial : dials)
    {
        const auto parameterId = dial->label.parameterIdProvider != nullptr
            ? dial->label.parameterIdProvider() : juce::String();
        const auto value = animate && parameterId.isNotEmpty()
            ? processor.getSequencerAnimatedNormalised(dial->targetChoice)
            : std::nullopt;
        auto& sliderProperties = dial->slider.getProperties();
        if (value.has_value())
        {
            const float displayPosition = dial->slider.animationPosition(processor.parameters.getParameter(parameterId), *value);
            const bool changed = ! sliderProperties.contains("animatedNormalised")
                || std::abs(static_cast<float>(
                       sliderProperties["animatedNormalised"]) - displayPosition)
                       > 0.000001f;
            if (changed)
            {
                sliderProperties.set("animatedNormalised", displayPosition);
                dial->slider.repaint();
            }
        }
        else if (sliderProperties.contains("animatedNormalised"))
        {
            sliderProperties.remove("animatedNormalised");
            dial->slider.repaint();
        }
    }

    const auto liveValue = [this, animate](const juce::String& id) -> std::optional<float>
    {
        return animate ? processor.getSequencerAnimatedNormalised(id) : std::nullopt;
    };
    const auto paintOnly = [](juce::Component& component, const juce::Identifier& key,
                             const juce::var& value)
    {
        auto& animationProperties = component.getProperties();
        if (value.isVoid())
        {
            if (!animationProperties.contains(key)) return;
            animationProperties.remove(key);
        }
        else
        {
            if (animationProperties.contains(key) && animationProperties[key] == value) return;
            animationProperties.set(key, value);
        }
        component.repaint();
    };
    const auto showToggle = [&paintOnly](juce::ToggleButton& button,
                                       std::optional<float> value, bool inverted = false)
    {
        paintOnly(button, "animatedToggleState", value.has_value()
            ? juce::var((*value >= 0.5f) != inverted) : juce::var());
    };
    // The top-bar power LED has the inverse meaning of the Bypass parameter.
    showToggle(bypassButton, liveValue("bypass"), true);
    showToggle(filter1PowerButton, liveValue("filter1Enabled"));
    showToggle(filter2PowerButton, liveValue("filter2Enabled"));
}

void DuskAudioProcessorEditor::randomiseEffectParameters()
{
    juce::Random random;
    const auto randomCutoff = [&random]
    {
        return 20.0f * std::pow(1000.0f, random.nextFloat());
    };
    const auto randomCombFrequency = [&random]
    {
        return 20.0f * std::pow(400.0f, random.nextFloat());
    };
    const auto randomModalFrequency = [&random]
    {
        return 35.0f * std::pow(40.0f, random.nextFloat());
    };
    const auto randomModalDecay = [&random]
    {
        return 60.0f * std::pow(50.0f, random.nextFloat());
    };
    setParameterActualValue(
        processor.parameters.getParameter("filter1Cutoff"), randomCutoff());
    setParameterActualValue(
        processor.parameters.getParameter("filter1Type"),
        static_cast<float>(random.nextInt(9)));
    setParameterActualValue(
        processor.parameters.getParameter("filter1Resonance"),
        random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ResonanceShape"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ResonanceLimit"),
        50.0f + random.nextFloat() * 50.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1BassLoss"),
        random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CoreSaturation"),
        random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SaturationAsymmetry"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PoleSpread"),
        random.nextFloat() * 75.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1Feedback"),
        random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FeedbackLimit"),
        35.0f + random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1LadderStageSaturation"),
        random.nextFloat() * 80.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1LadderFeedbackSaturation"),
        random.nextFloat() * 80.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter1LadderResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1OtaCellDrive"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1OtaFeedbackDamping"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter1OtaResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombMode"),
        static_cast<float>(random.nextInt(3)));
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombFrequency"),
        randomCombFrequency());
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombFeedback"),
        20.0f + random.nextFloat() * 75.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombDamping"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombFineTune"),
        -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombPolarity"),
        -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombStereoSpread"),
        -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombDispersion"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombLoopSaturation"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1CombFeedbackLimit"),
        35.0f + random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantVowel"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantShift"),
        -18.0f + random.nextFloat() * 36.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantFocus"),
        20.0f + random.nextFloat() * 80.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantOneLevel"),
        40.0f + random.nextFloat() * 130.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantTwoLevel"),
        40.0f + random.nextFloat() * 130.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantThreeLevel"),
        40.0f + random.nextFloat() * 130.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantBandwidth"),
        55.0f + random.nextFloat() * 125.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantSpread"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1FormantTilt"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserFrequency"),
        randomCutoff());
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserFeedback"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserDepth"),
        30.0f + random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserStages"),
        2.0f + random.nextFloat() * 10.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserSpread"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserSkew"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserDamping"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserStageSaturation"),
        random.nextFloat() * 75.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1PhaserStereo"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalFrequency"),
        randomModalFrequency());
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalDecay"),
        randomModalDecay());
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalBody"),
        35.0f + random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalModes"),
        2.0f + random.nextFloat() * 6.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalRatio"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalInharmonicity"),
        -70.0f + random.nextFloat() * 140.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalDecayTilt"),
        -85.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalDamping"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1ModalExcitation"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SallenKeyQCurve"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SallenKeyCellGain"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SallenKeyStageCoupling"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter1SallenKeyComponentVariation"),
        -70.0f + random.nextFloat() * 140.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SallenKeyOpAmpSaturation"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter1SallenKeyHighFrequencyDamping"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1DiodeLadderSaturation"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1DiodeLadderFeedbackClip"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1DiodeLadderBias"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1DiodeLadderStageTilt"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1DiodeLadderResonanceLoss"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter1DiodeLadderResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1Gain"),
        -12.0f + random.nextFloat() * 24.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SteinerDiodeDrive"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SteinerFeedbackClip"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SteinerBias"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SteinerPoleSpread"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1SteinerResonanceCurve"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter1SteinerResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1VactrolRise"), random.nextFloat() * 85.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1VactrolFall"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1VactrolMemory"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1VactrolLevelCoupling"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1VactrolWarmth"), random.nextFloat() * 85.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1VactrolBleed"), random.nextFloat() * 40.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1Korg35ChipDrive"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1Korg35FeedbackClip"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1Korg35Bias"), -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1Korg35FeedbackTone"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1Korg35BassLoss"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1Korg35ResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralCentre"),
        40.0f * std::pow(200.0f, random.nextFloat()));
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralSpan"), 0.5f + random.nextFloat() * 5.5f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralDepth"), 50.0f + random.nextFloat() * 50.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralBands"), 2.0f + random.nextFloat() * 6.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralWidth"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralPattern"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralShift"), -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralContrast"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter1SpectralTilt"), -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1Slope"),
        6.0f + random.nextFloat() * 42.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter1DistortionType"),
        static_cast<float>(random.nextInt(17)));
    setParameterActualValue(
        processor.parameters.getParameter("filter1Drive"),
        10.0f + random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2DistortionType"),
        static_cast<float>(random.nextInt(17)));
    setParameterActualValue(
        processor.parameters.getParameter("filter2Type"),
        static_cast<float>(random.nextInt(9)));
    setParameterActualValue(
        processor.parameters.getParameter("filter2Drive"),
        10.0f + random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2Cutoff"), randomCutoff());
    setParameterActualValue(
        processor.parameters.getParameter("filter2Resonance"),
        random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ResonanceShape"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ResonanceLimit"),
        50.0f + random.nextFloat() * 50.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2BassLoss"),
        random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CoreSaturation"),
        random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SaturationAsymmetry"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PoleSpread"),
        random.nextFloat() * 75.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2Feedback"),
        random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FeedbackLimit"),
        35.0f + random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2LadderStageSaturation"),
        random.nextFloat() * 80.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2LadderFeedbackSaturation"),
        random.nextFloat() * 80.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter2LadderResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2OtaCellDrive"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2OtaFeedbackDamping"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter2OtaResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombMode"),
        static_cast<float>(random.nextInt(3)));
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombFrequency"),
        randomCombFrequency());
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombFeedback"),
        20.0f + random.nextFloat() * 75.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombDamping"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombFineTune"),
        -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombPolarity"),
        -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombStereoSpread"),
        -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombDispersion"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombLoopSaturation"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2CombFeedbackLimit"),
        35.0f + random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantVowel"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantShift"),
        -18.0f + random.nextFloat() * 36.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantFocus"),
        20.0f + random.nextFloat() * 80.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantOneLevel"),
        40.0f + random.nextFloat() * 130.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantTwoLevel"),
        40.0f + random.nextFloat() * 130.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantThreeLevel"),
        40.0f + random.nextFloat() * 130.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantBandwidth"),
        55.0f + random.nextFloat() * 125.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantSpread"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2FormantTilt"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserFrequency"),
        randomCutoff());
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserFeedback"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserDepth"),
        30.0f + random.nextFloat() * 70.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserStages"),
        2.0f + random.nextFloat() * 10.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserSpread"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserSkew"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserDamping"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserStageSaturation"),
        random.nextFloat() * 75.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2PhaserStereo"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalFrequency"),
        randomModalFrequency());
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalDecay"),
        randomModalDecay());
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalBody"),
        35.0f + random.nextFloat() * 65.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalModes"),
        2.0f + random.nextFloat() * 6.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalRatio"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalInharmonicity"),
        -70.0f + random.nextFloat() * 140.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalDecayTilt"),
        -85.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalDamping"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2ModalExcitation"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SallenKeyQCurve"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SallenKeyCellGain"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SallenKeyStageCoupling"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter2SallenKeyComponentVariation"),
        -70.0f + random.nextFloat() * 140.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SallenKeyOpAmpSaturation"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter2SallenKeyHighFrequencyDamping"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2DiodeLadderSaturation"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2DiodeLadderFeedbackClip"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2DiodeLadderBias"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2DiodeLadderStageTilt"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2DiodeLadderResonanceLoss"),
        random.nextFloat() * 85.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter2DiodeLadderResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2Gain"),
        -12.0f + random.nextFloat() * 24.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SteinerDiodeDrive"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SteinerFeedbackClip"),
        random.nextFloat() * 90.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SteinerBias"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SteinerPoleSpread"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2SteinerResonanceCurve"),
        -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(
        processor.parameters.getParameter(
            "filter2SteinerResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2VactrolRise"), random.nextFloat() * 85.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2VactrolFall"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2VactrolMemory"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2VactrolLevelCoupling"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2VactrolWarmth"), random.nextFloat() * 85.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2VactrolBleed"), random.nextFloat() * 40.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2Korg35ChipDrive"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2Korg35FeedbackClip"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2Korg35Bias"), -75.0f + random.nextFloat() * 150.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2Korg35FeedbackTone"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2Korg35BassLoss"), random.nextFloat() * 90.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2Korg35ResonanceCompensation"),
        random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralCentre"),
        40.0f * std::pow(200.0f, random.nextFloat()));
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralSpan"), 0.5f + random.nextFloat() * 5.5f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralDepth"), 50.0f + random.nextFloat() * 50.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralBands"), 2.0f + random.nextFloat() * 6.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralWidth"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralPattern"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralShift"), -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralContrast"), random.nextFloat() * 100.0f);
    setParameterActualValue(processor.parameters.getParameter(
        "filter2SpectralTilt"), -100.0f + random.nextFloat() * 200.0f);
    setParameterActualValue(
        processor.parameters.getParameter("filter2Slope"),
        6.0f + random.nextFloat() * 42.0f);
    setParameterActualValue(
        processor.parameters.getParameter("output"),
        -6.0f + random.nextFloat() * 6.0f);
    information.setText(
        "RANDOMISE | Standard controls and every architecture-specific Designer parameter, including Spectral Bank, plus a safe OUT level were randomised.\nArchitecture, MIX, filter power, main Power, routing, placement and the complete sequencer were left unchanged.",
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::loadFavouritePresets()
{
    favouritePresetPaths.clear();
    const auto file = DuskAudioProcessor::getSettingsDirectory()
        .getChildFile("Favourites.ini");
    if (! file.existsAsFile())
        return;

    juce::StringArray lines;
    lines.addLines(file.loadFileAsString());
    bool inFavourites = false;
    for (auto line : lines)
    {
        line = line.trim();
        if (line.startsWithChar('['))
        {
            inFavourites = line.equalsIgnoreCase("[Favourites]");
            continue;
        }
        if (! inFavourites || ! line.startsWithIgnoreCase("Preset="))
            continue;

        auto relativePath = line.substring(7).trim()
            .replaceCharacter('\\', '/');
        if (relativePath.isNotEmpty()
            && ! favouritePresetPaths.contains(relativePath, true))
            favouritePresetPaths.add(relativePath);
    }
}

void DuskAudioProcessorEditor::saveFavouritePresets() const
{
    const auto settingsDirectory =
        DuskAudioProcessor::getSettingsDirectory();
    settingsDirectory.createDirectory();
    juce::String contents("[Favourites]\r\n");
    for (const auto& relativePath : favouritePresetPaths)
        contents += "Preset=" + relativePath + "\r\n";
    settingsDirectory.getChildFile("Favourites.ini")
        .replaceWithText(contents, false, false, "\r\n");
}

bool DuskAudioProcessorEditor::isPresetFavourite(
    const juce::File& file) const
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (! file.existsAsFile()
        || (file.getParentDirectory() != root
            && ! file.isAChildOf(root)))
        return false;

    const auto relativePath = file.getRelativePathFrom(root)
        .replaceCharacter('\\', '/');
    return favouritePresetPaths.contains(relativePath, true);
}

juce::Array<juce::File>
DuskAudioProcessorEditor::favouritePresetFiles() const
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    juce::Array<juce::File> files;
    for (const auto& relativePath : favouritePresetPaths)
    {
        const auto file = root.getChildFile(relativePath);
        if (file.existsAsFile() && file.hasFileExtension(presetFileExtension)
            && (file.getParentDirectory() == root || file.isAChildOf(root)))
            files.addIfNotAlreadyThere(file);
    }
    std::sort(files.begin(), files.end(),
              [](const juce::File& first, const juce::File& second)
              {
                  const int nameOrder = first.getFileNameWithoutExtension()
                      .compareNatural(second.getFileNameWithoutExtension(),
                                      true);
                  return nameOrder != 0
                      ? nameOrder < 0
                      : first.getFullPathName().compareNatural(
                            second.getFullPathName(), true) < 0;
              });
    return files;
}

juce::Array<juce::File>
DuskAudioProcessorEditor::navigationPresetFiles() const
{
    if (favouritesViewSelected)
        return favouritePresetFiles();

    const auto root = DuskAudioProcessor::getPresetsDirectory();
    auto folder = currentPresetFile.existsAsFile()
        ? currentPresetFile.getParentDirectory()
        : selectedPresetFolder;
    if (! folder.isDirectory()
        || (folder != root && ! folder.isAChildOf(root)))
        folder = root;
    return presetFilesInFolder(folder);
}

void DuskAudioProcessorEditor::togglePresetFavourite(
    const juce::File& file)
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (! file.existsAsFile()
        || (file.getParentDirectory() != root && ! file.isAChildOf(root)))
        return;

    const auto relativePath = file.getRelativePathFrom(root)
        .replaceCharacter('\\', '/');
    const int existing = favouritePresetPaths.indexOf(relativePath, true);
    if (existing >= 0)
        favouritePresetPaths.remove(existing);
    else
        favouritePresetPaths.add(relativePath);
    saveFavouritePresets();
    refreshPresetList();
}

void DuskAudioProcessorEditor::copyPreset(const juce::File& file)
{
    if (! file.existsAsFile() || ! file.hasFileExtension(presetFileExtension))
        return;
    copiedPresetFile = file;
    information.setText(
        "PRESET COPIED: " + file.getFileNameWithoutExtension()
            + "\nRight-click a real preset folder or preset list and choose Paste preset here.",
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::pastePresetIntoFolder(
    const juce::File& folder)
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (! copiedPresetFile.existsAsFile() || ! folder.isDirectory()
        || (folder != root && ! folder.isAChildOf(root)))
        return;

    const auto baseName = copiedPresetFile.getFileNameWithoutExtension();
    auto destination = folder.getChildFile(
        baseName + presetFileExtension);
    if (destination.exists())
    {
        destination = folder.getChildFile(
            baseName + " Copy" + presetFileExtension);
        int copyNumber = 2;
        while (destination.exists())
            destination = folder.getChildFile(
                baseName + " Copy " + juce::String(copyNumber++)
                    + presetFileExtension);
    }

    if (! copiedPresetFile.copyFileTo(destination))
    {
        information.setText(
            "PRESET PASTE FAILED | The preset file could not be copied.",
            juce::dontSendNotification);
        return;
    }

    selectedPresetFolder = folder;
    favouritesViewSelected = false;
    rebuildPresetFolderTree();
    information.setText(
        "PRESET PASTED: " + destination.getFileNameWithoutExtension()
            + "\nThe copy is independent of the original and can be edited or saved normally.",
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::showPresetContextMenu(
    const juce::File& file, juce::Point<int> position)
{
    juce::PopupMenu menu;
    menu.setLookAndFeel(&lookAndFeel);
    if (file.existsAsFile())
        menu.addItem(1, "Copy");
    menu.addItem(2, "Paste",
                 copiedPresetFile.existsAsFile()
                    && ! favouritesViewSelected
                    && selectedPresetFolder.isDirectory());
    if (file.existsAsFile() && file.hasFileExtension(presetFileExtension))
    {
        menu.addSeparator();
        menu.addItem(3, "Delete");
    }
    lookAndFeel.setPopupBorderColour(duskTheme::colour(
        processor.componentPalette(), duskTheme::effectAccent));
    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    const auto destinationFolder = selectedPresetFolder;
    menu.showMenuAsync(
        juce::PopupMenu::Options()
            .withTargetScreenArea({ position.x, position.y, 1, 1 })
            .withMinimumWidth(150),
        [safeThis, file, destinationFolder](int result)
        {
            if (auto* editor = safeThis.getComponent())
            {
                if (result == 1)
                    editor->copyPreset(file);
                else if (result == 2)
                    editor->pastePresetIntoFolder(destinationFolder);
                else if (result == 3)
                    editor->confirmDeletePreset(file);
            }
        });
}

void DuskAudioProcessorEditor::confirmDeletePreset(const juce::File& file)
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (closingEditor || presetDeleteWindow != nullptr
        || presetOverwriteWindow != nullptr
        || ! file.existsAsFile()
        || ! file.hasFileExtension(presetFileExtension)
        || ! file.isAChildOf(root))
        return;

    presetDeleteWindow = std::make_unique<juce::AlertWindow>(
        "Delete Preset?",
        "Are you sure you want to delete the preset '"
            + file.getFileNameWithoutExtension()
            + "'?\n\nThe preset will be moved to the system Recycle Bin or Trash.",
        juce::AlertWindow::WarningIcon, this);
    presetDeleteWindow->setLookAndFeel(&lookAndFeel);
    presetDeleteWindow->addButton(
        "Cancel", 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));
    presetDeleteWindow->addButton("Delete", 1);

    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    presetDeleteWindow->enterModalState(
        true,
        juce::ModalCallbackFunction::create(
            [safeThis, file](int result)
            {
                auto* editor = safeThis.getComponent();
                if (editor == nullptr || editor->closingEditor
                    || editor->presetDeleteWindow == nullptr)
                    return;

                editor->presetDeleteWindow->setLookAndFeel(nullptr);
                editor->presetDeleteWindow.reset();
                if (result != 1)
                    return;

                const auto rootDirectory =
                    DuskAudioProcessor::getPresetsDirectory();
                if (! file.existsAsFile()
                    || ! file.hasFileExtension(presetFileExtension)
                    || ! file.isAChildOf(rootDirectory)
                    || ! file.moveToTrash())
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Preset Deletion Failed",
                        "The preset could not be moved to the system Recycle Bin or Trash.",
                        "OK", editor);
                    return;
                }

                const auto relativePath = file.getRelativePathFrom(
                    rootDirectory).replaceCharacter('\\', '/');
                const int favouriteIndex =
                    editor->favouritePresetPaths.indexOf(relativePath, true);
                if (favouriteIndex >= 0)
                {
                    editor->favouritePresetPaths.remove(favouriteIndex);
                    editor->saveFavouritePresets();
                }
                if (editor->copiedPresetFile == file)
                    editor->copiedPresetFile = juce::File();
                if (editor->processor.getCurrentPresetFile() == file)
                    editor->processor.parameters.state.removeProperty(
                        "currentPresetPath", nullptr);
                if (editor->currentPresetFile == file)
                    editor->currentPresetFile = juce::File();

                editor->refreshPresetList();
                editor->information.setText(
                    "PRESET DELETED: "
                        + file.getFileNameWithoutExtension()
                        + "\nThe preset has been moved to the system Recycle Bin or Trash.",
                    juce::dontSendNotification);
            }),
        false);
}

void DuskAudioProcessorEditor::showCreatePresetFolderDialog(
    const juce::File& parentFolder)
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (! parentFolder.isDirectory()
        || (parentFolder != root && ! parentFolder.isAChildOf(root)))
        return;

    presetFolderNameWindow = std::make_unique<juce::AlertWindow>(
        "New Preset Folder",
        "Enter a name for the new folder inside "
            + (parentFolder == root ? juce::String("Presets")
                                    : parentFolder.getFileName()) + ".",
        juce::AlertWindow::NoIcon);
    presetFolderNameWindow->setLookAndFeel(&lookAndFeel);
    presetFolderNameWindow->addTextEditor(
        "folderName", {}, "Folder name:");
    presetFolderNameWindow->addButton(
        "Create", 1,
        juce::KeyPress(juce::KeyPress::returnKey, 0, 0));
    presetFolderNameWindow->addButton(
        "Cancel", 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));

    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    presetFolderNameWindow->enterModalState(
        true,
        juce::ModalCallbackFunction::create(
            [safeThis, parentFolder](int result)
            {
                auto* editor = safeThis.getComponent();
                if (editor == nullptr || editor->presetFolderNameWindow == nullptr)
                    return;

                const auto name = editor->presetFolderNameWindow
                    ->getTextEditorContents("folderName").trim();
                editor->presetFolderNameWindow->setLookAndFeel(nullptr);
                editor->presetFolderNameWindow.reset();
                if (result != 1)
                    return;

                if (name.isEmpty() || name == "." || name == ".."
                    || name.containsAnyOf("\\/:*?\"<>|")
                    || name.endsWithChar('.') || name.endsWithChar(' '))
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Invalid Folder Name",
                        "Please use a normal folder name without \\ / : * ? \" < > | or a trailing dot.",
                        "OK", editor);
                    return;
                }

                const auto folder = parentFolder.getChildFile(name);
                if (folder.exists())
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Folder Already Exists",
                        "A file or folder with that name already exists.",
                        "OK", editor);
                    return;
                }

                const auto createResult = folder.createDirectory();
                if (createResult.failed())
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Folder Creation Failed",
                        createResult.getErrorMessage(), "OK", editor);
                    return;
                }

                editor->selectedPresetFolder = folder;
                editor->favouritesViewSelected = false;
                editor->rebuildPresetFolderTree();
            }),
        false);
}

void DuskAudioProcessorEditor::confirmDeletePresetFolder(
    const juce::File& folder)
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (! folder.isDirectory() || folder == root
        || ! folder.isAChildOf(root))
        return;

    const bool hasContents = folder.getNumberOfChildFiles(
        juce::File::findFilesAndDirectories) > 0;
    const auto message = hasContents
        ? "Delete the folder '" + folder.getFileName()
            + "' and everything inside it?\n\nThis moves the folder, presets and subfolders to the system Recycle Bin or Trash."
        : "Delete the empty folder '" + folder.getFileName()
            + "'?\n\nThis moves it to the system Recycle Bin or Trash.";
    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    juce::AlertWindow::showOkCancelBox(
        juce::AlertWindow::WarningIcon,
        "Delete Preset Folder", message,
        "Delete", "Cancel", this,
        juce::ModalCallbackFunction::create(
            [safeThis, folder](int result)
            {
                auto* editor = safeThis.getComponent();
                if (editor == nullptr || result != 1)
                    return;

                const bool containedCurrentPreset =
                    editor->currentPresetFile.existsAsFile()
                    && editor->currentPresetFile.isAChildOf(folder);
                const bool containedCopiedPreset =
                    editor->copiedPresetFile.existsAsFile()
                    && editor->copiedPresetFile.isAChildOf(folder);
                if (! folder.moveToTrash())
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Folder Deletion Failed",
                        "The preset folder could not be moved to the system Recycle Bin or Trash.",
                        "OK", editor);
                    return;
                }

                const auto rootDirectory =
                    DuskAudioProcessor::getPresetsDirectory();
                bool favouritesChanged = false;
                for (int index = editor->favouritePresetPaths.size();
                     --index >= 0;)
                {
                    const auto favouriteFile = rootDirectory.getChildFile(
                        editor->favouritePresetPaths[index]);
                    if (favouriteFile.isAChildOf(folder))
                    {
                        editor->favouritePresetPaths.remove(index);
                        favouritesChanged = true;
                    }
                }
                if (favouritesChanged)
                    editor->saveFavouritePresets();
                if (containedCopiedPreset)
                    editor->copiedPresetFile = juce::File();
                if (containedCurrentPreset)
                {
                    editor->currentPresetFile = juce::File();
                    editor->processor.parameters.state.removeProperty(
                        "currentPresetPath", nullptr);
                }

                editor->selectedPresetFolder = rootDirectory;
                editor->favouritesViewSelected = false;
                editor->rebuildPresetFolderTree();
                editor->updatePresetNavigationDisplay();
            }));
}

void DuskAudioProcessorEditor::showPresetFolderContextMenu(
    const juce::File& folder, bool favourites, juce::Point<int> position)
{
    juce::PopupMenu menu;
    menu.setLookAndFeel(&lookAndFeel);
    menu.addItem(1, "New folder...");
    menu.addItem(2, "Delete folder...",
                 ! favourites
                    && folder != DuskAudioProcessor::getPresetsDirectory()
                    && folder.isDirectory());
    menu.addSeparator();
    menu.addItem(3, "Paste preset here",
                 ! favourites && copiedPresetFile.existsAsFile()
                    && folder.isDirectory());
    lookAndFeel.setPopupBorderColour(duskTheme::colour(
        processor.componentPalette(), duskTheme::effectAccent));
    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    menu.showMenuAsync(
        juce::PopupMenu::Options()
            .withTargetScreenArea({ position.x, position.y, 1, 1 })
            .withMinimumWidth(150),
        [safeThis, folder, favourites](int result)
        {
            if (auto* editor = safeThis.getComponent())
            {
                if (result == 1)
                    editor->showCreatePresetFolderDialog(
                        favourites
                            ? DuskAudioProcessor::getPresetsDirectory()
                            : folder);
                else if (result == 2)
                    editor->confirmDeletePresetFolder(folder);
                else if (result == 3)
                    editor->pastePresetIntoFolder(folder);
            }
        });
}

void DuskAudioProcessorEditor::rebuildPresetFolderTree()
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    root.createDirectory();
    presetFolderTree.setRootItem(nullptr);
    presetFolderRoot.reset();
    presetFolderRoot = std::make_unique<FolderTreeItem>(
        root,
        [this](const juce::File& folder, bool favourites)
        {
            if (favourites)
                selectFavouritePresets();
            else
                selectPresetFolder(folder);
        },
        [this](const juce::File& folder, bool favourites,
               juce::Point<int> position)
        {
            showPresetFolderContextMenu(folder, favourites, position);
        });
    presetFolderTree.setRootItem(presetFolderRoot.get());
    presetFolderRoot->setOpen(true);

    auto target = selectedPresetFolder;
    if (! target.isDirectory()
        || (target != root && ! target.isAChildOf(root)))
        target = root;

    if (auto* item = presetFolderRoot->findItemForDirectory(
            target, favouritesViewSelected))
    {
        for (auto* parent = item->getParentItem(); parent != nullptr;
             parent = parent->getParentItem())
            parent->setOpen(true);
        item->setSelected(true, true, juce::sendNotification);
        presetFolderTree.scrollToKeepItemVisible(item);
    }
    else
    {
        selectedPresetFolder = root;
        presetFolderRoot->setSelected(true, true, juce::sendNotification);
    }
}

void DuskAudioProcessorEditor::selectPresetFolder(
    const juce::File& folder)
{
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    if (! folder.isDirectory()
        || (folder != root && ! folder.isAChildOf(root)))
        return;

    favouritesViewSelected = false;
    selectedPresetFolder = folder;
    refreshPresetList();
}

void DuskAudioProcessorEditor::selectFavouritePresets()
{
    favouritesViewSelected = true;
    refreshPresetList();
}

void DuskAudioProcessorEditor::refreshPresetList()
{
    visiblePresetFiles = favouritesViewSelected
        ? favouritePresetFiles()
        : presetFilesInFolder(selectedPresetFolder);

    presetList.updateContent();
    presetList.deselectAllRows();
    if ((favouritesViewSelected && isPresetFavourite(currentPresetFile))
        || (! favouritesViewSelected
            && currentPresetFile.getParentDirectory() == selectedPresetFolder))
        for (int index = 0; index < visiblePresetFiles.size(); ++index)
            if (visiblePresetFiles[index] == currentPresetFile)
            {
                selectedPresetBrowserColumn = index % 2;
                presetList.selectRow(index / 2);
                break;
            }
    presetList.repaint();
    updatePresetNavigationDisplay();
}

void DuskAudioProcessorEditor::updatePresetNavigationDisplay()
{
    const auto files = navigationPresetFiles();
    const bool hasPresets = ! files.isEmpty();
    previousPresetButton.setEnabled(hasPresets);
    nextPresetButton.setEnabled(hasPresets);

    if (currentPresetFile != juce::File())
    {
        currentPresetLabel.setText(
            currentPresetFile.getFileNameWithoutExtension(),
            juce::dontSendNotification);
        currentPresetLabel.setTooltip(currentPresetFile.getFullPathName());
    }
    else
    {
        currentPresetLabel.setText("NO PRESET", juce::dontSendNotification);
        currentPresetLabel.setTooltip({});
    }
}

bool DuskAudioProcessorEditor::handlePresetCursorKey(int direction)
{
    auto& keyDown = direction < 0
        ? previousPresetKeyDown : nextPresetKeyDown;
    if (! keyDown)
        stepPreset(direction);
    keyDown = true;
    return true;
}

void DuskAudioProcessorEditor::stepPreset(int direction)
{
    const auto files = navigationPresetFiles();
    if (files.isEmpty())
    {
        information.setText(
            "PRESET NAVIGATION | No presets are available in the selected folder.",
            juce::dontSendNotification);
        updatePresetNavigationDisplay();
        return;
    }

    int currentIndex = files.indexOf(currentPresetFile);
    if (currentIndex < 0)
        currentIndex = direction >= 0 ? -1 : 0;
    const int nextIndex = (currentIndex + (direction >= 0 ? 1 : -1)
                           + files.size()) % files.size();
    loadPresetFile(files[nextIndex]);
}

void DuskAudioProcessorEditor::showPresetQuickMenu()
{
    const auto files = navigationPresetFiles();
    if (files.isEmpty())
    {
        information.setText(
            "PRESET MENU | No presets are available in the current folder.",
            juce::dontSendNotification);
        return;
    }

    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    auto quickList = std::make_unique<PresetPopupList>(
        files, currentPresetFile, processor.componentPalette(),
        [safeThis](const juce::File& file)
        {
            if (auto* editor = safeThis.getComponent())
                editor->loadPresetFile(file);
        });

    juce::PopupMenu menu;
    menu.setLookAndFeel(&lookAndFeel);
    menu.addCustomItem(1, std::move(quickList), nullptr, "Preset list");
    lookAndFeel.setPopupBorderColour(duskTheme::colour(
        processor.componentPalette(), duskTheme::effectAccent));
    menu.showMenuAsync(
        juce::PopupMenu::Options()
            .withTargetComponent(&currentPresetLabel)
            .withTargetScreenArea(currentPresetLabel.getScreenBounds())
            .withPreferredPopupDirection(
                juce::PopupMenu::Options::PopupDirection::downwards)
            .withMinimumWidth(220)
            .withMaximumNumColumns(1));
}

int DuskAudioProcessorEditor::getNumRows()
{
    return (visiblePresetFiles.size() + 1) / 2;
}

void DuskAudioProcessorEditor::paintListBoxItem(
    int row, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    const int firstColumnWidth = width / 2;
    for (int column = 0; column < 2; ++column)
    {
        const int index = row * 2 + column;
        if (! juce::isPositiveAndBelow(index, visiblePresetFiles.size()))
            continue;

        const int cellX = column == 0 ? 0 : firstColumnWidth;
        const int cellWidth = column == 0
            ? firstColumnWidth : width - firstColumnWidth;
        const auto& file = visiblePresetFiles.getReference(index);
        const bool isSelected = rowIsSelected
                             && column == selectedPresetBrowserColumn;
        if (isSelected)
        {
            g.setColour(duskTheme::ink(
                *this, presetAccentColour).withAlpha(0.30f));
            g.fillRoundedRectangle(static_cast<float>(cellX + 2), 1.0f,
                                   static_cast<float>(cellWidth - 4),
                                   static_cast<float>(height - 2), 3.0f);
        }

        const bool isCurrent = file == currentPresetFile;
        const bool isFavourite = isPresetFavourite(file);
        g.setColour(isFavourite
            ? duskTheme::ink(*this, knobIndicatorColour)
            : duskTheme::ink(*this, knobLabelColour).darker(0.25f));
        g.fillPath(makeStarPath({ static_cast<float>(cellX + 7),
                                 static_cast<float>(height) * 0.5f - 5.0f,
                                 10.0f, 10.0f }));
        g.setColour(isCurrent
            ? duskTheme::ink(*this, knobIndicatorColour)
            : duskTheme::ink(*this, knobValueColour));
        g.setFont(juce::Font(juce::FontOptions(
            11.0f, isCurrent ? juce::Font::bold : juce::Font::plain)));
        g.drawFittedText(file.getFileNameWithoutExtension(), cellX + 24, 0,
                         juce::jmax(0, cellWidth - 48), height,
                         juce::Justification::centredLeft, 1);
        if (isCurrent)
        {
            g.setColour(duskTheme::ink(*this, knobIndicatorColour));
            g.fillEllipse(static_cast<float>(cellX + cellWidth - 18),
                          static_cast<float>(height) * 0.5f - 3.0f,
                          6.0f, 6.0f);
        }
    }
}

void DuskAudioProcessorEditor::listBoxItemClicked(
    int row, const juce::MouseEvent& event)
{
    const int eventWidth = event.eventComponent != nullptr
        ? event.eventComponent->getWidth() : presetList.getWidth();
    const int clickedColumn = event.position.x
        >= static_cast<float>(eventWidth) * 0.5f ? 1 : 0;
    const int clickedIndex = row * 2 + clickedColumn;
    if (! juce::isPositiveAndBelow(clickedIndex, visiblePresetFiles.size()))
    {
        if (event.mods.isPopupMenu())
            showPresetContextMenu({}, event.getScreenPosition());
        return;
    }
    selectedPresetBrowserColumn = clickedColumn;
    presetList.repaintRow(row);
    const int index = row * 2 + selectedPresetBrowserColumn;
    if (! juce::isPositiveAndBelow(index, visiblePresetFiles.size()))
        return;

    const int firstColumnWidth = eventWidth / 2;
    const int cellX = selectedPresetBrowserColumn == 0
        ? 0 : firstColumnWidth;
    const float positionInCell = event.position.x
        - static_cast<float>(cellX);
    const auto file = visiblePresetFiles[index];
    if (event.mods.isPopupMenu())
    {
        showPresetContextMenu(file, event.getScreenPosition());
        return;
    }
    if (positionInCell >= 3.0f && positionInCell <= 22.0f)
    {
        togglePresetFavourite(file);
        return;
    }
    loadPresetFile(file);
}

void DuskAudioProcessorEditor::returnKeyPressed(int row)
{
    loadPresetAtBrowserCell(row, selectedPresetBrowserColumn);
}

void DuskAudioProcessorEditor::selectedRowsChanged(int row)
{
    if (row < 0)
        return;

    if (! juce::isPositiveAndBelow(
            row * 2 + selectedPresetBrowserColumn,
            visiblePresetFiles.size()))
        selectedPresetBrowserColumn = 0;

    presetList.repaintRow(row);
}

void DuskAudioProcessorEditor::loadPresetAtBrowserCell(
    int row, int column)
{
    const int index = row * 2 + juce::jlimit(0, 1, column);
    if (! juce::isPositiveAndBelow(index, visiblePresetFiles.size()))
        return;

    loadPresetFile(visiblePresetFiles[index]);
}

void DuskAudioProcessorEditor::loadPresetFile(const juce::File& file)
{
    const bool preserveMix = mixLockButton.getToggleState();
    const double mixToPreserve = lockedMixValue;
    const juce::ScopedValueSetter<bool> mixRestoreGuard(
        restoringLockedMix, preserveMix);
    const auto result = processor.loadPresetFromFile(file);
    if (result.failed())
    {
        information.setText("PRESET LOAD FAILED | " + result.getErrorMessage(),
                            juce::dontSendNotification);
        return;
    }

    if (preserveMix)
    {
        setParameterActualValue(
            processor.parameters.getParameter("mix"),
            static_cast<float>(mixToPreserve));
        lockedMixValue = mixToPreserve;
    }

    currentPresetFile = file;
    selectedPresetFolder = file.getParentDirectory();
    if (presetBrowserOpen)
        refreshPresetList();
    else
        updatePresetNavigationDisplay();
    information.setText(
        "PRESET LOADED: " + file.getFileNameWithoutExtension()
            + "\nClick another preset to load it, or use the Save As... button to save a copy.",
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::saveCurrentPreset()
{
    if (currentPresetFile == juce::File())
    {
        showPresetSaveAs();
        return;
    }

    requestPresetSave(currentPresetFile, false);
}

void DuskAudioProcessorEditor::requestPresetSave(
    const juce::File& file, bool saveAs)
{
    if (closingEditor || presetOverwriteWindow != nullptr
        || presetDeleteWindow != nullptr)
        return;

    if (! file.existsAsFile())
    {
        writePresetFile(file, saveAs, false);
        return;
    }

    presetOverwriteWindow = std::make_unique<juce::AlertWindow>(
        "Overwrite Preset?",
        "Are you sure you want to overwrite the preset '"
            + file.getFileNameWithoutExtension()
            + "'?\n\nThe existing preset will be replaced with the current settings.",
        juce::AlertWindow::WarningIcon, this);
    presetOverwriteWindow->setLookAndFeel(&lookAndFeel);
    presetOverwriteWindow->addButton(
        "Cancel", 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));
    presetOverwriteWindow->addButton("Overwrite", 1);

    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    presetOverwriteWindow->enterModalState(
        true,
        juce::ModalCallbackFunction::create(
            [safeThis, file, saveAs](int result)
            {
                auto* editor = safeThis.getComponent();
                if (editor == nullptr || editor->closingEditor
                    || editor->presetOverwriteWindow == nullptr)
                    return;

                editor->presetOverwriteWindow->setLookAndFeel(nullptr);
                editor->presetOverwriteWindow.reset();
                if (result == 1)
                    editor->writePresetFile(file, saveAs, true);
            }),
        false);
}

void DuskAudioProcessorEditor::writePresetFile(
    const juce::File& file, bool saveAs, bool overwriteConfirmed)
{
    // Recheck the destination before writing, in case a new file appeared.
    if (! overwriteConfirmed && file.existsAsFile())
    {
        requestPresetSave(file, saveAs);
        return;
    }

    const auto result = processor.savePresetToFile(file);
    if (result.failed())
    {
        information.setText("PRESET SAVE FAILED | "
                                + result.getErrorMessage(),
                            juce::dontSendNotification);
        return;
    }

    if (saveAs)
    {
        currentPresetFile = file;
        selectedPresetFolder = file.getParentDirectory();
        rebuildPresetFolderTree();
    }
    else
    {
        refreshPresetList();
    }
    updatePresetNavigationDisplay();
    information.setText(
        juce::String(saveAs ? "PRESET SAVED AS: " : "PRESET SAVED: ")
            + file.getFileNameWithoutExtension()
            + (overwriteConfirmed
                ? "\nThe preset file has been overwritten with the latest settings."
                : "\nThe preset has been saved."),
        juce::dontSendNotification);
}

void DuskAudioProcessorEditor::showPresetSaveAs()
{
    if (presetChooserActive)
        return;
    const auto root = DuskAudioProcessor::getPresetsDirectory();
    root.createDirectory();
    auto destinationFolder = selectedPresetFolder;
    if (! destinationFolder.isDirectory()
        || (destinationFolder != root
            && ! destinationFolder.isAChildOf(root)))
        destinationFolder = root;

    const auto suggestedName = currentPresetFile == juce::File()
        ? juce::String("New Preset")
        : currentPresetFile.getFileNameWithoutExtension();
    const auto suggestedFile = destinationFolder.getChildFile(
        suggestedName + presetFileExtension);
    presetChooserActive = true;
    presetFileChooser = std::make_unique<juce::FileChooser>(
        "Save Dusk Preset As", suggestedFile,
        "*" + juce::String(presetFileExtension), true, false, this);
    const auto safeThis = juce::Component::SafePointer<
        DuskAudioProcessorEditor>(this);
    presetFileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode
            | juce::FileBrowserComponent::canSelectFiles,
        [safeThis](const juce::FileChooser& chooser)
        {
            const auto chosenFile = chooser.getResult();
            juce::MessageManager::callAsync(
                [safeThis, chosenFile]() mutable
            {
                auto* editor = safeThis.getComponent();
                if (editor == nullptr || editor->closingEditor)
                    return;
                editor->presetChooserActive = false;
                editor->presetFileChooser.reset();
                auto file = chosenFile;
                if (file == juce::File())
                    return;
                if (! file.hasFileExtension(presetFileExtension))
                    file = file.withFileExtension(presetFileExtension);

                const auto rootDirectory =
                    DuskAudioProcessor::getPresetsDirectory();
                const auto parentDirectory = file.getParentDirectory();
                if (parentDirectory != rootDirectory
                    && ! parentDirectory.isAChildOf(rootDirectory))
                {
                    editor->information.setText(
                        "PRESET SAVE FAILED | Presets must be saved inside the Dusk Presets folder.",
                        juce::dontSendNotification);
                    return;
                }

                editor->requestPresetSave(file, true);
            });
        });
}

void DuskAudioProcessorEditor::paint(juce::Graphics& g)
{
    const int designHeight = activeDesignHeight();
    g.fillAll(duskTheme::colour(
        processor.componentPalette(), duskTheme::background));
    const float scale = juce::jmin(
        static_cast<float>(getWidth()) / static_cast<float>(designWidth),
        static_cast<float>(getHeight()) / static_cast<float>(designHeight));
    if (componentThemeEditor != nullptr)
        componentThemeEditor->setZoomScale(scale);
    const float offsetX = 0.5f * (static_cast<float>(getWidth())
        - static_cast<float>(designWidth) * scale);
    const float offsetY = 0.5f * (static_cast<float>(getHeight())
        - static_cast<float>(designHeight) * scale);
    g.saveState();
    g.addTransform(
        juce::AffineTransform::scale(scale).translated(offsetX, offsetY));

    duskTheme::paintSurround(g, {8.0f, 52.0f, static_cast<float>(designWidth - 16), 216.0f},
        0.0f, designWidth, expandedDesignHeight, backgroundImage,
        themeDial != nullptr ? static_cast<float>(themeDial->slider.getValue()) : 50.0f,
        processor.componentPalette());

    const auto drawControlPanel = [this, &g](float x, float y,
                                       float width, float height)
    {
        g.setColour(duskTheme::colour(
            processor.componentPalette(),
            duskTheme::mainPanelBackground));
        g.fillRoundedRectangle(x, y, width, height, 8.0f);
        g.setColour(duskTheme::ink(*this, knobTrackColour));
        g.drawRoundedRectangle(x, y, width, height, 8.0f, 1.0f);
    };

    if (presetBrowserOpen)
    {
        drawControlPanel(18.0f, 62.0f, 890.0f, 196.0f);
        g.setColour(duskTheme::ink(*this, knobTrackColour));
        g.drawLine(288.0f, 70.0f, 288.0f, 250.0f, 1.0f);
    }
    else if (mainView == MainView::designer)
    {
        drawControlPanel(18.0f, 62.0f, 303.0f, 170.0f);
        drawControlPanel(325.0f, 62.0f, 206.0f, 170.0f);
        drawControlPanel(535.0f, 62.0f, 303.0f, 170.0f);
        drawControlPanel(842.0f, 62.0f, 66.0f, 170.0f);
    }
    else
    {
        drawControlPanel(18.0f, 62.0f, 303.0f, 170.0f);
        drawControlPanel(325.0f, 62.0f, 206.0f, 170.0f);
        drawControlPanel(535.0f, 62.0f, 303.0f, 170.0f);
        drawControlPanel(842.0f, 62.0f, 66.0f, 170.0f);
    }

    const juce::Rectangle<float> typeStrip(
        18.0f, 53.0f, static_cast<float>(designWidth - 36), 7.0f);
    duskTheme::paintColourBar(g, typeStrip, processor.componentPalette());

    if (logoDrawable != nullptr)
        logoDrawable->drawWithin(
            g, renderedLogoBounds(),
            juce::RectanglePlacement::stretchToFit,
            1.0f);
    g.restoreState();
}

void DuskAudioProcessorEditor::resized()
{
    if (zoomTrackingReady)
        processor.setEditorZoomPercent(juce::roundToInt(
            100.0f * static_cast<float>(getWidth())
                / static_cast<float>(designWidth)));
    const int designHeight = activeDesignHeight();
    content.setTransform(juce::AffineTransform());
    content.setBounds(0, 0, designWidth, designHeight);
    const float scale = juce::jmin(
        static_cast<float>(getWidth()) / static_cast<float>(designWidth),
        static_cast<float>(getHeight()) / static_cast<float>(designHeight));
    const float offsetX = 0.5f * (static_cast<float>(getWidth())
        - static_cast<float>(designWidth) * scale);
    const float offsetY = 0.5f * (static_cast<float>(getHeight())
        - static_cast<float>(designHeight) * scale);
    content.setTransform(
        juce::AffineTransform::scale(scale).translated(offsetX, offsetY));

    constexpr int knobWidth = 60;
    constexpr int labelWidth = 70;
    const auto placeDial = [knobWidth, labelWidth](
        Dial* dial, int knobX, int labelY)
    {
        if (dial == nullptr)
            return;
        dial->label.setBounds(
            knobX - (labelWidth - knobWidth) / 2,
            labelY, labelWidth, 13);
        dial->slider.setBounds(knobX, labelY + 13, knobWidth, 57);
    };
    // Four equal Designer cells fit two complete rows around the permanent
    // graph. Abbreviated 10.5 px captions retain their natural width,
    // leaving room for the draggable "::" marker.
    constexpr int designerKnobWidth = 52;
    constexpr int designerKnobHeight = 49;
    constexpr int designerLabelWidth = 75;
    const auto placeDesignerDial = [designerKnobWidth,
                                    designerKnobHeight,
                                    designerLabelWidth](
        Dial* dial, int knobX, int labelY)
    {
        if (dial == nullptr)
            return;
        dial->label.setBounds(
            knobX - (designerLabelWidth - designerKnobWidth) / 2,
            labelY, designerLabelWidth, 13);
        dial->slider.setBounds(
            knobX, labelY + 13, designerKnobWidth, designerKnobHeight);
    };

    placeDial(filter1CutoffDial, 188, 67);
    placeDial(filter1ResonanceDial, 258, 67);
    placeDial(filter1DriveDial, 188, 154);
    placeDial(filter1SlopeDial, 258, 154);
    placeDial(filter1GainDial, 258, 154);
    placeDial(filter2CutoffDial, 705, 67);
    placeDial(filter2ResonanceDial, 775, 67);
    placeDial(filter2DriveDial, 705, 154);
    placeDial(filter2SlopeDial, 775, 154);
    placeDial(filter2GainDial, 775, 154);
    placeDial(filter1CombFrequencyDial, 188, 67);
    placeDial(filter1CombFeedbackDial, 258, 67);
    placeDial(filter1CombDampingDial, 258, 154);
    placeDial(filter2CombFrequencyDial, 705, 67);
    placeDial(filter2CombFeedbackDial, 775, 67);
    placeDial(filter2CombDampingDial, 775, 154);
    placeDial(filter1FormantVowelDial, 188, 67);
    placeDial(filter1FormantShiftDial, 258, 67);
    placeDial(filter1FormantFocusDial, 258, 154);
    placeDial(filter2FormantVowelDial, 705, 67);
    placeDial(filter2FormantShiftDial, 775, 67);
    placeDial(filter2FormantFocusDial, 775, 154);
    placeDial(filter1PhaserFrequencyDial, 188, 67);
    placeDial(filter1PhaserFeedbackDial, 258, 67);
    placeDial(filter1PhaserDepthDial, 258, 154);
    placeDial(filter2PhaserFrequencyDial, 705, 67);
    placeDial(filter2PhaserFeedbackDial, 775, 67);
    placeDial(filter2PhaserDepthDial, 775, 154);
    placeDial(filter1ModalFrequencyDial, 188, 67);
    placeDial(filter1ModalDecayDial, 258, 67);
    placeDial(filter1ModalBodyDial, 258, 154);
    placeDial(filter2ModalFrequencyDial, 705, 67);
    placeDial(filter2ModalDecayDial, 775, 67);
    placeDial(filter2ModalBodyDial, 775, 154);
    placeDial(filter1SpectralCentreDial, 188, 67);
    placeDial(filter1SpectralSpanDial, 258, 67);
    placeDial(filter1SpectralDepthDial, 258, 154);
    placeDial(filter2SpectralCentreDial, 705, 67);
    placeDial(filter2SpectralSpanDial, 775, 67);
    placeDial(filter2SpectralDepthDial, 775, 154);
    placeDesignerDial(filter1ResonanceShapeDial, 30, 89);
    placeDesignerDial(filter1ResonanceLimitDial, 105, 89);
    placeDesignerDial(filter1BassLossDial, 180, 89);
    placeDesignerDial(filter1PoleSpreadDial, 255, 89);
    placeDesignerDial(filter1CoreSaturationDial, 30, 159);
    placeDesignerDial(filter1SaturationAsymmetryDial, 105, 159);
    placeDesignerDial(filter1FeedbackDial, 180, 159);
    placeDesignerDial(filter1FeedbackLimitDial, 255, 159);
    placeDesignerDial(filter1LadderStageSaturationDial, 30, 89);
    placeDesignerDial(filter1LadderFeedbackSaturationDial, 105, 89);
    placeDesignerDial(filter1LadderResonanceCompensationDial, 180, 89);
    placeDesignerDial(filter1OtaCellDriveDial, 30, 89);
    placeDesignerDial(filter1OtaFeedbackDampingDial, 105, 89);
    placeDesignerDial(filter1OtaResonanceCompensationDial, 180, 89);
    placeDesignerDial(filter1CombFineTuneDial, 30, 89);
    placeDesignerDial(filter1CombPolarityDial, 105, 89);
    placeDesignerDial(filter1CombStereoSpreadDial, 180, 89);
    placeDesignerDial(filter1CombDispersionDial, 30, 159);
    placeDesignerDial(filter1CombLoopSaturationDial, 105, 159);
    placeDesignerDial(filter1CombFeedbackLimitDial, 180, 159);
    placeDesignerDial(filter1FormantOneLevelDial, 30, 89);
    placeDesignerDial(filter1FormantTwoLevelDial, 105, 89);
    placeDesignerDial(filter1FormantThreeLevelDial, 180, 89);
    placeDesignerDial(filter1FormantBandwidthDial, 30, 159);
    placeDesignerDial(filter1FormantSpreadDial, 105, 159);
    placeDesignerDial(filter1FormantTiltDial, 180, 159);
    placeDesignerDial(filter1PhaserStagesDial, 30, 89);
    placeDesignerDial(filter1PhaserSpreadDial, 105, 89);
    placeDesignerDial(filter1PhaserSkewDial, 180, 89);
    placeDesignerDial(filter1PhaserDampingDial, 30, 159);
    placeDesignerDial(filter1PhaserStageSaturationDial, 105, 159);
    placeDesignerDial(filter1PhaserStereoDial, 180, 159);
    placeDesignerDial(filter1ModalModesDial, 30, 89);
    placeDesignerDial(filter1ModalRatioDial, 105, 89);
    placeDesignerDial(filter1ModalInharmonicityDial, 180, 89);
    placeDesignerDial(filter1ModalDecayTiltDial, 30, 159);
    placeDesignerDial(filter1ModalDampingDial, 105, 159);
    placeDesignerDial(filter1ModalExcitationDial, 180, 159);
    placeDesignerDial(filter1SallenKeyQCurveDial, 30, 89);
    placeDesignerDial(filter1SallenKeyCellGainDial, 105, 89);
    placeDesignerDial(filter1SallenKeyStageCouplingDial, 180, 89);
    placeDesignerDial(filter1SallenKeyComponentVariationDial, 30, 159);
    placeDesignerDial(filter1SallenKeyOpAmpSaturationDial, 105, 159);
    placeDesignerDial(filter1SallenKeyHighFrequencyDampingDial, 180, 159);
    placeDesignerDial(filter1DiodeLadderSaturationDial, 30, 89);
    placeDesignerDial(filter1DiodeLadderFeedbackClipDial, 105, 89);
    placeDesignerDial(filter1DiodeLadderBiasDial, 180, 89);
    placeDesignerDial(filter1DiodeLadderStageTiltDial, 30, 159);
    placeDesignerDial(filter1DiodeLadderResonanceLossDial, 105, 159);
    placeDesignerDial(filter1DiodeLadderResonanceCompensationDial, 180, 159);
    placeDesignerDial(filter1SteinerDiodeDriveDial, 30, 89);
    placeDesignerDial(filter1SteinerFeedbackClipDial, 105, 89);
    placeDesignerDial(filter1SteinerBiasDial, 180, 89);
    placeDesignerDial(filter1SteinerPoleSpreadDial, 30, 159);
    placeDesignerDial(filter1SteinerResonanceCurveDial, 105, 159);
    placeDesignerDial(filter1SteinerResonanceCompensationDial, 180, 159);
    placeDesignerDial(filter1VactrolRiseDial, 30, 89);
    placeDesignerDial(filter1VactrolFallDial, 105, 89);
    placeDesignerDial(filter1VactrolMemoryDial, 180, 89);
    placeDesignerDial(filter1VactrolLevelCouplingDial, 30, 159);
    placeDesignerDial(filter1VactrolWarmthDial, 105, 159);
    placeDesignerDial(filter1VactrolBleedDial, 180, 159);
    placeDesignerDial(filter1Korg35ChipDriveDial, 30, 89);
    placeDesignerDial(filter1Korg35FeedbackClipDial, 105, 89);
    placeDesignerDial(filter1Korg35BiasDial, 180, 89);
    placeDesignerDial(filter1Korg35FeedbackToneDial, 30, 159);
    placeDesignerDial(filter1Korg35BassLossDial, 105, 159);
    placeDesignerDial(filter1Korg35ResonanceCompensationDial, 180, 159);
    placeDesignerDial(filter1SpectralBandsDial, 30, 89);
    placeDesignerDial(filter1SpectralWidthDial, 105, 89);
    placeDesignerDial(filter1SpectralPatternDial, 180, 89);
    placeDesignerDial(filter1SpectralShiftDial, 30, 159);
    placeDesignerDial(filter1SpectralContrastDial, 105, 159);
    placeDesignerDial(filter1SpectralTiltDial, 180, 159);
    placeDesignerDial(filter2ResonanceShapeDial, 547, 89);
    placeDesignerDial(filter2ResonanceLimitDial, 622, 89);
    placeDesignerDial(filter2BassLossDial, 697, 89);
    placeDesignerDial(filter2PoleSpreadDial, 772, 89);
    placeDesignerDial(filter2CoreSaturationDial, 547, 159);
    placeDesignerDial(filter2SaturationAsymmetryDial, 622, 159);
    placeDesignerDial(filter2FeedbackDial, 697, 159);
    placeDesignerDial(filter2FeedbackLimitDial, 772, 159);
    placeDesignerDial(filter2LadderStageSaturationDial, 547, 89);
    placeDesignerDial(filter2LadderFeedbackSaturationDial, 622, 89);
    placeDesignerDial(filter2LadderResonanceCompensationDial, 697, 89);
    placeDesignerDial(filter2OtaCellDriveDial, 547, 89);
    placeDesignerDial(filter2OtaFeedbackDampingDial, 622, 89);
    placeDesignerDial(filter2OtaResonanceCompensationDial, 697, 89);
    placeDesignerDial(filter2CombFineTuneDial, 547, 89);
    placeDesignerDial(filter2CombPolarityDial, 622, 89);
    placeDesignerDial(filter2CombStereoSpreadDial, 697, 89);
    placeDesignerDial(filter2CombDispersionDial, 547, 159);
    placeDesignerDial(filter2CombLoopSaturationDial, 622, 159);
    placeDesignerDial(filter2CombFeedbackLimitDial, 697, 159);
    placeDesignerDial(filter2FormantOneLevelDial, 547, 89);
    placeDesignerDial(filter2FormantTwoLevelDial, 622, 89);
    placeDesignerDial(filter2FormantThreeLevelDial, 697, 89);
    placeDesignerDial(filter2FormantBandwidthDial, 547, 159);
    placeDesignerDial(filter2FormantSpreadDial, 622, 159);
    placeDesignerDial(filter2FormantTiltDial, 697, 159);
    placeDesignerDial(filter2PhaserStagesDial, 547, 89);
    placeDesignerDial(filter2PhaserSpreadDial, 622, 89);
    placeDesignerDial(filter2PhaserSkewDial, 697, 89);
    placeDesignerDial(filter2PhaserDampingDial, 547, 159);
    placeDesignerDial(filter2PhaserStageSaturationDial, 622, 159);
    placeDesignerDial(filter2PhaserStereoDial, 697, 159);
    placeDesignerDial(filter2ModalModesDial, 547, 89);
    placeDesignerDial(filter2ModalRatioDial, 622, 89);
    placeDesignerDial(filter2ModalInharmonicityDial, 697, 89);
    placeDesignerDial(filter2ModalDecayTiltDial, 547, 159);
    placeDesignerDial(filter2ModalDampingDial, 622, 159);
    placeDesignerDial(filter2ModalExcitationDial, 697, 159);
    placeDesignerDial(filter2SallenKeyQCurveDial, 547, 89);
    placeDesignerDial(filter2SallenKeyCellGainDial, 622, 89);
    placeDesignerDial(filter2SallenKeyStageCouplingDial, 697, 89);
    placeDesignerDial(filter2SallenKeyComponentVariationDial, 547, 159);
    placeDesignerDial(filter2SallenKeyOpAmpSaturationDial, 622, 159);
    placeDesignerDial(filter2SallenKeyHighFrequencyDampingDial, 697, 159);
    placeDesignerDial(filter2DiodeLadderSaturationDial, 547, 89);
    placeDesignerDial(filter2DiodeLadderFeedbackClipDial, 622, 89);
    placeDesignerDial(filter2DiodeLadderBiasDial, 697, 89);
    placeDesignerDial(filter2DiodeLadderStageTiltDial, 547, 159);
    placeDesignerDial(filter2DiodeLadderResonanceLossDial, 622, 159);
    placeDesignerDial(filter2DiodeLadderResonanceCompensationDial, 697, 159);
    placeDesignerDial(filter2SteinerDiodeDriveDial, 547, 89);
    placeDesignerDial(filter2SteinerFeedbackClipDial, 622, 89);
    placeDesignerDial(filter2SteinerBiasDial, 697, 89);
    placeDesignerDial(filter2SteinerPoleSpreadDial, 547, 159);
    placeDesignerDial(filter2SteinerResonanceCurveDial, 622, 159);
    placeDesignerDial(filter2SteinerResonanceCompensationDial, 697, 159);
    placeDesignerDial(filter2VactrolRiseDial, 547, 89);
    placeDesignerDial(filter2VactrolFallDial, 622, 89);
    placeDesignerDial(filter2VactrolMemoryDial, 697, 89);
    placeDesignerDial(filter2VactrolLevelCouplingDial, 547, 159);
    placeDesignerDial(filter2VactrolWarmthDial, 622, 159);
    placeDesignerDial(filter2VactrolBleedDial, 697, 159);
    placeDesignerDial(filter2Korg35ChipDriveDial, 547, 89);
    placeDesignerDial(filter2Korg35FeedbackClipDial, 622, 89);
    placeDesignerDial(filter2Korg35BiasDial, 697, 89);
    placeDesignerDial(filter2Korg35FeedbackToneDial, 547, 159);
    placeDesignerDial(filter2Korg35BassLossDial, 622, 159);
    placeDesignerDial(filter2Korg35ResonanceCompensationDial, 697, 159);
    placeDesignerDial(filter2SpectralBandsDial, 547, 89);
    placeDesignerDial(filter2SpectralWidthDial, 622, 89);
    placeDesignerDial(filter2SpectralPatternDial, 697, 89);
    placeDesignerDial(filter2SpectralShiftDial, 547, 159);
    placeDesignerDial(filter2SpectralContrastDial, 622, 159);
    placeDesignerDial(filter2SpectralTiltDial, 697, 159);
    placeDial(mixDial, 845, 67);
    placeDial(outputDial, 845, 154);

    logoMenuButton.setBounds(renderedLogoBounds().toNearestInt());
    versionLabel.setBounds(designWidth - 54, 2, 54, 12);
    filterViewButton.setBounds(318, 9, 114, 18);
    designerViewButton.setBounds(318, 25, 114, 18);
    viewSwitcherButton.setBounds(317, 8, 118, 36);
    swapFiltersButton.setBounds(453, 13, 26, 26);
    routingLabel.setBounds(503, 2, 110, 12);
    routingBox.setBounds(503, 16, 110, 26);
    currentPresetLabel.setBounds(627, 13, 96, 26);
    previousPresetButton.setBounds(723, 13, 21, 26);
    nextPresetButton.setBounds(744, 13, 21, 26);
    presetBrowserButton.setBounds(771, 13, 26, 26);
    componentThemeButton.setBounds(
        presetBrowserButton.getRight() + 6,
        presetBrowserButton.getY(),
        presetBrowserButton.getWidth(),
        presetBrowserButton.getHeight());
    if (themeDial != nullptr)
    {
        themeDial->label.setBounds(designWidth - 103, 2, 58, 12);
        themeDial->slider.setBounds(designWidth - 88, 16, 30, 30);
    }
    if (browserMixDial != nullptr)
    {
        browserMixDial->label.setBounds(designWidth - 103, 2, 58, 12);
        browserMixDial->slider.setBounds(designWidth - 88, 16, 30, 30);
    }
    mixLockButton.setBounds(891, 66, 14, 14);
    bypassButton.setBounds(designWidth - 44, 14, 34, 34);

    filter1PowerButton.setBounds(19, 63, 24, 24);
    filter2PowerButton.setBounds(536, 63, 24, 24);
    const auto architectureUsesTypeIcons = [](int architecture)
    {
        return architecture != static_cast<int>(
                   dusk::architecture::Id::comb)
            && architecture != static_cast<int>(
                   dusk::architecture::Id::formant)
            && architecture != static_cast<int>(
                   dusk::architecture::Id::phaser)
            && architecture != static_cast<int>(
                   dusk::architecture::Id::modal)
            && architecture != static_cast<int>(
                   dusk::architecture::Id::spectralBank);
    };
    const auto layoutFilterSelectors = [&architectureUsesTypeIcons](
        int dropdownX, int gridX, int architecture,
        juce::Label& architectureLabel, SteppedComboBox& architectureBox,
        juce::Label& typeLabel, SteppedComboBox& typeBox,
        std::array<FilterTypeButton, 9>& typeButtons,
        juce::Label& combLabel, SteppedComboBox& combBox,
        std::array<dca::compactRadio::LedLabelToggle, 3>& combButtons,
        juce::Label& distortionLabel, SteppedComboBox& distortionBox,
        juce::Label& placementLabel, SteppedComboBox& placementBox,
        std::array<dca::compactRadio::LedLabelToggle, 3>& placementButtons)
    {
        const bool usesComb = architecture == static_cast<int>(
            dusk::architecture::Id::comb);
        const bool usesTypeIcons = architectureUsesTypeIcons(architecture);
        architectureLabel.setBounds(dropdownX, 67, 90, 12);
        architectureBox.setBounds(dropdownX, 79, 90, 20);
        combBox.setBounds(0, 0, 1, 1);
        distortionLabel.setBounds(dropdownX, 105, 90, 12);
        distortionBox.setBounds(dropdownX, 117, 90, 20);

        typeBox.setBounds(0, 0, 1, 1);
        placementBox.setBounds(0, 0, 1, 1);
        typeLabel.setBounds(gridX, 145, 63, 12);
        constexpr std::array<int, 9> displayOrder
            {{ 0, 1, 2, 3, 4, 7, 5, 8, 6 }};
        for (size_t slot = 0; slot < displayOrder.size(); ++slot)
        {
            const int column = static_cast<int>(slot % 3);
            const int row = static_cast<int>(slot / 3);
            typeButtons[static_cast<size_t>(displayOrder[slot])].setBounds(
                gridX + column * 22, 159 + row * 21, 19, 18);
        }

        combLabel.setBounds(gridX, 145, 66, 12);
        for (size_t index = 0; index < combButtons.size(); ++index)
            combButtons[index].setBounds(
                gridX, 159 + static_cast<int>(index) * 20, 66, 18);

        const bool useCompactPlacementColumn = usesTypeIcons || usesComb;
        const int placementX = useCompactPlacementColumn
            ? dropdownX + 53 : dropdownX;
        const int placementWidth = useCompactPlacementColumn ? 66 : 90;
        placementLabel.setBounds(
            placementX, 145, placementWidth, 12);
        for (size_t index = 0; index < placementButtons.size(); ++index)
            placementButtons[index].setBounds(
                placementX,
                159 + static_cast<int>(index) * 20,
                placementWidth, 18);
    };
    layoutFilterSelectors(
        64, 38, architectureChoiceForFilter(1),
        filter1ArchitectureLabel, filter1ArchitectureBox,
        filter1TypeLabel, filter1TypeBox, filter1TypeButtons,
        filter1CombModeLabel, filter1CombModeBox, filter1CombModeButtons,
        filter1DistortionTypeLabel, filter1DistortionTypeBox,
        filter1DistortionPlacementLabel, filter1DistortionPlacementBox,
        filter1PlacementButtons);
    layoutFilterSelectors(
        581, 555, architectureChoiceForFilter(2),
        filter2ArchitectureLabel, filter2ArchitectureBox,
        filter2TypeLabel, filter2TypeBox, filter2TypeButtons,
        filter2CombModeLabel, filter2CombModeBox, filter2CombModeButtons,
        filter2DistortionTypeLabel, filter2DistortionTypeBox,
        filter2DistortionPlacementLabel, filter2DistortionPlacementBox,
        filter2PlacementButtons);
    responseDisplay.setBounds(333, 70, 190, 154);
    designer1Placeholder.setBounds(47, 66, 103, 13);
    filter1ModelLabel.setBounds(150, 66, 38, 13);
    filter1ModelBox.setBounds(188, 64, 96, 20);
    filter1ModelMenuButton.setBounds(290, 64, 22, 20);
    designer2Placeholder.setBounds(564, 66, 103, 13);
    filter2ModelLabel.setBounds(667, 66, 38, 13);
    filter2ModelBox.setBounds(705, 64, 96, 20);
    filter2ModelMenuButton.setBounds(806, 64, 22, 20);

    presetFolderLabel.setBounds(28, 66, 252, 14);
    presetListLabel.setBounds(298, 66, 544, 14);
    presetFolderTree.setBounds(26, 82, 256, 168);
    presetList.setBounds(296, 82, 548, 168);
    presetSaveButton.setBounds(870, 85, 26, 26);
    presetSaveAsButton.setBounds(870, 130, 26, 26);
    presetOpenFolderButton.setBounds(870, 175, 26, 26);

    information.setBounds(25, 234, 757, 32);
    midiLearnButton.setBounds(790, 236, 26, 26);
    randomButton.setBounds(826, 236, 26, 26);
    sequencerButton.setBounds(presetBrowserOpen ? 855 : 862,
                              presetBrowserOpen ? 220 : 236,
                              46, 26);
    sequencerPowerButton.setBounds(2, 3, 16, 20);
    for (auto& panel : sequencerPanels)
        if (panel != nullptr) panel->setBounds(
            8, collapsedDesignHeight, designWidth - 16,
            expandedDesignHeight - collapsedDesignHeight - 8);

    if (midiLearnOverlay != nullptr)
    {
        midiLearnOverlay->setBounds(content.getLocalBounds());
        if (midiLearnOverlay->isVisible())
            midiLearnOverlay->refresh();
    }

    if (isShowing() && ! presetBrowserOpen
        && getWidth() != observedEditorWidth)
    {
        const int scalePercent = juce::jlimit(
            75, 300, juce::roundToInt(
                100.0f * static_cast<float>(getWidth())
                    / static_cast<float>(designWidth)));
        information.setText(
            "GUI SIZE: " + juce::String(scalePercent) + "%\n"
                + juce::String(getWidth()) + " x "
                + juce::String(getHeight()) + " px",
            juce::dontSendNotification);
    }
}

void DuskAudioProcessorEditor::timerCallback()
{
    restoreLowerPanelView();
    if (componentThemeEditor != nullptr)
        componentThemeEditor->setExternalDialogActive(
            presetChooserActive || modelChooserActive
            || presetOverwriteWindow != nullptr
            || presetDeleteWindow != nullptr
            || presetFolderNameWindow != nullptr
            || (sequencerPanel != nullptr
                && sequencerPanel->isSequenceChooserActive()));
    if (midiLearnOverlay != nullptr && midiLearnOverlay->isVisible())
        midiLearnOverlay->refresh();
    const bool leftKeyDown = isShowing()
        && juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::leftKey);
    const bool rightKeyDown = isShowing()
        && juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::rightKey);
    if (leftKeyDown && ! previousPresetKeyDown)
        stepPreset(-1);
    if (rightKeyDown && ! nextPresetKeyDown)
        stepPreset(1);
    previousPresetKeyDown = leftKeyDown;
    nextPresetKeyDown = rightKeyDown;

    if (isShowing())
    {
        updateFilterControlEnablement();
        updateSequencerTargetHighlights();
        if (sequencerOpen && sequencerPanel != nullptr)
            sequencerPanel->timerTick();
        updateAnimatedParameterDisplays();
    }
    const std::array<int, 2> architectureChoices {
        architectureChoiceForFilter(1), architectureChoiceForFilter(2)
    };
    if (architectureChoices != displayedArchitectureChoices)
    {
        updateArchitectureContext();
        updatePresetBrowserVisibility();
    }
    if (responseDisplay.isShowing())
        responseDisplay.repaint();

    const auto processorPresetFile = processor.getCurrentPresetFile();
    if (processorPresetFile != currentPresetFile)
    {
        const auto root = DuskAudioProcessor::getPresetsDirectory();
        const auto parent = processorPresetFile.getParentDirectory();
        if (processorPresetFile != juce::File()
            && (parent == root || parent.isAChildOf(root)))
        {
            currentPresetFile = processorPresetFile;
            selectedPresetFolder = parent;
        }
        else
            currentPresetFile = juce::File();
        if (presetBrowserOpen)
            rebuildPresetFolderTree();
        else
            updatePresetNavigationDisplay();
    }

    if (observedThemeRevision != processor.themeVisualRevision())
    {
        observedThemeRevision = processor.themeVisualRevision();
        refreshComponentTheme();
        if (componentThemeEditor != nullptr) componentThemeEditor->refresh();
    }

    // A host can restore this instance while its editor remains open.
    const int currentZoom = juce::roundToInt(
        100.0f * static_cast<float>(getWidth())
            / static_cast<float>(designWidth));
    if (processor.getEditorZoomPercent() != currentZoom)
        setZoomPercent(processor.getEditorZoomPercent());

    const int currentWidth = getWidth();
    const double currentTheme = themeDial != nullptr
        ? themeDial->slider.getValue() : 100.0;
    if (currentWidth != observedEditorWidth
        || std::abs(currentTheme - observedThemeValue) > 0.0001)
    {
        observedEditorWidth = currentWidth;
        observedThemeValue = currentTheme;
        stableSettingsTicks = 0;
        settingsDirty = true;
    }
    else if (settingsDirty && ++stableSettingsTicks >= 5)
    {
        saveInterfaceSettings();
        processor.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
        stableSettingsTicks = 0;
        settingsDirty = false;
    }
}

void DuskAudioProcessorEditor::saveInterfaceSettings(
    bool setZoomDefault) const
{
    const auto directory = DuskAudioProcessor::getSettingsDirectory();
    if (! directory.isDirectory() && directory.createDirectory().failed())
        return;
    // Ordinary resizing and unrelated preference writes do not change the
    // global default. Only the explicit menu command does that.
    const int scalePercent = setZoomDefault
        ? processor.getEditorZoomPercent()
        : loadInterfaceSettings().scalePercent;
    const double themePercent = themeDial != nullptr
        ? juce::jlimit(0.0, 100.0, themeDial->slider.getValue()) : 50.0;
    juce::String text;
    const auto mainViewName = mainView == MainView::designer
        ? juce::String("Designer") : juce::String("Filter");
    text << "; Dusk interface settings\r\n"
         << "[GUI]\r\n"
         << "ScalePercent=" << scalePercent << "\r\n"
         << "ThemePercent=" << juce::String(themePercent, 1) << "\r\n"
         << "MainView=" << mainViewName
         << "\r\n"
         << "SequencerOpen=" << (sequencerOpen ? 1 : 0) << "\r\n"
         << "SequencerAnimate="
         << (sequencerPanel != nullptr && sequencerPanel->getAnimate()
                 ? 1 : 0)
         << "\r\n";
    directory.getChildFile("Settings.ini").replaceWithText(text);
}



