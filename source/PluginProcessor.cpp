#include "PluginProcessor.h"
#include "DuskFilterTypes.h"
#include "PluginEditor.h"
#include "InterfaceStateLogic.h"
#include "PresetStateCompatibility.h"
#include <charconv>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace
{
namespace ParameterIds
{
constexpr auto routing = "routing";
constexpr auto filter1Architecture = "filter1Architecture";
constexpr auto filter2Architecture = "filter2Architecture";
constexpr auto filter1Type = "filter1Type";
constexpr auto filter2Type = "filter2Type";
constexpr auto filter1Cutoff = "filter1Cutoff";
constexpr auto filter2Cutoff = "filter2Cutoff";
constexpr auto filter1Resonance = "filter1Resonance";
constexpr auto filter2Resonance = "filter2Resonance";
constexpr auto filter1ResonanceShape = "filter1ResonanceShape";
constexpr auto filter2ResonanceShape = "filter2ResonanceShape";
constexpr auto filter1ResonanceLimit = "filter1ResonanceLimit";
constexpr auto filter2ResonanceLimit = "filter2ResonanceLimit";
constexpr auto filter1BassLoss = "filter1BassLoss";
constexpr auto filter2BassLoss = "filter2BassLoss";
constexpr auto filter1CoreSaturation = "filter1CoreSaturation";
constexpr auto filter2CoreSaturation = "filter2CoreSaturation";
constexpr auto filter1SaturationAsymmetry = "filter1SaturationAsymmetry";
constexpr auto filter2SaturationAsymmetry = "filter2SaturationAsymmetry";
constexpr auto filter1PoleSpread = "filter1PoleSpread";
constexpr auto filter2PoleSpread = "filter2PoleSpread";
constexpr auto filter1Feedback = "filter1Feedback";
constexpr auto filter2Feedback = "filter2Feedback";
constexpr auto filter1FeedbackLimit = "filter1FeedbackLimit";
constexpr auto filter2FeedbackLimit = "filter2FeedbackLimit";
constexpr auto filter1LadderStageSaturation =
    "filter1LadderStageSaturation";
constexpr auto filter2LadderStageSaturation =
    "filter2LadderStageSaturation";
constexpr auto filter1LadderFeedbackSaturation =
    "filter1LadderFeedbackSaturation";
constexpr auto filter2LadderFeedbackSaturation =
    "filter2LadderFeedbackSaturation";
constexpr auto filter1LadderResonanceCompensation =
    "filter1LadderResonanceCompensation";
constexpr auto filter2LadderResonanceCompensation =
    "filter2LadderResonanceCompensation";
constexpr auto filter1OtaCellDrive = "filter1OtaCellDrive";
constexpr auto filter2OtaCellDrive = "filter2OtaCellDrive";
constexpr auto filter1OtaFeedbackDamping = "filter1OtaFeedbackDamping";
constexpr auto filter2OtaFeedbackDamping = "filter2OtaFeedbackDamping";
constexpr auto filter1OtaResonanceCompensation =
    "filter1OtaResonanceCompensation";
constexpr auto filter2OtaResonanceCompensation =
    "filter2OtaResonanceCompensation";
constexpr auto filter1CombMode = "filter1CombMode";
constexpr auto filter2CombMode = "filter2CombMode";
constexpr auto filter1CombFrequency = "filter1CombFrequency";
constexpr auto filter2CombFrequency = "filter2CombFrequency";
constexpr auto filter1CombFeedback = "filter1CombFeedback";
constexpr auto filter2CombFeedback = "filter2CombFeedback";
constexpr auto filter1CombDamping = "filter1CombDamping";
constexpr auto filter2CombDamping = "filter2CombDamping";
constexpr auto filter1CombFineTune = "filter1CombFineTune";
constexpr auto filter2CombFineTune = "filter2CombFineTune";
constexpr auto filter1CombPolarity = "filter1CombPolarity";
constexpr auto filter2CombPolarity = "filter2CombPolarity";
constexpr auto filter1CombStereoSpread = "filter1CombStereoSpread";
constexpr auto filter2CombStereoSpread = "filter2CombStereoSpread";
constexpr auto filter1CombDispersion = "filter1CombDispersion";
constexpr auto filter2CombDispersion = "filter2CombDispersion";
constexpr auto filter1CombLoopSaturation = "filter1CombLoopSaturation";
constexpr auto filter2CombLoopSaturation = "filter2CombLoopSaturation";
constexpr auto filter1CombFeedbackLimit = "filter1CombFeedbackLimit";
constexpr auto filter2CombFeedbackLimit = "filter2CombFeedbackLimit";
constexpr auto filter1FormantVowel = "filter1FormantVowel";
constexpr auto filter2FormantVowel = "filter2FormantVowel";
constexpr auto filter1FormantShift = "filter1FormantShift";
constexpr auto filter2FormantShift = "filter2FormantShift";
constexpr auto filter1FormantFocus = "filter1FormantFocus";
constexpr auto filter2FormantFocus = "filter2FormantFocus";
constexpr auto filter1FormantOneLevel = "filter1FormantOneLevel";
constexpr auto filter2FormantOneLevel = "filter2FormantOneLevel";
constexpr auto filter1FormantTwoLevel = "filter1FormantTwoLevel";
constexpr auto filter2FormantTwoLevel = "filter2FormantTwoLevel";
constexpr auto filter1FormantThreeLevel = "filter1FormantThreeLevel";
constexpr auto filter2FormantThreeLevel = "filter2FormantThreeLevel";
constexpr auto filter1FormantBandwidth = "filter1FormantBandwidth";
constexpr auto filter2FormantBandwidth = "filter2FormantBandwidth";
constexpr auto filter1FormantSpread = "filter1FormantSpread";
constexpr auto filter2FormantSpread = "filter2FormantSpread";
constexpr auto filter1FormantTilt = "filter1FormantTilt";
constexpr auto filter2FormantTilt = "filter2FormantTilt";
constexpr auto filter1PhaserFrequency = "filter1PhaserFrequency";
constexpr auto filter2PhaserFrequency = "filter2PhaserFrequency";
constexpr auto filter1PhaserFeedback = "filter1PhaserFeedback";
constexpr auto filter2PhaserFeedback = "filter2PhaserFeedback";
constexpr auto filter1PhaserDepth = "filter1PhaserDepth";
constexpr auto filter2PhaserDepth = "filter2PhaserDepth";
constexpr auto filter1PhaserStages = "filter1PhaserStages";
constexpr auto filter2PhaserStages = "filter2PhaserStages";
constexpr auto filter1PhaserSpread = "filter1PhaserSpread";
constexpr auto filter2PhaserSpread = "filter2PhaserSpread";
constexpr auto filter1PhaserSkew = "filter1PhaserSkew";
constexpr auto filter2PhaserSkew = "filter2PhaserSkew";
constexpr auto filter1PhaserDamping = "filter1PhaserDamping";
constexpr auto filter2PhaserDamping = "filter2PhaserDamping";
constexpr auto filter1PhaserStageSaturation =
    "filter1PhaserStageSaturation";
constexpr auto filter2PhaserStageSaturation =
    "filter2PhaserStageSaturation";
constexpr auto filter1PhaserStereo = "filter1PhaserStereo";
constexpr auto filter2PhaserStereo = "filter2PhaserStereo";
constexpr auto filter1ModalFrequency = "filter1ModalFrequency";
constexpr auto filter2ModalFrequency = "filter2ModalFrequency";
constexpr auto filter1ModalDecay = "filter1ModalDecay";
constexpr auto filter2ModalDecay = "filter2ModalDecay";
constexpr auto filter1ModalBody = "filter1ModalBody";
constexpr auto filter2ModalBody = "filter2ModalBody";
constexpr auto filter1ModalModes = "filter1ModalModes";
constexpr auto filter2ModalModes = "filter2ModalModes";
constexpr auto filter1ModalRatio = "filter1ModalRatio";
constexpr auto filter2ModalRatio = "filter2ModalRatio";
constexpr auto filter1ModalInharmonicity = "filter1ModalInharmonicity";
constexpr auto filter2ModalInharmonicity = "filter2ModalInharmonicity";
constexpr auto filter1ModalDecayTilt = "filter1ModalDecayTilt";
constexpr auto filter2ModalDecayTilt = "filter2ModalDecayTilt";
constexpr auto filter1ModalDamping = "filter1ModalDamping";
constexpr auto filter2ModalDamping = "filter2ModalDamping";
constexpr auto filter1ModalExcitation = "filter1ModalExcitation";
constexpr auto filter2ModalExcitation = "filter2ModalExcitation";
constexpr auto filter1SallenKeyQCurve = "filter1SallenKeyQCurve";
constexpr auto filter2SallenKeyQCurve = "filter2SallenKeyQCurve";
constexpr auto filter1SallenKeyCellGain = "filter1SallenKeyCellGain";
constexpr auto filter2SallenKeyCellGain = "filter2SallenKeyCellGain";
constexpr auto filter1SallenKeyStageCoupling =
    "filter1SallenKeyStageCoupling";
constexpr auto filter2SallenKeyStageCoupling =
    "filter2SallenKeyStageCoupling";
constexpr auto filter1SallenKeyComponentVariation =
    "filter1SallenKeyComponentVariation";
constexpr auto filter2SallenKeyComponentVariation =
    "filter2SallenKeyComponentVariation";
constexpr auto filter1SallenKeyOpAmpSaturation =
    "filter1SallenKeyOpAmpSaturation";
constexpr auto filter2SallenKeyOpAmpSaturation =
    "filter2SallenKeyOpAmpSaturation";
constexpr auto filter1SallenKeyHighFrequencyDamping =
    "filter1SallenKeyHighFrequencyDamping";
constexpr auto filter2SallenKeyHighFrequencyDamping =
    "filter2SallenKeyHighFrequencyDamping";
constexpr auto filter1DiodeLadderSaturation =
    "filter1DiodeLadderSaturation";
constexpr auto filter2DiodeLadderSaturation =
    "filter2DiodeLadderSaturation";
constexpr auto filter1DiodeLadderFeedbackClip =
    "filter1DiodeLadderFeedbackClip";
constexpr auto filter2DiodeLadderFeedbackClip =
    "filter2DiodeLadderFeedbackClip";
constexpr auto filter1DiodeLadderBias = "filter1DiodeLadderBias";
constexpr auto filter2DiodeLadderBias = "filter2DiodeLadderBias";
constexpr auto filter1DiodeLadderStageTilt =
    "filter1DiodeLadderStageTilt";
constexpr auto filter2DiodeLadderStageTilt =
    "filter2DiodeLadderStageTilt";
constexpr auto filter1DiodeLadderResonanceLoss =
    "filter1DiodeLadderResonanceLoss";
constexpr auto filter2DiodeLadderResonanceLoss =
    "filter2DiodeLadderResonanceLoss";
constexpr auto filter1DiodeLadderResonanceCompensation =
    "filter1DiodeLadderResonanceCompensation";
constexpr auto filter2DiodeLadderResonanceCompensation =
    "filter2DiodeLadderResonanceCompensation";
constexpr auto filter1Gain = "filter1Gain";
constexpr auto filter2Gain = "filter2Gain";
constexpr auto filter1SteinerDiodeDrive = "filter1SteinerDiodeDrive";
constexpr auto filter2SteinerDiodeDrive = "filter2SteinerDiodeDrive";
constexpr auto filter1SteinerFeedbackClip = "filter1SteinerFeedbackClip";
constexpr auto filter2SteinerFeedbackClip = "filter2SteinerFeedbackClip";
constexpr auto filter1SteinerBias = "filter1SteinerBias";
constexpr auto filter2SteinerBias = "filter2SteinerBias";
constexpr auto filter1SteinerPoleSpread = "filter1SteinerPoleSpread";
constexpr auto filter2SteinerPoleSpread = "filter2SteinerPoleSpread";
constexpr auto filter1SteinerResonanceCurve =
    "filter1SteinerResonanceCurve";
constexpr auto filter2SteinerResonanceCurve =
    "filter2SteinerResonanceCurve";
constexpr auto filter1SteinerResonanceCompensation =
    "filter1SteinerResonanceCompensation";
constexpr auto filter2SteinerResonanceCompensation =
    "filter2SteinerResonanceCompensation";
constexpr auto filter1VactrolRise = "filter1VactrolRise";
constexpr auto filter2VactrolRise = "filter2VactrolRise";
constexpr auto filter1VactrolFall = "filter1VactrolFall";
constexpr auto filter2VactrolFall = "filter2VactrolFall";
constexpr auto filter1VactrolMemory = "filter1VactrolMemory";
constexpr auto filter2VactrolMemory = "filter2VactrolMemory";
constexpr auto filter1VactrolLevelCoupling = "filter1VactrolLevelCoupling";
constexpr auto filter2VactrolLevelCoupling = "filter2VactrolLevelCoupling";
constexpr auto filter1VactrolWarmth = "filter1VactrolWarmth";
constexpr auto filter2VactrolWarmth = "filter2VactrolWarmth";
constexpr auto filter1VactrolBleed = "filter1VactrolBleed";
constexpr auto filter2VactrolBleed = "filter2VactrolBleed";
constexpr auto filter1Korg35ChipDrive = "filter1Korg35ChipDrive";
constexpr auto filter2Korg35ChipDrive = "filter2Korg35ChipDrive";
constexpr auto filter1Korg35FeedbackClip = "filter1Korg35FeedbackClip";
constexpr auto filter2Korg35FeedbackClip = "filter2Korg35FeedbackClip";
constexpr auto filter1Korg35Bias = "filter1Korg35Bias";
constexpr auto filter2Korg35Bias = "filter2Korg35Bias";
constexpr auto filter1Korg35FeedbackTone = "filter1Korg35FeedbackTone";
constexpr auto filter2Korg35FeedbackTone = "filter2Korg35FeedbackTone";
constexpr auto filter1Korg35BassLoss = "filter1Korg35BassLoss";
constexpr auto filter2Korg35BassLoss = "filter2Korg35BassLoss";
constexpr auto filter1Korg35ResonanceCompensation =
    "filter1Korg35ResonanceCompensation";
constexpr auto filter2Korg35ResonanceCompensation =
    "filter2Korg35ResonanceCompensation";
constexpr auto filter1SpectralCentre = "filter1SpectralCentre";
constexpr auto filter2SpectralCentre = "filter2SpectralCentre";
constexpr auto filter1SpectralSpan = "filter1SpectralSpan";
constexpr auto filter2SpectralSpan = "filter2SpectralSpan";
constexpr auto filter1SpectralDepth = "filter1SpectralDepth";
constexpr auto filter2SpectralDepth = "filter2SpectralDepth";
constexpr auto filter1SpectralBands = "filter1SpectralBands";
constexpr auto filter2SpectralBands = "filter2SpectralBands";
constexpr auto filter1SpectralWidth = "filter1SpectralWidth";
constexpr auto filter2SpectralWidth = "filter2SpectralWidth";
constexpr auto filter1SpectralPattern = "filter1SpectralPattern";
constexpr auto filter2SpectralPattern = "filter2SpectralPattern";
constexpr auto filter1SpectralShift = "filter1SpectralShift";
constexpr auto filter2SpectralShift = "filter2SpectralShift";
constexpr auto filter1SpectralContrast = "filter1SpectralContrast";
constexpr auto filter2SpectralContrast = "filter2SpectralContrast";
constexpr auto filter1SpectralTilt = "filter1SpectralTilt";
constexpr auto filter2SpectralTilt = "filter2SpectralTilt";
constexpr auto filter1Slope = "filter1Slope";
constexpr auto filter2Slope = "filter2Slope";
constexpr auto filter1Enabled = "filter1Enabled";
constexpr auto filter2Enabled = "filter2Enabled";
constexpr auto filter1DistortionType = "filter1DistortionType";
constexpr auto filter2DistortionType = "filter2DistortionType";
constexpr auto filter1Drive = "filter1Drive";
constexpr auto filter2Drive = "filter2Drive";
constexpr auto filter1DistortionPlacement = "filter1DistortionPlacement";
constexpr auto filter2DistortionPlacement = "filter2DistortionPlacement";
constexpr auto mix = "mix";
constexpr auto output = "output";
constexpr auto bypass = "bypass";
}

constexpr float smoothingSeconds = 0.020f;
constexpr float nonlinearSmoothingSeconds = 0.050f;
constexpr float combFrequencySmoothingSeconds = 0.085f;
constexpr float maximumDriveGain = 16.0f;
constexpr int externalDistortionStateBank = 0;
constexpr int cleanInternalDistortionStateBank = 1;
constexpr int ladderInternalDistortionStateBank = 2;
constexpr int otaInternalDistortionStateBank = 3;

constexpr std::array<int, 17> distortionAlgorithmForSortedChoice
{
    // Amp, Asym, Bumpy, Comb, Crackle, Fresh, Fuzz, Hard Clip,
    // Lightning, Pixelated, Razor, Rectify, Samurai, Saturation,
    // Soft Clip, Stressed, Tube.
    6, 8, 7, 11, 4, 14, 16, 15, 5,
    10, 9, 3, 13, 1, 0, 12, 2
};



template <typename Float>
Float shapedResonance(Float resonance, Float shape) noexcept
{
    const auto safeResonance = juce::jlimit(
        static_cast<Float>(0), static_cast<Float>(1), resonance);
    const auto safeShape = juce::jlimit(
        static_cast<Float>(-1), static_cast<Float>(1), shape);
    const auto exponent = std::pow(static_cast<Float>(8), -safeShape);
    return std::pow(safeResonance, exponent);
}

template <typename Float>
Float upperRangeCharacter(Float amount) noexcept
{
    const auto safeAmount = juce::jlimit(
        static_cast<Float>(0), static_cast<Float>(1), amount);
    return std::pow(safeAmount, static_cast<Float>(1.5));
}

float onePoleCoefficient(float cutoffHz, double sampleRate) noexcept
{
    const auto safeRate = juce::jmax(1.0, sampleRate);
    const auto safeCutoff = juce::jlimit(
        1.0f, static_cast<float>(safeRate * 0.45), cutoffHz);
    return std::exp(-juce::MathConstants<float>::twoPi * safeCutoff
                    / static_cast<float>(safeRate));
}

bool isSequencerNudge(const juce::String& id)
{
    return dusk::sequencer::baseId(id) == "sequencerStepNudge" || id == "sequencerGateNudge";
}
}

int DuskAudioProcessor::distortionAlgorithmForChoice(int choice) noexcept
{
    const auto index = static_cast<size_t>(juce::jlimit(
        0, static_cast<int>(distortionAlgorithmForSortedChoice.size()) - 1,
        choice));
    return distortionAlgorithmForSortedChoice[index];
}

DuskAudioProcessor::DuskAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "DuskParameters", createParameterLayout())
{
    bindParameterPointers();
    for (auto& point : envHistory) point.store(0,std::memory_order_relaxed);
    for (auto& value : sequencerAnimatedNormalised)
        value.store(-1.0f, std::memory_order_relaxed);
    parameters.state.setProperty("schemaVersion", stateSchemaVersion, nullptr);
    // Factory INIT restores the artwork/gradient blend to its neutral position.
    parameters.state.setProperty("themePercent", 50.0, nullptr);
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
        parameters.state.setProperty("waveform" + juce::String(bank + 1),
            static_cast<int>(dusk::sequencer::Waveform::sine), nullptr);
    factoryParameterState = parameters.copyState();
    setSavedParameterState(parameters.copyState());
    getSettingsDirectory().createDirectory();
    themeSettings = getSettingsDirectory();
    if (themeSettings.createDirectory().failed()
        || ! themeSettings.hasWriteAccess())
    {
        themeSettings = juce::File::getSpecialLocation(
            juce::File::userApplicationDataDirectory)
                .getChildFile("Dead Channel Audio")
                .getChildFile(juce::String(JucePlugin_Name) + "_Data")
                .getChildFile("Settings");
    }
    themeSettings.createDirectory();
    duskTheme::readTheme(themeSettings.getChildFile("Theme.xml"),
                         componentColours);
    if (componentColours.themePercent) syncThemeVisualState();
    getPresetsDirectory().createDirectory();
    const auto initFolder = getPresetsDirectory().getChildFile("Default");
    const auto initFile = initFolder.getChildFile("INIT.duskpreset");
    if (initFolder.createDirectory().wasOk() && !initFile.exists())
    {
        auto initialState = factoryParameterState.createCopy();
        initialState.removeProperty("currentPresetPath", nullptr);
        if (const auto xml = initialState.createXml())
        {
            const juce::TemporaryFile temporary(initFile);
            if (temporary.getFile().replaceWithText(xml->toString()) && !initFile.exists())
                temporary.overwriteTargetFileWithTemporary();
        }
    }
    getSequencesDirectory().createDirectory();
    getModelsDirectory().createDirectory();
    loadDefaultInterfacePreferences();
    setSavedParameterState(parameters.copyState());
    for (auto& event : midiIncoming)
        event.store(0, std::memory_order_relaxed);
    for (auto& first : midiFirstValue)
        first.store(0, std::memory_order_relaxed);
    updateMidiCapture();
}

DuskAudioProcessor::~DuskAudioProcessor()
{
    midiCaptureEnabled.store(false, std::memory_order_release);
    stopTimer();
}

void DuskAudioProcessor::writeMidiMappingsToState(juce::ValueTree& state) const
{
    const juce::ScopedLock lock(midiStateLock);
    // Only the DAW state copy receives this child; it never enters APVTS.
    juce::ValueTree mappings { "MidiLearnMappings" };
    for (int cc = 0; cc < midiCCCount; ++cc)
    {
        const auto& id = midiMapping[static_cast<std::size_t>(cc)];
        if (id.isEmpty()) continue;
        juce::ValueTree entry { "Mapping" };
        entry.setProperty("cc", cc, nullptr);
        entry.setProperty("target", id, nullptr);
        mappings.appendChild(entry, nullptr);
    }
    state.appendChild(mappings, nullptr);
}

void DuskAudioProcessor::restoreMidiMappingsFromState(juce::ValueTree& state)
{
    const juce::ScopedLock lock(midiStateLock);
    const auto mappings = state.getChildWithName("MidiLearnMappings");
    // Replace, never merge. A project saved before this feature has no map.
    midiMapping.fill(juce::String());
    if (mappings.isValid())
    {
        for (int i = 0; i < mappings.getNumChildren(); ++i)
        {
            const auto entry = mappings.getChild(i);
            if (!entry.hasType("Mapping")) continue;
            auto id = entry.getProperty("target").toString();
            if (id == "sequencerWaveformAction") id = "sequencerWaveform";
            if (id == "sequencerUserWaveformAction") id = "sequencerUserSequence";
            const auto ccText = entry.getProperty("cc").toString();
            if (id.isEmpty() || !isMidiLearnTarget(id) || ccText.isEmpty()
                || ccText.length() > 3 || !ccText.containsOnly("0123456789")) continue;
            const int cc = ccText.getIntValue();
            if (cc < 0 || cc >= midiCCCount) continue;
            for (auto& mapped : midiMapping) if (mapped == id) mapped.clear();
            midiMapping[static_cast<std::size_t>(cc)] = id;
        }
    }
    // Strip all instance-only children before replacing the parameter tree.
    for (int i = state.getNumChildren(); --i >= 0;)
        if (state.getChild(i).hasType("MidiLearnMappings"))
            state.removeChild(i, nullptr);
    midiArmedId.clear();
    midiArmAfter = 0;
    midiLastDrained = 0;
    midiConsumed.fill(0);
    midiCaptureGeneration.fetch_add(1, std::memory_order_release);
    updateMidiCapture();
}

void DuskAudioProcessor::notifyMidiMappingChanged()
{
    // Mapping edits are non-parameter project changes, even when the learned
    // control value itself does not change. Let the host mark its state dirty.
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

int DuskAudioProcessor::getMidiLearnCC(const juce::String& id) const
{
    const juce::ScopedLock lock(midiStateLock);
    if (id.isEmpty()) return -1;
    for (int cc = 0; cc < midiCCCount; ++cc)
        if (midiMapping[static_cast<std::size_t>(cc)] == id) return cc;
    return -1;
}

void DuskAudioProcessor::updateMidiCapture()
{
    const bool needed = midiArmedId.isNotEmpty() || std::any_of(midiMapping.begin(), midiMapping.end(),
        [](const juce::String& id) { return id.isNotEmpty(); });
    midiCaptureEnabled.store(needed, std::memory_order_release);
    if (needed) { if (!isTimerRunning()) startTimerHz(60); }
    else stopTimer();
}

void DuskAudioProcessor::armMidiLearn(const juce::String& id)
{
    const juce::ScopedLock lock(midiStateLock);
    if (!isMidiLearnTarget(id)) return;
    midiArmAfter = midiLatest.load(std::memory_order_acquire) >> 14;
    midiArmedId = id;
    updateMidiCapture();
}

void DuskAudioProcessor::cancelMidiLearn()
{
    const juce::ScopedLock lock(midiStateLock);
    midiArmedId.clear();
    updateMidiCapture();
}

void DuskAudioProcessor::clearMidiLearn(const juce::String& id)
{
    bool changed = false;
    {
        const juce::ScopedLock lock(midiStateLock);
        if (midiArmedId == id) midiArmedId.clear();
        const int cc = getMidiLearnCC(id);
        if (cc >= 0)
        {
            midiMapping[static_cast<std::size_t>(cc)].clear();
            changed = true;
        }
        updateMidiCapture();
    }
    if (changed) notifyMidiMappingChanged();
}

void DuskAudioProcessor::captureMidiCC(const juce::MidiBuffer& midi) noexcept
{
    if (!midiCaptureEnabled.load(std::memory_order_acquire)) return;
    const auto generation = midiCaptureGeneration.load(std::memory_order_acquire);
    if (midiCaptureAcknowledged.load(std::memory_order_relaxed) != generation)
    {
        // Only the producer resets its own mailboxes. Preserve the monotonic
        // serial so arming during a state restore also remains well defined.
        for (auto& event : midiIncoming) event.store(0, std::memory_order_relaxed);
        for (auto& first : midiFirstValue) first.store(0, std::memory_order_relaxed);
        midiLatest.store(0, std::memory_order_relaxed);
        midiCaptureAcknowledged.store(generation, std::memory_order_release);
    }
    for (const auto event : midi)
    {
        if (event.numBytes != 3 || (event.data[0] & 0xf0) != 0xb0) continue;
        const int cc = event.data[1] & 0x7f;
        if (cc >= midiCCCount) continue;
        const int value = event.data[2] & 0x7f;
        const auto index = static_cast<std::size_t>(cc);
        if (midiIncoming[index].load(std::memory_order_relaxed) == 0)
            midiFirstValue[index].store(value, std::memory_order_relaxed);
        const auto packed = (++midiSerial << 14) | (static_cast<std::uint64_t>(cc) << 7)
            | static_cast<std::uint64_t>(value);
        midiIncoming[static_cast<std::size_t>(cc)].store(packed, std::memory_order_release);
        midiLatest.store(packed, std::memory_order_release);
    }
}

void DuskAudioProcessor::timerCallback()
{
    bool mappingChanged = false;
    {
        const juce::ScopedLock lock(midiStateLock);
        if (midiCaptureAcknowledged.load(std::memory_order_acquire)
            != midiCaptureGeneration.load(std::memory_order_acquire)) return;
        const auto latest = midiLatest.load(std::memory_order_acquire);
        if (latest == midiLastDrained) return;
        midiLastDrained = latest;
        if (midiArmedId.isNotEmpty() && (latest >> 14) > midiArmAfter)
        {
            const auto cc = static_cast<std::size_t>((latest >> 7) & 0x7f);
            if (cc < midiMapping.size())
            {
                for (std::size_t i = 0; i < midiMapping.size(); ++i)
                {
                    if (midiMapping[i] != midiArmedId) continue;
                    midiMapping[i].clear();
                }
                mappingChanged = true;
                midiMapping[cc] = midiArmedId;
                midiArmedId.clear();
                // The learning gesture sets the starting position without moving
                // the pattern. Subsequent messages use their exact signed change.
                if (isSequencerNudge(midiMapping[cc]))
                    midiConsumed[cc] = latest;
                else
                    // Preserve the existing behaviour for absolute controls.
                    dispatchMidiValue(midiMapping[cc], static_cast<int>(latest & 0x7f));
            }
        }
        for (std::size_t cc = 0; cc < midiIncoming.size(); ++cc)
        {
            const auto event = midiIncoming[cc].load(std::memory_order_acquire);
            const auto previous = midiConsumed[cc];
            if (event == previous) continue;
            midiConsumed[cc] = event;
            if (isSequencerNudge(midiMapping[cc]))
            {
                // Absolute differences telescope: intermediate positions can be
                // coalesced without losing any net circular displacement.
                const int before = previous == 0
                    ? midiFirstValue[cc].load(std::memory_order_relaxed)
                    : static_cast<int>(previous & 0x7f);
                const int shift = dca::interfaceState::absoluteNudgeDelta(
                    before, static_cast<int>(event & 0x7f));
                if (shift != 0)
                    nudgeSequencerPattern(midiMapping[cc] == "sequencerGateNudge", shift, dusk::sequencer::bankForId(midiMapping[cc]));
                continue;
            }
            if (midiMapping[cc].isEmpty()) continue;
            dispatchMidiValue(midiMapping[cc], static_cast<int>(event & 0x7f));
        }
    }
    if (mappingChanged) notifyMidiMappingChanged();
}

bool DuskAudioProcessor::isMidiLearnTarget(const juce::String& id) const
{
    if (dusk::sequencer::isTargetAssignmentId(id)) return false;
    return dusk::sequencer::baseId(id) == "sequencerWaveform" || dusk::sequencer::baseId(id) == "sequencerUserSequence"
        || isSequencerNudge(id) || parameters.getParameter(id) != nullptr;
}

// Called only on the message thread, by either the editor arrows or MIDI.
void DuskAudioProcessor::nudgeSequencerPattern(bool gates, int displacement, int bank)
{
    constexpr int count = dusk::sequencer::stepCount;
    if (displacement % count == 0) return;
    std::array<juce::RangedAudioParameter*, count> cells {};
    std::array<float, count> values {};
    for (int i = 0; i < count; ++i)
    {
        const auto index = static_cast<std::size_t>(i);
        cells[index] = parameters.getParameter(gates
            ? dusk::sequencer::gateStepParameterId(i)
            : dusk::sequencer::stepParameterId(i, bank));
        if (cells[index] == nullptr) return;
        values[index] = cells[index]->convertFrom0to1(cells[index]->getValue());
    }
    for (int i = 0; i < count; ++i)
    {
        auto* p = cells[static_cast<std::size_t>(i)];
        const auto source = static_cast<std::size_t>(
            dca::interfaceState::nudgeSourceIndex(i, displacement, count));
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(values[source]));
        p->endChangeGesture();
    }
}

juce::Array<juce::File> DuskAudioProcessor::listUserSequences()
{
    juce::Array<juce::File> files;
    getSequencesDirectory().findChildFiles(files, juce::File::findFiles, false, "*.duskseq");
    std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b)
    { return a.getFileNameWithoutExtension().compareNatural(b.getFileNameWithoutExtension(), true) < 0; });
    return files;
}

void DuskAudioProcessor::selectWaveform(int index, bool force, int bank)
{
    const juce::ScopedLock lock(midiStateLock);
    if (!juce::isPositiveAndBelow(index, 14) || (!force && selectedWaveforms[static_cast<size_t>(bank)] == index)) return;
    const bool bipolar = parameters.getRawParameterValue(dusk::sequencer::bankId("sequencerBipolar", bank))->load() >= 0.5f;
    const auto values = dusk::sequencer::makeWaveform(static_cast<dusk::sequencer::Waveform>(index), bipolar);
    for (int step = 0; step < dusk::sequencer::stepCount; ++step)
        if (auto* p = parameters.getParameter(dusk::sequencer::stepParameterId(step, bank)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(values[static_cast<size_t>(step)]));
            p->endChangeGesture();
        }
    selectedWaveforms[static_cast<size_t>(bank)] = index;
    selectedUserSequences[static_cast<size_t>(bank)] = juce::File();
    parameters.state.setProperty("waveform" + juce::String(bank + 1), index, nullptr);
}

bool DuskAudioProcessor::selectUserSequence(const juce::File& file, bool force, int bank)
{
    const juce::ScopedLock lock(midiStateLock);
    if (!force && file == selectedUserSequences[static_cast<size_t>(bank)]) return true;
    if (!file.existsAsFile() || file.getParentDirectory() != getSequencesDirectory()) return false;
    const auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr || !xml->hasTagName("DuskSequence")) return false;
    const auto set = [this](const juce::String& id, double value)
    {
        if (auto* p = parameters.getParameter(id); p != nullptr && std::isfinite(value))
        {
            const auto& range = p->getNormalisableRange();
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(range.start, range.end, static_cast<float>(value))));
            p->endChangeGesture();
        }
    };
    if (xml->hasAttribute("gateShort")) set("sequencerGateShortLength", xml->getDoubleAttribute("gateShort", 0.5));
    if (xml->hasAttribute("gateLong")) set("sequencerGateLongLength", xml->getDoubleAttribute("gateLong", 0.9));
    if (xml->hasAttribute("gateAttack")) set("sequencerGateAttack", xml->getDoubleAttribute("gateAttack", 2.0));
    if (xml->hasAttribute("gateRelease")) set("sequencerGateRelease", xml->getDoubleAttribute("gateRelease", 2.0));
    for (auto* stepElement : xml->getChildWithTagNameIterator("Step"))
    {
        const int step = stepElement->getIntAttribute("index", -1);
        if (!juce::isPositiveAndBelow(step, dusk::sequencer::stepCount)) continue;
        set(dusk::sequencer::stepParameterId(step, bank), stepElement->getDoubleAttribute("value", 1.0));
        if (stepElement->hasAttribute("gate")) set(dusk::sequencer::gateStepParameterId(step), stepElement->getDoubleAttribute("gate", static_cast<int>(dusk::sequencer::GateStepMode::rest)));
    }
    selectedUserSequences[static_cast<size_t>(bank)] = file;
    selectedWaveforms[static_cast<size_t>(bank)] = -1;
    parameters.state.setProperty("waveform" + juce::String(bank + 1), -1, nullptr);
    return true;
}

void DuskAudioProcessor::dispatchMidiValue(const juce::String& id, int value)
{
    if (dusk::sequencer::isTargetAssignmentId(id)) return;
    const int bank = dusk::sequencer::bankForId(id);
    const auto base = dusk::sequencer::baseId(id);
    if (base == "sequencerWaveform") { selectWaveform(dca::interfaceState::ccIndex(value, 14), false, bank); return; }
    if (base == "sequencerUserSequence")
    {
        const auto files = listUserSequences();
        if (!files.isEmpty()) selectUserSequence(files[dca::interfaceState::ccIndex(value, files.size())], false, bank);
        else selectedUserSequences[static_cast<size_t>(bank)] = juce::File();
        return;
    }
    if (auto* p = parameters.getParameter(id))
    {
        const std::array<int,5> directions {0,1,2,4,5};
        const auto snapped = base=="sequencerDirection"
            ? p->convertTo0to1(static_cast<float>(directions[static_cast<size_t>(dca::interfaceState::ccIndex(value,5))]))
            : p->convertTo0to1(p->convertFrom0to1(static_cast<float>(value) / 127.0f));
        if (p->getValue() != snapped) p->setValueNotifyingHost(snapped);
    }
}

bool DuskAudioProcessor::swapFilterSettings()
{
    // Message-thread action. Snapshot both sides and every target before
    // notifying the host; never exchange engine history or MIDI CC mappings.
    struct Edit
    {
        juce::RangedAudioParameter* parameter;
        float value;
    };
    std::vector<Edit> edits;
    for (auto* entry : getParameters())
    {
        auto* first = dynamic_cast<juce::RangedAudioParameter*>(entry);
        if (first == nullptr || ! first->getParameterID().startsWith("filter1"))
            continue;
        auto* second = parameters.getParameter(
            "filter2" + first->getParameterID().substring(7));
        if (second == nullptr)
            return false;
        edits.push_back({ first, second->getValue() });
        edits.push_back({ second, first->getValue() });
    }
    if (edits.empty())
        return false;

    const juce::ScopedLock lock(midiStateLock);
    for (int bank = 0; bank <= dusk::sequencer::envBank; ++bank)
    for (int slot = 0; slot < dusk::sequencer::targetSlotCount; ++slot)
    {
        auto* parameter = parameters.getParameter(bank == dusk::sequencer::envBank
            ? dusk::sequencer::envTargetId(slot) : dusk::sequencer::targetParameterId(slot, bank));
        if (parameter == nullptr)
            return false;
        const int choice = juce::roundToInt(
            parameter->convertFrom0to1(parameter->getValue()));
        if (choice <= 0 || choice > static_cast<int>(dusk::sequencer::targets.size()))
            continue;
        const juce::String id = dusk::sequencer::targets[
            static_cast<size_t>(choice - 1)].parameterId;
        const bool first = id.startsWith("filter1");
        if (! first && ! id.startsWith("filter2"))
            continue;
        const int other = dusk::sequencer::targetChoiceForParameter(
            juce::String(first ? "filter2" : "filter1") + id.substring(7));
        if (other <= 0)
            return false;
        edits.push_back({ parameter, parameter->convertTo0to1(
            static_cast<float>(other)) });
    }

    for (const auto& edit : edits)
    {
        if (edit.parameter->getValue() == edit.value)
            continue;
        edit.parameter->beginChangeGesture();
        edit.parameter->setValueNotifyingHost(edit.value);
        edit.parameter->endChangeGesture();
    }
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
    return true;
}

void DuskAudioProcessor::loadDefaultInterfacePreferences()
{
    juce::StringArray lines;
    lines.addLines(getSettingsDirectory().getChildFile("Settings.ini")
                       .loadFileAsString());
    bool inGuiSection = false;
    for (auto line : lines)
    {
        line = line.trim();
        if (line.startsWithChar('['))
            inGuiSection = line.equalsIgnoreCase("[GUI]");
        else if (inGuiSection
                 && line.upToFirstOccurrenceOf("=", false, false)
                        .trim().equalsIgnoreCase("ScalePercent"))
            setEditorZoomPercent(line.fromFirstOccurrenceOf(
                "=", false, false).trim().getIntValue());
    }

}

void DuskAudioProcessor::syncThemeVisualState()
{
    if (componentColours.themePercent)
        parameters.state.setProperty("themePercent", *componentColours.themePercent, nullptr);
    parameters.state.setProperty("hideBar", componentColours.hideBar ? 1 : 0, nullptr);
    parameters.state.setProperty("themeFilePath", associatedThemeFile == juce::File()
        ? juce::String() : associatedThemeFile.getFullPathName(), nullptr);
}

void DuskAudioProcessor::stripInstanceProperties(juce::ValueTree& state)
{
    // Presets never carry instance-only UI state, even if externally edited.
    state.removeProperty("editorZoomPercent", nullptr);
    state.removeProperty("editorLowerPanelState", nullptr);
    state.removeProperty("hideBar", nullptr);
    state.removeProperty("themeFilePath", nullptr);

}

juce::File DuskAudioProcessor::getDataDirectory()
{
    const auto migrateDataDirectory = [](const juce::File& parent)
    {
        const auto oldDirectory = parent.getChildFile("Dusk");
        const auto newDirectory = parent.getChildFile("Dusk_Data");
        if (oldDirectory.isDirectory())
            oldDirectory.moveFileTo(newDirectory);
        return newDirectory;
    };

#if JUCE_WINDOWS
    std::array<wchar_t, 32768> modulePath {};
    const auto moduleHandle = static_cast<HMODULE>(
        juce::Process::getCurrentModuleInstanceHandle());
    if (moduleHandle != nullptr)
    {
        const auto pathLength = ::GetModuleFileNameW(
            moduleHandle, modulePath.data(),
            static_cast<DWORD>(modulePath.size()));
        if (pathLength > 0 && pathLength < modulePath.size() - 1)
        {
            const juce::File moduleFile(juce::String(modulePath.data()));
            auto folder = moduleFile.getParentDirectory();
            for (int depth = 0; depth < 6; ++depth)
            {
                if (folder.hasFileExtension(".vst3"))
                    return migrateDataDirectory(folder.getParentDirectory());
                const auto parent = folder.getParentDirectory();
                if (parent == folder)
                    break;
                folder = parent;
            }
            return migrateDataDirectory(moduleFile.getParentDirectory());
        }
    }
#endif
    return migrateDataDirectory(juce::File::getSpecialLocation(
        juce::File::currentApplicationFile).getParentDirectory());
}

juce::File DuskAudioProcessor::getSettingsDirectory()
{
    return getDataDirectory().getChildFile("Settings");
}

juce::File DuskAudioProcessor::getPresetsDirectory()
{
    return getDataDirectory().getChildFile("Presets");
}

juce::File DuskAudioProcessor::getSequencesDirectory()
{
    return getDataDirectory().getChildFile("Sequences");
}

juce::File DuskAudioProcessor::getModelsDirectory()
{
    return getDataDirectory().getChildFile("Models");
}

juce::Result DuskAudioProcessor::savePresetToFile(
    const juce::File& presetFile)
{
    if (presetFile == juce::File())
        return juce::Result::fail("No preset file was selected.");

    const auto parent = presetFile.getParentDirectory();
    const auto root = getPresetsDirectory();
    if (parent != root && ! parent.isAChildOf(root))
        return juce::Result::fail(
            "Presets must be saved inside the Dusk Presets folder.");
    if (! parent.isDirectory() && parent.createDirectory().failed())
        return juce::Result::fail("The preset folder could not be created.");

    const juce::ScopedLock lock(midiStateLock);
    auto state = parameters.copyState();
    if (componentColours.themePercent)
        state.setProperty("themePercent", *componentColours.themePercent, nullptr);
    state.removeProperty("hideBar", nullptr);
    state.removeProperty("themeFilePath", nullptr);
    if (!validateSequencerTargetState(state))
        return juce::Result::fail("Invalid sequencer targets: each parameter may be assigned only once.");
    state.setProperty("schemaVersion", stateSchemaVersion, nullptr);
    state.removeProperty("currentPresetPath", nullptr);
    const auto xml = state.createXml();
    if (xml == nullptr)
        return juce::Result::fail("The plugin state could not be encoded.");

    const juce::TemporaryFile temporaryFile(presetFile);
    if (! temporaryFile.getFile().replaceWithText(xml->toString())
        || ! temporaryFile.overwriteTargetFileWithTemporary())
        return juce::Result::fail("The preset could not be written safely.");

    parameters.state.setProperty(
        "currentPresetPath", presetFile.getFullPathName(), nullptr);
    setSavedParameterState(state);
    return juce::Result::ok();
}

juce::Result DuskAudioProcessor::completeCompatibleState(juce::ValueTree& state, bool hostState)
{
    using namespace dusk::sequencer;
    const int oldSchema = static_cast<int>(state.getProperty("schemaVersion", 0));
    auto result = dca::presetState::complete(state, factoryParameterState, parameters,
        stateSchemaVersion, bankCount, targetSlotCount, static_cast<int>(Waveform::sine),
        [](int schema)
        {
            if (schema == stateSchemaVersion) return static_cast<int>(targets.size());
            if (schema == 30) return 223;
            if (schema == 29) return 215;
            if (schema == 28) return 212;
            if (schema == 27) return 198;
            return -1;
        },
        isTargetAssignmentId, targetParameterId, juce::Identifier("editorZoomPercent"), hostState);
    if (result.failed()) return result;
    // Legacy choice 3 stays reserved for old host automation. In saved states
    // migrate it to Forward + Played so the visible Direction list has no Played.
    for (int bank=0; bank<bankCount; ++bank)
    {
        juce::ValueTree dir, mode;
        for (int i=0; i<state.getNumChildren(); ++i)
        {
            auto child=state.getChild(i);
            const auto id=child.getProperty("id").toString();
            if(id==bankId("sequencerDirection",bank)) dir=child;
            if(id==bankId("sequencerDirectionMode",bank)) mode=child;
        }
        if(dir.isValid() && mode.isValid() && static_cast<int>(dir.getProperty("value"))==3)
        {
            dir.setProperty("value",0,nullptr);
            if(static_cast<int>(mode.getProperty("value"))==0) mode.setProperty("value",3,nullptr);
        }
    }

    // Dusk aliases share the same physical knob across architectures.
    std::array<bool, targets.size() + 1> owned {};
    for (int bank = 0; bank < bankCount; ++bank)
        for (int slot = 0; slot < targetSlotCount; ++slot)
            for (int i = 0; i < state.getNumChildren(); ++i)
            {
                auto field = state.getChild(i);
                if (field.getProperty("id").toString() != targetParameterId(slot, bank)) continue;
                const auto key = static_cast<size_t>(canonicalTargetChoice(static_cast<int>(field.getProperty("value"))));
                if (key != 0 && owned[key])
                {
                    if (oldSchema == stateSchemaVersion)
                        return juce::Result::fail("Duplicate Dusk knob-position assignment.");
                    field.setProperty("value", 0, nullptr);
                }
                owned[key] = true;
                break;
            }
    owned.fill(false);
    for (int slot=0; slot<dusk::envelope::slotCount; ++slot)
        for (int i=0; i<state.getNumChildren(); ++i)
        {
            auto field=state.getChild(i);
            if (field.getProperty("id").toString()!=envTargetId(slot)) continue;
            const int choice=static_cast<int>(field.getProperty("value"));
            if (choice!=0 && !isEnvelopeDestination(choice))
                return juce::Result::fail("Invalid envelope destination.");
            const int key=canonicalTargetChoice(choice);
            if (key!=0 && owned[static_cast<size_t>(key)])
                return juce::Result::fail("Duplicate envelope destination.");
            owned[static_cast<size_t>(key)]=true;
            break;
        }
    return juce::Result::ok();
}

juce::Result DuskAudioProcessor::loadPresetFromFile(
    const juce::File& presetFile)
{
    if (! presetFile.existsAsFile())
        return juce::Result::fail("The preset file no longer exists.");
    const auto parent = presetFile.getParentDirectory();
    const auto root = getPresetsDirectory();
    if (parent != root && ! parent.isAChildOf(root))
        return juce::Result::fail(
            "Presets must be loaded from the Dusk Presets folder.");

    const auto xml = juce::XmlDocument::parse(presetFile);
    if (xml == nullptr || ! xml->hasTagName("DuskParameters"))
        return juce::Result::fail("This is not a Dusk preset.");
    auto restored = juce::ValueTree::fromXml(*xml);
    double presetBlend = 0.0;
    const bool hasPresetBlend = restored.hasProperty("themePercent");
    if (hasPresetBlend && (!dca::presetState::number(restored.getProperty("themePercent"), presetBlend)
                           || presetBlend < 0.0 || presetBlend > 100.0))
        return juce::Result::fail("Invalid preset THEME position.");
    if (const auto completed = completeCompatibleState(restored, false); completed.failed())
        return completed;

    if (!validateSequencerTargetState(restored))
        return juce::Result::fail("Invalid sequencer targets: each parameter may be assigned only once.");

    restored.removeProperty("currentPresetPath", nullptr);
    for (int i = restored.getNumChildren(); --i >= 0;)
        if (restored.getChild(i).hasType("MidiLearnMappings"))
            restored.removeChild(i, nullptr);
    stripInstanceProperties(restored);
    if (hasPresetBlend) restored.setProperty("themePercent", presetBlend, nullptr);
    const juce::ScopedLock lock(midiStateLock);
    if (hasPresetBlend)
    {
        componentColours.themePercent = presetBlend;
        themeRevision.fetch_add(1, std::memory_order_relaxed);
    }
    // Older presets do not specify a blend: retain the live visual position.
    if (componentColours.themePercent)
        restored.setProperty("themePercent", *componentColours.themePercent, nullptr);
    restored.setProperty("hideBar", componentColours.hideBar ? 1 : 0, nullptr);
    restored.setProperty("themeFilePath", associatedThemeFile == juce::File()
        ? juce::String() : associatedThemeFile.getFullPathName(), nullptr);
    setSavedParameterState(restored);
    parameters.replaceState(restored);
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
    {
        selectedWaveforms[static_cast<size_t>(bank)] = juce::jlimit(-1, 13, static_cast<int>(restored.getProperty("waveform" + juce::String(bank + 1), 4)));
        selectedUserSequences[static_cast<size_t>(bank)] = juce::File();
    }
    parameters.state.setProperty(
        "currentPresetPath", presetFile.getFullPathName(), nullptr);
    pendingProcessingReset.store(true, std::memory_order_release);
    return juce::Result::ok();
}

juce::File DuskAudioProcessor::getCurrentPresetFile() const
{
    const auto path = parameters.state.getProperty(
        "currentPresetPath", juce::String()).toString();
    return path.isEmpty() ? juce::File() : juce::File(path);
}

void DuskAudioProcessor::setSavedParameterState(const juce::ValueTree& state)
{
    const juce::ScopedLock lock(savedParameterStateLock);
    savedParameterState = state.createCopy();
    savedParameterState.removeProperty("currentPresetPath", nullptr);
}

std::optional<float> DuskAudioProcessor::getSavedParameterValue(
    const juce::String& parameterId) const
{
    const juce::ScopedLock lock(savedParameterStateLock);
    for (int index = 0; index < savedParameterState.getNumChildren(); ++index)
    {
        const auto child = savedParameterState.getChild(index);
        if (child.getProperty("id").toString() != parameterId)
            continue;
        const float value = child.getProperty("value").toString()
            .getFloatValue();
        return std::isfinite(value) ? std::optional<float>(value)
                                    : std::nullopt;
    }
    return std::nullopt;
}

juce::AudioProcessorValueTreeState::ParameterLayout
DuskAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    using API = juce::AudioParameterInt;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> layout;

    const auto percentageAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("%");
    const auto targetPhaseAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(juce::roundToInt(value * 360.0f)) + juce::String::fromUTF8("\xc2\xb0");
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue() / 360.0f;
        });
    const auto sequencerDepthOffsetAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float value, int)
        {
            const auto percent = value * 100.0f;
            return std::abs(percent) < 0.05f
                ? juce::String("0%")
                : juce::String(percent, 1) + "%";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue() * 0.01f;
        });
    const auto targetDepthAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(juce::roundToInt(value * 100.0f)) + "%";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue() * 0.01f;
        });
    auto outputRange = juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f);
    outputRange.setSkewForCentre(0.0f);
    auto cutoffRange = juce::NormalisableRange<float>(
        20.0f, 20000.0f, 0.1f);
    cutoffRange.setSkewForCentre(1000.0f);
    auto combFrequencyRange = juce::NormalisableRange<float>(
        20.0f, 8000.0f, 0.1f);
    combFrequencyRange.setSkewForCentre(440.0f);
    auto modalFrequencyRange = juce::NormalisableRange<float>(
        20.0f, 4000.0f, 0.1f);
    modalFrequencyRange.setSkewForCentre(220.0f);
    auto modalDecayRange = juce::NormalisableRange<float>(
        20.0f, 5000.0f, 0.1f);
    modalDecayRange.setSkewForCentre(800.0f);
    const auto cutoffAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float value, int)
        {
            if (value >= 1000.0f)
                return juce::String(value * 0.001f, value >= 10000.0f ? 1 : 2)
                    + " kHz";
            return juce::String(juce::roundToInt(value)) + " Hz";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            const auto trimmed = text.trim();
            const float value = trimmed.getFloatValue();
            return trimmed.containsIgnoreCase("k") ? value * 1000.0f
                                                    : value;
        });
    const auto slopeAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("dB/oct")
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(value, 1) + " dB";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue();
        });
    const auto filterGainAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("dB")
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(value, 1) + " dB";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue();
        });
    const auto centsAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("ct")
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(value, 1) + " ct";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue();
        });
    const auto semitoneAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("st")
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(value, 1) + " st";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue();
        });
    const auto vowelAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float value, int)
        {
            constexpr std::array<const char*, 5> names
                { "A", "E", "I", "O", "U" };
            const float position = juce::jlimit(0.0f, 4.0f, value * 0.04f);
            const int left = juce::jlimit(
                0, 4, static_cast<int>(std::floor(position)));
            const int right = juce::jmin(4, left + 1);
            const float fraction = position - static_cast<float>(left);
            if (left == right || fraction < 0.005f)
                return juce::String(names[static_cast<size_t>(left)]);
            return juce::String(names[static_cast<size_t>(left)]) + ">"
                + names[static_cast<size_t>(right)] + " "
                + juce::String(juce::roundToInt(fraction * 100.0f));
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            const auto trimmed = text.trim().toUpperCase();
            constexpr std::array<const char*, 5> names
                { "A", "E", "I", "O", "U" };
            for (size_t index = 0; index < names.size(); ++index)
                if (trimmed == names[index])
                    return static_cast<float>(index) * 25.0f;
            return text.getFloatValue();
        });
    const auto stageCountAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("stages")
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(value, 1);
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue();
        });
    const auto modeCountAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("modes")
        .withStringFromValueFunction([](float value, int)
        {
            return juce::String(value, 1);
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            return text.getFloatValue();
        });
    const auto decayAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float value, int)
        {
            return value >= 1000.0f
                ? juce::String(value * 0.001f, 2) + " s"
                : juce::String(juce::roundToInt(value)) + " ms";
        })
        .withValueFromStringFunction([](const juce::String& text)
        {
            const auto trimmed = text.trim();
            const float value = trimmed.getFloatValue();
            return trimmed.containsIgnoreCase("s")
                       && ! trimmed.containsIgnoreCase("ms")
                ? value * 1000.0f : value;
        });

    // Designer units are display-only conversions of the existing DSP
    // controls. Keep their raw ranges, defaults and automation unchanged.
    const auto designerLinearAttributes = [](float scale, float offset,
                                              const juce::String& unit,
                                              int decimals)
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel(unit.trim())
            .withStringFromValueFunction([=](float raw, int)
            {
                const float value = raw * scale + offset;
                const float displayValue = std::abs(value)
                    < 0.5f * std::pow(10.0f, -decimals) ? 0.0f : value;
                return juce::String(displayValue, decimals) + unit;
            })
            .withValueFromStringFunction([=](const juce::String& text)
            {
                return (text.getFloatValue() - offset) / scale;
            });
    };
    const auto designerExponentialAttributes = [](
        float base, float ratio, const juce::String& unit,
        bool time, bool frequency)
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel(unit.trim())
            .withStringFromValueFunction([=](float raw, int)
            {
                const float value = base * std::pow(ratio, raw * 0.01f);
                if (time)
                    return value >= 1000.0f
                        ? juce::String(value * 0.001f, 2) + " s"
                        : juce::String(value, value < 100.0f ? 1 : 0) + "ms";
                if (frequency)
                    return juce::String(juce::roundToInt(value)) + "Hz";
                return juce::String(value, 2) + unit;
            })
            .withValueFromStringFunction([=](const juce::String& text)
            {
                float value = text.getFloatValue();
                if ((time && text.trim().endsWithIgnoreCase("s")
                          && ! text.trim().endsWithIgnoreCase("ms"))
                    || (frequency && text.containsIgnoreCase("kHz")))
                    value *= 1000.0f;
                return 100.0f * std::log(juce::jlimit(base, base * ratio, value)
                                          / base) / std::log(ratio);
            });
    };
    const auto formantSpreadAttributes = designerLinearAttributes(
        0.06f, 0.0f, "st", 2);
    const auto phaserSpreadAttributes = designerLinearAttributes(
        0.057f, 0.3f, "oct", 2);
    const auto phaserStereoAttributes = designerLinearAttributes(
        0.09f, 0.0f, "st", 2);
    const auto vactrolRiseAttributes = designerExponentialAttributes(
        0.5f, 160.0f, " ms", true, false);
    const auto vactrolFallAttributes = designerExponentialAttributes(
        5.0f, 300.0f, " ms", true, false);
    const auto korgFeedbackToneAttributes = designerExponentialAttributes(
        20.0f, 100.0f, " Hz", false, true);
    const auto spectralWidthAttributes = designerExponentialAttributes(
        0.55f, 18.181818f, "Q", false, false);
    const auto spectralPatternAttributes = designerLinearAttributes(
        0.035f, 0.5f, "cyc", 2);
    const auto spectralShiftAttributes = designerLinearAttributes(
        1.8f, 0.0f, juce::String::charToString(0x00b0), 1);

    juce::StringArray architectureNames;
    for (const auto& descriptor : dusk::architecture::descriptors)
        architectureNames.add(descriptor.displayName);

    // Architecture is independent per filter. Every listed structure,
    // including Diode Ladder and Steiner-Parker, is a separate engine rather
    // than a relabelled Model.
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::routing, 1), "Filter Routing",
        juce::StringArray { "Filter 1", "Filter 2", "Serial 1 to 2",
                            "Parallel", "Serial 2 to 1" }, 2));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter1Architecture, 1),
        "Filter 1 Architecture", architectureNames, 0));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter1Type, 1),
        "Filter 1 Type",
        juce::StringArray { "LPF", "BPF", "HPF", "NOTCH", "PEAK",
                            "LO SHELF", "HI SHELF", "BELL", "TILT" },
        0));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1Cutoff, 1),
        "Filter 1 Cutoff", cutoffRange, 20000.0f, cutoffAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1Resonance, 1),
        "Filter 1 Resonance",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1ResonanceShape, 1),
        "Filter 1 Resonance Shape",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1ResonanceLimit, 1),
        "Filter 1 Resonance Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1BassLoss, 1),
        "Filter 1 Bass Loss",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CoreSaturation, 1),
        "Filter 1 Core Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1SaturationAsymmetry, 1),
        "Filter 1 Saturation Asymmetry",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PoleSpread, 1),
        "Filter 1 Pole Spread",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1Feedback, 1),
        "Filter 1 Feedback",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FeedbackLimit, 1),
        "Filter 1 Feedback Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1LadderStageSaturation, 1),
        "Filter 1 Ladder Stage Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1LadderFeedbackSaturation, 1),
        "Filter 1 Ladder Feedback Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(
            ParameterIds::filter1LadderResonanceCompensation, 1),
        "Filter 1 Ladder Resonance Compensation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1OtaCellDrive, 1),
        "Filter 1 OTA Cell Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1OtaFeedbackDamping, 1),
        "Filter 1 OTA Feedback Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(
            ParameterIds::filter1OtaResonanceCompensation, 1),
        "Filter 1 OTA Resonance Compensation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter1CombMode, 1),
        "Filter 1 Comb Mode",
        juce::StringArray { "Feedback", "Feedforward", "All-pass" }, 0));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombFrequency, 1),
        "Filter 1 Comb Frequency", combFrequencyRange, 440.0f,
        cutoffAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombFeedback, 1),
        "Filter 1 Comb Feedback",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 65.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombDamping, 1),
        "Filter 1 Comb Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombFineTune, 1),
        "Filter 1 Comb Fine Tune",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        centsAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombPolarity, 1),
        "Filter 1 Comb Polarity",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombStereoSpread, 1),
        "Filter 1 Comb Stereo Spread",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        centsAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombDispersion, 1),
        "Filter 1 Comb Dispersion",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombLoopSaturation, 1),
        "Filter 1 Comb Loop Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1CombFeedbackLimit, 1),
        "Filter 1 Comb Feedback Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantVowel, 1),
        "Filter 1 Formant Vowel",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        vowelAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantShift, 1),
        "Filter 1 Formant Shift",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f,
        semitoneAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantFocus, 1),
        "Filter 1 Formant Focus",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantOneLevel, 1),
        "Filter 1 Formant 1 Level",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantTwoLevel, 1),
        "Filter 1 Formant 2 Level",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantThreeLevel, 1),
        "Filter 1 Formant 3 Level",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantBandwidth, 1),
        "Filter 1 Formant Bandwidth",
        juce::NormalisableRange<float>(50.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantSpread, 1),
        "Filter 1 Formant Spread",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        formantSpreadAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1FormantTilt, 1),
        "Filter 1 Formant Tilt",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserFrequency, 1),
        "Filter 1 Phaser Frequency", cutoffRange, 1000.0f,
        cutoffAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserFeedback, 1),
        "Filter 1 Phaser Feedback",
        juce::NormalisableRange<float>(-95.0f, 95.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserDepth, 1),
        "Filter 1 Phaser Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 75.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserStages, 1),
        "Filter 1 Phaser Stages",
        juce::NormalisableRange<float>(2.0f, 12.0f, 0.1f), 6.0f,
        stageCountAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserSpread, 1),
        "Filter 1 Phaser Spread",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        phaserSpreadAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserSkew, 1),
        "Filter 1 Phaser Skew",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserDamping, 1),
        "Filter 1 Phaser Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 20.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserStageSaturation, 1),
        "Filter 1 Phaser Stage Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1PhaserStereo, 1),
        "Filter 1 Phaser Stereo",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        phaserStereoAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1Slope, 1),
        "Filter 1 Slope",
        juce::NormalisableRange<float>(6.0f, 48.0f, 0.1f), 12.0f,
        slopeAttributes));
    layout.push_back(std::make_unique<APB>(
        juce::ParameterID(ParameterIds::filter1Enabled, 1),
        "Filter 1 Power", true));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter2Architecture, 1),
        "Filter 2 Architecture", architectureNames, 0));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter2Type, 1),
        "Filter 2 Type",
        juce::StringArray { "LPF", "BPF", "HPF", "NOTCH", "PEAK",
                            "LO SHELF", "HI SHELF", "BELL", "TILT" },
        0));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2Cutoff, 1),
        "Filter 2 Cutoff", cutoffRange, 20000.0f, cutoffAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2Resonance, 1),
        "Filter 2 Resonance",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2ResonanceShape, 1),
        "Filter 2 Resonance Shape",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2ResonanceLimit, 1),
        "Filter 2 Resonance Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2BassLoss, 1),
        "Filter 2 Bass Loss",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CoreSaturation, 1),
        "Filter 2 Core Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2SaturationAsymmetry, 1),
        "Filter 2 Saturation Asymmetry",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PoleSpread, 1),
        "Filter 2 Pole Spread",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2Feedback, 1),
        "Filter 2 Feedback",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FeedbackLimit, 1),
        "Filter 2 Feedback Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2LadderStageSaturation, 1),
        "Filter 2 Ladder Stage Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2LadderFeedbackSaturation, 1),
        "Filter 2 Ladder Feedback Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(
            ParameterIds::filter2LadderResonanceCompensation, 1),
        "Filter 2 Ladder Resonance Compensation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2OtaCellDrive, 1),
        "Filter 2 OTA Cell Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2OtaFeedbackDamping, 1),
        "Filter 2 OTA Feedback Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(
            ParameterIds::filter2OtaResonanceCompensation, 1),
        "Filter 2 OTA Resonance Compensation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter2CombMode, 1),
        "Filter 2 Comb Mode",
        juce::StringArray { "Feedback", "Feedforward", "All-pass" }, 0));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombFrequency, 1),
        "Filter 2 Comb Frequency", combFrequencyRange, 440.0f,
        cutoffAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombFeedback, 1),
        "Filter 2 Comb Feedback",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 65.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombDamping, 1),
        "Filter 2 Comb Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombFineTune, 1),
        "Filter 2 Comb Fine Tune",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        centsAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombPolarity, 1),
        "Filter 2 Comb Polarity",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombStereoSpread, 1),
        "Filter 2 Comb Stereo Spread",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        centsAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombDispersion, 1),
        "Filter 2 Comb Dispersion",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombLoopSaturation, 1),
        "Filter 2 Comb Loop Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2CombFeedbackLimit, 1),
        "Filter 2 Comb Feedback Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantVowel, 1),
        "Filter 2 Formant Vowel",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        vowelAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantShift, 1),
        "Filter 2 Formant Shift",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f,
        semitoneAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantFocus, 1),
        "Filter 2 Formant Focus",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantOneLevel, 1),
        "Filter 2 Formant 1 Level",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantTwoLevel, 1),
        "Filter 2 Formant 2 Level",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantThreeLevel, 1),
        "Filter 2 Formant 3 Level",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantBandwidth, 1),
        "Filter 2 Formant Bandwidth",
        juce::NormalisableRange<float>(50.0f, 200.0f, 0.1f), 100.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantSpread, 1),
        "Filter 2 Formant Spread",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        formantSpreadAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2FormantTilt, 1),
        "Filter 2 Formant Tilt",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserFrequency, 1),
        "Filter 2 Phaser Frequency", cutoffRange, 1000.0f,
        cutoffAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserFeedback, 1),
        "Filter 2 Phaser Feedback",
        juce::NormalisableRange<float>(-95.0f, 95.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserDepth, 1),
        "Filter 2 Phaser Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 75.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserStages, 1),
        "Filter 2 Phaser Stages",
        juce::NormalisableRange<float>(2.0f, 12.0f, 0.1f), 6.0f,
        stageCountAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserSpread, 1),
        "Filter 2 Phaser Spread",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        phaserSpreadAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserSkew, 1),
        "Filter 2 Phaser Skew",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserDamping, 1),
        "Filter 2 Phaser Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 20.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserStageSaturation, 1),
        "Filter 2 Phaser Stage Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2PhaserStereo, 1),
        "Filter 2 Phaser Stereo",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
        phaserStereoAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2Slope, 1),
        "Filter 2 Slope",
        juce::NormalisableRange<float>(6.0f, 48.0f, 0.1f), 12.0f,
        slopeAttributes));
    layout.push_back(std::make_unique<APB>(
        juce::ParameterID(ParameterIds::filter2Enabled, 1),
        "Filter 2 Power", true));
    juce::StringArray distortionTypes {
        "Soft Clip", "Saturation", "Tube", "Rectify", "Crackle",
        "Lightning", "Amp", "Bumpy", "Asym", "Razor", "Pixelated",
        "Comb", "Stressed", "Samurai", "Fresh", "Hard Clip", "Fuzz"
    };
    distortionTypes.sortNatural();
    const int defaultDistortionType = distortionTypes.indexOf("Soft Clip");
    const juce::StringArray distortionPlacements {
        "Pre", "Internal", "Post"
    };
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter1DistortionType, 1),
        "Filter 1 Distortion Type", distortionTypes,
        defaultDistortionType));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1Drive, 1),
        "Filter 1 Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter1DistortionPlacement, 1),
        "Filter 1 Distortion Placement", distortionPlacements, 0));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter2DistortionType, 1),
        "Filter 2 Distortion Type", distortionTypes,
        defaultDistortionType));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2Drive, 1),
        "Filter 2 Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        percentageAttributes));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID(ParameterIds::filter2DistortionPlacement, 1),
        "Filter 2 Distortion Placement", distortionPlacements, 0));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::mix, 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")
            .withStringFromValueFunction([](float value, int)
            { return juce::String(2.0f * value - 100.0f, 1); })
            .withValueFromStringFunction([](const juce::String& text)
            { return juce::jlimit(0.0f, 100.0f, 50.0f + 0.5f * text.getFloatValue()); })));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::output, 1), "Output", outputRange,
        0.0f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.push_back(std::make_unique<APB>(
        juce::ParameterID(ParameterIds::bypass, 1), "Bypass", false));

    layout.push_back(std::make_unique<APB>(juce::ParameterID("sequencerMasterEnabled", 1), "Sequencer Master Enabled", true));
    const auto defaultSteps = dusk::sequencer::makeWaveform(dusk::sequencer::Waveform::sine, false);
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
    {
        const auto bankName = "SEQ " + juce::String(bank + 1);
        layout.push_back(std::make_unique<APB>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerEnabled", bank), 1), bankName + " Enabled", bank == 0));
        layout.push_back(std::make_unique<APB>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerHostSync", bank), 1), bankName + " Host Sync", true));
        layout.push_back(std::make_unique<APC>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerRate", bank), 1), bankName + " Rate",
            juce::StringArray { "1/128", "1/64T", "1/64", "1/32T", "1/32",
                "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2T",
                "1/2", "1/1" }, 6));
        layout.push_back(std::make_unique<API>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerStart", bank), 1), bankName + " Start", 1,
            dusk::sequencer::stepCount - 1, 1));
        layout.push_back(std::make_unique<API>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerEnd", bank), 1), bankName + " End", 2,
            dusk::sequencer::stepCount, dusk::sequencer::stepCount));
        layout.push_back(std::make_unique<APB>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerRangeLink", bank), 1),
            bankName + " Range Link", false));
        layout.push_back(std::make_unique<APC>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerDirection", bank), 1), bankName + " Direction",
            juce::StringArray { "Forward", "Bounce", "Reverse", "Played (Legacy)", "Random", "Once" },
            0));
        layout.push_back(std::make_unique<APC>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerDirectionMode", bank), 1), bankName + " Direction Mode",
            juce::StringArray { "Normal", "Env Played", "Env Step", "Played", "Step" }, 0));
        layout.push_back(std::make_unique<APB>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerBipolar", bank), 1), bankName + " Bipolar", false));
        layout.push_back(std::make_unique<APB>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerUnipolarNegative", bank), 1),
            bankName + " Unipolar Negative", false));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerAttack", bank), 1), bankName + " Attack",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f,
            targetDepthAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerRelease", bank), 1), bankName + " Release",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f,
            targetDepthAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerPeak", bank), 1), bankName + " Depth",
            juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f,
            sequencerDepthOffsetAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(dusk::sequencer::bankId("sequencerMove", bank), 1), bankName + " Offset",
            juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f,
            sequencerDepthOffsetAttributes));
        for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            layout.push_back(std::make_unique<APF>(
                juce::ParameterID(dusk::sequencer::stepParameterId(step, bank), 1),
                bankName + " Step " + juce::String(step + 1),
                juce::NormalisableRange<float>(0.0f, 1.0f, 0.0001f), defaultSteps[static_cast<size_t>(step)]));

        juce::StringArray targetNames { "None" };
        for (size_t choice = 1; choice <= dusk::sequencer::targets.size(); ++choice)
            targetNames.add(dusk::sequencer::targetName(static_cast<int>(choice)));
        for (int slot = 0; slot < dusk::sequencer::targetSlotCount; ++slot)
        {
            layout.push_back(std::make_unique<APC>(
                juce::ParameterID(dusk::sequencer::targetParameterId(slot, bank), 1),
                bankName + " Target " + juce::String(slot + 1), targetNames, 0,
                juce::AudioParameterChoiceAttributes().withAutomatable(false)));
            layout.push_back(std::make_unique<APB>(
                juce::ParameterID(
                    dusk::sequencer::targetEnabledParameterId(slot, bank), 1),
                bankName + " Target " + juce::String(slot + 1) + " Enabled", true));
            layout.push_back(std::make_unique<APF>(
                juce::ParameterID(
                    dusk::sequencer::targetDepthParameterId(slot, bank), 1),
                bankName + " Target " + juce::String(slot + 1) + " Depth",
                juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.0f,
                targetDepthAttributes));
            layout.push_back(std::make_unique<APF>(
                juce::ParameterID(dusk::sequencer::targetPhaseParameterId(slot, bank), 1),
                bankName + " Target " + juce::String(slot + 1) + " Phase",
                juce::NormalisableRange<float>(0.0f, 1.0f, 1.0f / 360.0f), 0.0f,
                targetPhaseAttributes));
        }

    }

    layout.push_back(std::make_unique<APF>(
        juce::ParameterID("sequencerGateShortLength", 1),
        "Sequencer Gate Short Length",
        juce::NormalisableRange<float>(0.10f, 0.60f, 0.01f), 0.50f,
        targetDepthAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID("sequencerGateLongLength", 1),
        "Sequencer Gate Long Length",
        juce::NormalisableRange<float>(0.65f, 0.95f, 0.01f), 0.90f,
        targetDepthAttributes));
    for (int step = 0; step < dusk::sequencer::stepCount; ++step)
        layout.push_back(std::make_unique<APC>(
            juce::ParameterID(dusk::sequencer::gateStepParameterId(step), 1),
            "Sequencer Gate Step " + juce::String(step + 1),
            juce::StringArray { "Off", "Short", "Long", "Rest" },
            static_cast<int>(dusk::sequencer::GateStepMode::rest)));
    layout.push_back(std::make_unique<APC>(
        juce::ParameterID("sequencerGateMode", 1), "Sequencer Gate Mode",
        juce::StringArray { "Input", "Effect", "Output", "Off" }, 0));

    const auto gateTimeAttributes = juce::AudioParameterFloatAttributes()
        .withLabel("ms")
        .withStringFromValueFunction([](float value, int) { return juce::String(value, 1) + " ms"; })
        .withValueFromStringFunction([](const juce::String& text) { return text.getFloatValue(); });
    for (const auto* id : { "sequencerGateAttack", "sequencerGateRelease" })
        layout.push_back(std::make_unique<APF>(juce::ParameterID(id, 1),
            juce::String(id) == "sequencerGateAttack" ? "Gate Attack" : "Gate Release",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 2.0f, gateTimeAttributes));

    const auto addModalParameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Modal " + suffix;
        };
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalFrequency"), 1), name("Frequency"),
            modalFrequencyRange, 220.0f, cutoffAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalDecay"), 1), name("Decay"),
            modalDecayRange, 800.0f, decayAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalBody"), 1), name("Body"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 75.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalModes"), 1), name("Modes"),
            juce::NormalisableRange<float>(1.0f, 8.0f, 0.1f), 6.0f,
            modeCountAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalRatio"), 1), name("Ratio"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 40.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalInharmonicity"), 1),
            name("Inharmonicity"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalDecayTilt"), 1), name("Decay Tilt"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), -25.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalDamping"), 1), name("Damping"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("ModalExcitation"), 1), name("Excitation"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
    };
    addModalParameters(1);
    addModalParameters(2);

    const auto addSallenKeyParameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Sallen-Key " + suffix;
        };
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SallenKeyQCurve"), 1), name("Q Curve"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SallenKeyCellGain"), 1),
            name("Cell Gain"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SallenKeyStageCoupling"), 1),
            name("Stage Coupling"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SallenKeyComponentVariation"), 1),
            name("Component Variation"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SallenKeyOpAmpSaturation"), 1),
            name("Op-Amp Saturation"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SallenKeyHighFrequencyDamping"), 1),
            name("High-Frequency Damping"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 20.0f,
            percentageAttributes));
    };
    addSallenKeyParameters(1);
    addSallenKeyParameters(2);

    const auto addDiodeLadderParameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Diode Ladder " + suffix;
        };
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("DiodeLadderSaturation"), 1),
            name("Diode Saturation"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("DiodeLadderFeedbackClip"), 1),
            name("Feedback Clip"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 25.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("DiodeLadderBias"), 1), name("Bias"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("DiodeLadderStageTilt"), 1),
            name("Stage Tilt"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("DiodeLadderResonanceLoss"), 1),
            name("Resonance Loss"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("DiodeLadderResonanceCompensation"), 1),
            name("Resonance Compensation"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
            percentageAttributes));
    };
    addDiodeLadderParameters(1);
    addDiodeLadderParameters(2);

    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter1Gain, 1),
        "Filter 1 Gain",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        filterGainAttributes));
    layout.push_back(std::make_unique<APF>(
        juce::ParameterID(ParameterIds::filter2Gain, 1),
        "Filter 2 Gain",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        filterGainAttributes));

    const auto addSteinerParameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Steiner-Parker " + suffix;
        };
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SteinerDiodeDrive"), 1),
            name("Diode Drive"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SteinerFeedbackClip"), 1),
            name("Feedback Clip"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 30.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SteinerBias"), 1), name("Bias"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SteinerPoleSpread"), 1),
            name("Pole Spread"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SteinerResonanceCurve"), 1),
            name("Resonance Curve"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SteinerResonanceCompensation"), 1),
            name("Resonance Compensation"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
            percentageAttributes));
    };
    addSteinerParameters(1);
    addSteinerParameters(2);

    const auto addVactrolParameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Vactrol/LPG " + suffix;
        };
        const auto addPercent = [&](const char* suffix, const char* label,
                                    float defaultValue)
        {
            layout.push_back(std::make_unique<APF>(
                juce::ParameterID(id(suffix), 1), name(label),
                juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
                defaultValue, percentageAttributes));
        };
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("VactrolRise"), 1), name("Rise"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
            20.0f, vactrolRiseAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("VactrolFall"), 1), name("Fall"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
            45.0f, vactrolFallAttributes));
        addPercent("VactrolMemory", "Memory", 40.0f);
        addPercent("VactrolLevelCoupling", "LPG Level", 65.0f);
        addPercent("VactrolWarmth", "Warmth", 25.0f);
        addPercent("VactrolBleed", "Bleed", 8.0f);
    };
    addVactrolParameters(1);
    addVactrolParameters(2);

    const auto addKorg35Parameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Korg-35/MS-20 " + suffix;
        };
        const auto addPercent = [&](const char* suffix, const char* label,
                                    float defaultValue)
        {
            layout.push_back(std::make_unique<APF>(
                juce::ParameterID(id(suffix), 1), name(label),
                juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
                defaultValue, percentageAttributes));
        };
        addPercent("Korg35ChipDrive", "Chip Drive", 35.0f);
        addPercent("Korg35FeedbackClip", "Feedback Clip", 30.0f);
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("Korg35Bias"), 1), name("Bias"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f),
            0.0f, percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("Korg35FeedbackTone"), 1), name("Feedback Tone"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
            35.0f, korgFeedbackToneAttributes));
        addPercent("Korg35BassLoss", "Bass Loss", 45.0f);
        addPercent("Korg35ResonanceCompensation",
                   "Resonance Compensation", 50.0f);
    };
    addKorg35Parameters(1);
    addKorg35Parameters(2);

    const auto addSpectralParameters = [&](int filterIndex)
    {
        const auto id = [filterIndex](const char* suffix)
        {
            return juce::String("filter") + juce::String(filterIndex)
                + suffix;
        };
        const auto name = [filterIndex](const char* suffix)
        {
            return juce::String("Filter ") + juce::String(filterIndex)
                + " Spectral Bank " + suffix;
        };
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralCentre"), 1), name("Centre"),
            juce::NormalisableRange<float>(
                40.0f, 8000.0f, 0.01f, 0.35f),
            800.0f, cutoffAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralSpan"), 1), name("Span"),
            juce::NormalisableRange<float>(0.5f, 6.0f, 0.01f), 4.0f,
            juce::AudioParameterFloatAttributes().withLabel("oct")));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralDepth"), 1), name("Depth"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralBands"), 1), name("Bands"),
            juce::NormalisableRange<float>(2.0f, 8.0f, 0.1f), 8.0f,
            modeCountAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralWidth"), 1), name("Width"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 45.0f,
            spectralWidthAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralPattern"), 1), name("Pattern"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            spectralPatternAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralShift"), 1), name("Shift"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            spectralShiftAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralContrast"), 1), name("Contrast"),
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 55.0f,
            percentageAttributes));
        layout.push_back(std::make_unique<APF>(
            juce::ParameterID(id("SpectralTilt"), 1), name("Tilt"),
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f,
            percentageAttributes));
    };
    addSpectralParameters(1);
    addSpectralParameters(2);

    // Envelope follower is independent of the three sequencer banks and Gate.
    const auto envFloat = [&](const char* id, const char* name, float lo, float hi, float interval, float def,
                              const char* unit, int decimals, bool skew)
    {
        auto range = juce::NormalisableRange<float>(lo, hi, interval);
        if (skew) range.setSkewForCentre(std::sqrt(lo * hi));
        const juce::String suffix(unit);
        auto attrs = juce::AudioParameterFloatAttributes().withLabel(suffix)
            .withStringFromValueFunction([suffix, decimals](float v, int) { return juce::String(v, v==0.0f?0:decimals) + suffix; })
            .withValueFromStringFunction([](const juce::String& text) { return text.getFloatValue(); });
        layout.push_back(std::make_unique<APF>(juce::ParameterID(id, 1), name, range, def, attrs));
    };
    envFloat("envSensitivity", "Envelope Sensitivity", -24, 24, 0.1f, 0, " dB", 1, false);
    envFloat("envAttack", "Envelope Attack", 1, 500, 0.1f, 10, " ms", 1, true);
    envFloat("envRelease", "Envelope Release", 1, 2000, 0.1f, 80, " ms", 1, true);
    envFloat("envHP", "Envelope Detection HP", 20, 20000, 1, 20, " Hz", 0, true);
    envFloat("envLP", "Envelope Detection LP", 20, 20000, 1, 20000, " Hz", 0, true);
    envFloat("envDepth", "Envelope Depth", -100, 100, 0.1f, 100, "%", 1, false);
    layout.push_back(std::make_unique<APB>(juce::ParameterID("envEnabled", 1), "Envelope On", false));
    layout.push_back(std::make_unique<APB>(juce::ParameterID("envExternal", 1), "Envelope External", false));
    juce::StringArray envTargetNames { "None" };
    for (int choice = 1; choice <= static_cast<int>(dusk::sequencer::targets.size()); ++choice)
        envTargetNames.add(dusk::sequencer::targetName(choice));
    for (int slot = 0; slot < dusk::envelope::slotCount; ++slot)
    {
        using namespace dusk::sequencer;
        layout.push_back(std::make_unique<APC>(juce::ParameterID(envTargetId(slot), 1),
            "Envelope Target " + juce::String(slot+1), envTargetNames, 0,
            juce::AudioParameterChoiceAttributes().withAutomatable(false)));
        layout.push_back(std::make_unique<APB>(juce::ParameterID(envTargetEnabledId(slot), 1),
            "Envelope Target " + juce::String(slot+1) + " Enabled", true));
        layout.push_back(std::make_unique<APF>(juce::ParameterID(envTargetDepthId(slot), 1),
            "Envelope Target " + juce::String(slot+1) + " Depth",
            juce::NormalisableRange<float>(0, 1, 0.0005f), 1.0f,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction([](float v, int) { return juce::String(v*200.0f-100.0f, v==0.5f?0:1)+"%"; })
                .withValueFromStringFunction([](const juce::String& v) { return (v.getFloatValue()+100.0f)/200.0f; })));
    }
    return { layout.begin(), layout.end() };
}

void DuskAudioProcessor::bindParameterPointers()
{
    const auto bind = [this](const juce::String& id)
    {
        auto* value = parameters.getRawParameterValue(id);
        jassert(value != nullptr);
        return value;
    };
    raw.routing = bind(ParameterIds::routing);
    raw.filter1Architecture = bind(ParameterIds::filter1Architecture);
    raw.filter2Architecture = bind(ParameterIds::filter2Architecture);
    raw.filter1Type = bind(ParameterIds::filter1Type);
    raw.filter2Type = bind(ParameterIds::filter2Type);
    raw.filter1Cutoff = bind(ParameterIds::filter1Cutoff);
    raw.filter2Cutoff = bind(ParameterIds::filter2Cutoff);
    raw.filter1Resonance = bind(ParameterIds::filter1Resonance);
    raw.filter2Resonance = bind(ParameterIds::filter2Resonance);
    raw.filter1ResonanceShape = bind(ParameterIds::filter1ResonanceShape);
    raw.filter2ResonanceShape = bind(ParameterIds::filter2ResonanceShape);
    raw.filter1ResonanceLimit = bind(ParameterIds::filter1ResonanceLimit);
    raw.filter2ResonanceLimit = bind(ParameterIds::filter2ResonanceLimit);
    raw.filter1BassLoss = bind(ParameterIds::filter1BassLoss);
    raw.filter2BassLoss = bind(ParameterIds::filter2BassLoss);
    raw.filter1CoreSaturation = bind(ParameterIds::filter1CoreSaturation);
    raw.filter2CoreSaturation = bind(ParameterIds::filter2CoreSaturation);
    raw.filter1SaturationAsymmetry = bind(
        ParameterIds::filter1SaturationAsymmetry);
    raw.filter2SaturationAsymmetry = bind(
        ParameterIds::filter2SaturationAsymmetry);
    raw.filter1PoleSpread = bind(ParameterIds::filter1PoleSpread);
    raw.filter2PoleSpread = bind(ParameterIds::filter2PoleSpread);
    raw.filter1Feedback = bind(ParameterIds::filter1Feedback);
    raw.filter2Feedback = bind(ParameterIds::filter2Feedback);
    raw.filter1FeedbackLimit = bind(ParameterIds::filter1FeedbackLimit);
    raw.filter2FeedbackLimit = bind(ParameterIds::filter2FeedbackLimit);
    raw.filter1LadderStageSaturation = bind(
        ParameterIds::filter1LadderStageSaturation);
    raw.filter2LadderStageSaturation = bind(
        ParameterIds::filter2LadderStageSaturation);
    raw.filter1LadderFeedbackSaturation = bind(
        ParameterIds::filter1LadderFeedbackSaturation);
    raw.filter2LadderFeedbackSaturation = bind(
        ParameterIds::filter2LadderFeedbackSaturation);
    raw.filter1LadderResonanceCompensation = bind(
        ParameterIds::filter1LadderResonanceCompensation);
    raw.filter2LadderResonanceCompensation = bind(
        ParameterIds::filter2LadderResonanceCompensation);
    raw.filter1OtaCellDrive = bind(ParameterIds::filter1OtaCellDrive);
    raw.filter2OtaCellDrive = bind(ParameterIds::filter2OtaCellDrive);
    raw.filter1OtaFeedbackDamping = bind(
        ParameterIds::filter1OtaFeedbackDamping);
    raw.filter2OtaFeedbackDamping = bind(
        ParameterIds::filter2OtaFeedbackDamping);
    raw.filter1OtaResonanceCompensation = bind(
        ParameterIds::filter1OtaResonanceCompensation);
    raw.filter2OtaResonanceCompensation = bind(
        ParameterIds::filter2OtaResonanceCompensation);
    raw.filter1CombMode = bind(ParameterIds::filter1CombMode);
    raw.filter2CombMode = bind(ParameterIds::filter2CombMode);
    raw.filter1CombFrequency = bind(ParameterIds::filter1CombFrequency);
    raw.filter2CombFrequency = bind(ParameterIds::filter2CombFrequency);
    raw.filter1CombFeedback = bind(ParameterIds::filter1CombFeedback);
    raw.filter2CombFeedback = bind(ParameterIds::filter2CombFeedback);
    raw.filter1CombDamping = bind(ParameterIds::filter1CombDamping);
    raw.filter2CombDamping = bind(ParameterIds::filter2CombDamping);
    raw.filter1CombFineTune = bind(ParameterIds::filter1CombFineTune);
    raw.filter2CombFineTune = bind(ParameterIds::filter2CombFineTune);
    raw.filter1CombPolarity = bind(ParameterIds::filter1CombPolarity);
    raw.filter2CombPolarity = bind(ParameterIds::filter2CombPolarity);
    raw.filter1CombStereoSpread = bind(
        ParameterIds::filter1CombStereoSpread);
    raw.filter2CombStereoSpread = bind(
        ParameterIds::filter2CombStereoSpread);
    raw.filter1CombDispersion = bind(ParameterIds::filter1CombDispersion);
    raw.filter2CombDispersion = bind(ParameterIds::filter2CombDispersion);
    raw.filter1CombLoopSaturation = bind(
        ParameterIds::filter1CombLoopSaturation);
    raw.filter2CombLoopSaturation = bind(
        ParameterIds::filter2CombLoopSaturation);
    raw.filter1CombFeedbackLimit = bind(
        ParameterIds::filter1CombFeedbackLimit);
    raw.filter2CombFeedbackLimit = bind(
        ParameterIds::filter2CombFeedbackLimit);
    raw.filter1FormantVowel = bind(ParameterIds::filter1FormantVowel);
    raw.filter2FormantVowel = bind(ParameterIds::filter2FormantVowel);
    raw.filter1FormantShift = bind(ParameterIds::filter1FormantShift);
    raw.filter2FormantShift = bind(ParameterIds::filter2FormantShift);
    raw.filter1FormantFocus = bind(ParameterIds::filter1FormantFocus);
    raw.filter2FormantFocus = bind(ParameterIds::filter2FormantFocus);
    raw.filter1FormantOneLevel = bind(
        ParameterIds::filter1FormantOneLevel);
    raw.filter2FormantOneLevel = bind(
        ParameterIds::filter2FormantOneLevel);
    raw.filter1FormantTwoLevel = bind(
        ParameterIds::filter1FormantTwoLevel);
    raw.filter2FormantTwoLevel = bind(
        ParameterIds::filter2FormantTwoLevel);
    raw.filter1FormantThreeLevel = bind(
        ParameterIds::filter1FormantThreeLevel);
    raw.filter2FormantThreeLevel = bind(
        ParameterIds::filter2FormantThreeLevel);
    raw.filter1FormantBandwidth = bind(
        ParameterIds::filter1FormantBandwidth);
    raw.filter2FormantBandwidth = bind(
        ParameterIds::filter2FormantBandwidth);
    raw.filter1FormantSpread = bind(ParameterIds::filter1FormantSpread);
    raw.filter2FormantSpread = bind(ParameterIds::filter2FormantSpread);
    raw.filter1FormantTilt = bind(ParameterIds::filter1FormantTilt);
    raw.filter2FormantTilt = bind(ParameterIds::filter2FormantTilt);
    raw.filter1PhaserFrequency = bind(ParameterIds::filter1PhaserFrequency);
    raw.filter2PhaserFrequency = bind(ParameterIds::filter2PhaserFrequency);
    raw.filter1PhaserFeedback = bind(ParameterIds::filter1PhaserFeedback);
    raw.filter2PhaserFeedback = bind(ParameterIds::filter2PhaserFeedback);
    raw.filter1PhaserDepth = bind(ParameterIds::filter1PhaserDepth);
    raw.filter2PhaserDepth = bind(ParameterIds::filter2PhaserDepth);
    raw.filter1PhaserStages = bind(ParameterIds::filter1PhaserStages);
    raw.filter2PhaserStages = bind(ParameterIds::filter2PhaserStages);
    raw.filter1PhaserSpread = bind(ParameterIds::filter1PhaserSpread);
    raw.filter2PhaserSpread = bind(ParameterIds::filter2PhaserSpread);
    raw.filter1PhaserSkew = bind(ParameterIds::filter1PhaserSkew);
    raw.filter2PhaserSkew = bind(ParameterIds::filter2PhaserSkew);
    raw.filter1PhaserDamping = bind(ParameterIds::filter1PhaserDamping);
    raw.filter2PhaserDamping = bind(ParameterIds::filter2PhaserDamping);
    raw.filter1PhaserStageSaturation = bind(
        ParameterIds::filter1PhaserStageSaturation);
    raw.filter2PhaserStageSaturation = bind(
        ParameterIds::filter2PhaserStageSaturation);
    raw.filter1PhaserStereo = bind(ParameterIds::filter1PhaserStereo);
    raw.filter2PhaserStereo = bind(ParameterIds::filter2PhaserStereo);
    raw.filter1ModalFrequency = bind(ParameterIds::filter1ModalFrequency);
    raw.filter2ModalFrequency = bind(ParameterIds::filter2ModalFrequency);
    raw.filter1ModalDecay = bind(ParameterIds::filter1ModalDecay);
    raw.filter2ModalDecay = bind(ParameterIds::filter2ModalDecay);
    raw.filter1ModalBody = bind(ParameterIds::filter1ModalBody);
    raw.filter2ModalBody = bind(ParameterIds::filter2ModalBody);
    raw.filter1ModalModes = bind(ParameterIds::filter1ModalModes);
    raw.filter2ModalModes = bind(ParameterIds::filter2ModalModes);
    raw.filter1ModalRatio = bind(ParameterIds::filter1ModalRatio);
    raw.filter2ModalRatio = bind(ParameterIds::filter2ModalRatio);
    raw.filter1ModalInharmonicity = bind(
        ParameterIds::filter1ModalInharmonicity);
    raw.filter2ModalInharmonicity = bind(
        ParameterIds::filter2ModalInharmonicity);
    raw.filter1ModalDecayTilt = bind(ParameterIds::filter1ModalDecayTilt);
    raw.filter2ModalDecayTilt = bind(ParameterIds::filter2ModalDecayTilt);
    raw.filter1ModalDamping = bind(ParameterIds::filter1ModalDamping);
    raw.filter2ModalDamping = bind(ParameterIds::filter2ModalDamping);
    raw.filter1ModalExcitation = bind(ParameterIds::filter1ModalExcitation);
    raw.filter2ModalExcitation = bind(ParameterIds::filter2ModalExcitation);
    raw.filter1SallenKeyQCurve = bind(ParameterIds::filter1SallenKeyQCurve);
    raw.filter2SallenKeyQCurve = bind(ParameterIds::filter2SallenKeyQCurve);
    raw.filter1SallenKeyCellGain = bind(
        ParameterIds::filter1SallenKeyCellGain);
    raw.filter2SallenKeyCellGain = bind(
        ParameterIds::filter2SallenKeyCellGain);
    raw.filter1SallenKeyStageCoupling = bind(
        ParameterIds::filter1SallenKeyStageCoupling);
    raw.filter2SallenKeyStageCoupling = bind(
        ParameterIds::filter2SallenKeyStageCoupling);
    raw.filter1SallenKeyComponentVariation = bind(
        ParameterIds::filter1SallenKeyComponentVariation);
    raw.filter2SallenKeyComponentVariation = bind(
        ParameterIds::filter2SallenKeyComponentVariation);
    raw.filter1SallenKeyOpAmpSaturation = bind(
        ParameterIds::filter1SallenKeyOpAmpSaturation);
    raw.filter2SallenKeyOpAmpSaturation = bind(
        ParameterIds::filter2SallenKeyOpAmpSaturation);
    raw.filter1SallenKeyHighFrequencyDamping = bind(
        ParameterIds::filter1SallenKeyHighFrequencyDamping);
    raw.filter2SallenKeyHighFrequencyDamping = bind(
        ParameterIds::filter2SallenKeyHighFrequencyDamping);
    raw.filter1DiodeLadderSaturation = bind(
        ParameterIds::filter1DiodeLadderSaturation);
    raw.filter2DiodeLadderSaturation = bind(
        ParameterIds::filter2DiodeLadderSaturation);
    raw.filter1DiodeLadderFeedbackClip = bind(
        ParameterIds::filter1DiodeLadderFeedbackClip);
    raw.filter2DiodeLadderFeedbackClip = bind(
        ParameterIds::filter2DiodeLadderFeedbackClip);
    raw.filter1DiodeLadderBias = bind(ParameterIds::filter1DiodeLadderBias);
    raw.filter2DiodeLadderBias = bind(ParameterIds::filter2DiodeLadderBias);
    raw.filter1DiodeLadderStageTilt = bind(
        ParameterIds::filter1DiodeLadderStageTilt);
    raw.filter2DiodeLadderStageTilt = bind(
        ParameterIds::filter2DiodeLadderStageTilt);
    raw.filter1DiodeLadderResonanceLoss = bind(
        ParameterIds::filter1DiodeLadderResonanceLoss);
    raw.filter2DiodeLadderResonanceLoss = bind(
        ParameterIds::filter2DiodeLadderResonanceLoss);
    raw.filter1DiodeLadderResonanceCompensation = bind(
        ParameterIds::filter1DiodeLadderResonanceCompensation);
    raw.filter2DiodeLadderResonanceCompensation = bind(
        ParameterIds::filter2DiodeLadderResonanceCompensation);
    raw.filter1Gain = bind(ParameterIds::filter1Gain);
    raw.filter2Gain = bind(ParameterIds::filter2Gain);
    raw.filter1SteinerDiodeDrive = bind(
        ParameterIds::filter1SteinerDiodeDrive);
    raw.filter2SteinerDiodeDrive = bind(
        ParameterIds::filter2SteinerDiodeDrive);
    raw.filter1SteinerFeedbackClip = bind(
        ParameterIds::filter1SteinerFeedbackClip);
    raw.filter2SteinerFeedbackClip = bind(
        ParameterIds::filter2SteinerFeedbackClip);
    raw.filter1SteinerBias = bind(ParameterIds::filter1SteinerBias);
    raw.filter2SteinerBias = bind(ParameterIds::filter2SteinerBias);
    raw.filter1SteinerPoleSpread = bind(
        ParameterIds::filter1SteinerPoleSpread);
    raw.filter2SteinerPoleSpread = bind(
        ParameterIds::filter2SteinerPoleSpread);
    raw.filter1SteinerResonanceCurve = bind(
        ParameterIds::filter1SteinerResonanceCurve);
    raw.filter2SteinerResonanceCurve = bind(
        ParameterIds::filter2SteinerResonanceCurve);
    raw.filter1SteinerResonanceCompensation = bind(
        ParameterIds::filter1SteinerResonanceCompensation);
    raw.filter2SteinerResonanceCompensation = bind(
        ParameterIds::filter2SteinerResonanceCompensation);
    raw.filter1VactrolRise = bind(ParameterIds::filter1VactrolRise);
    raw.filter2VactrolRise = bind(ParameterIds::filter2VactrolRise);
    raw.filter1VactrolFall = bind(ParameterIds::filter1VactrolFall);
    raw.filter2VactrolFall = bind(ParameterIds::filter2VactrolFall);
    raw.filter1VactrolMemory = bind(ParameterIds::filter1VactrolMemory);
    raw.filter2VactrolMemory = bind(ParameterIds::filter2VactrolMemory);
    raw.filter1VactrolLevelCoupling = bind(
        ParameterIds::filter1VactrolLevelCoupling);
    raw.filter2VactrolLevelCoupling = bind(
        ParameterIds::filter2VactrolLevelCoupling);
    raw.filter1VactrolWarmth = bind(ParameterIds::filter1VactrolWarmth);
    raw.filter2VactrolWarmth = bind(ParameterIds::filter2VactrolWarmth);
    raw.filter1VactrolBleed = bind(ParameterIds::filter1VactrolBleed);
    raw.filter2VactrolBleed = bind(ParameterIds::filter2VactrolBleed);
    raw.filter1Korg35ChipDrive = bind(ParameterIds::filter1Korg35ChipDrive);
    raw.filter2Korg35ChipDrive = bind(ParameterIds::filter2Korg35ChipDrive);
    raw.filter1Korg35FeedbackClip = bind(
        ParameterIds::filter1Korg35FeedbackClip);
    raw.filter2Korg35FeedbackClip = bind(
        ParameterIds::filter2Korg35FeedbackClip);
    raw.filter1Korg35Bias = bind(ParameterIds::filter1Korg35Bias);
    raw.filter2Korg35Bias = bind(ParameterIds::filter2Korg35Bias);
    raw.filter1Korg35FeedbackTone = bind(
        ParameterIds::filter1Korg35FeedbackTone);
    raw.filter2Korg35FeedbackTone = bind(
        ParameterIds::filter2Korg35FeedbackTone);
    raw.filter1Korg35BassLoss = bind(ParameterIds::filter1Korg35BassLoss);
    raw.filter2Korg35BassLoss = bind(ParameterIds::filter2Korg35BassLoss);
    raw.filter1Korg35ResonanceCompensation = bind(
        ParameterIds::filter1Korg35ResonanceCompensation);
    raw.filter2Korg35ResonanceCompensation = bind(
        ParameterIds::filter2Korg35ResonanceCompensation);
    raw.filter1SpectralCentre = bind(ParameterIds::filter1SpectralCentre);
    raw.filter2SpectralCentre = bind(ParameterIds::filter2SpectralCentre);
    raw.filter1SpectralSpan = bind(ParameterIds::filter1SpectralSpan);
    raw.filter2SpectralSpan = bind(ParameterIds::filter2SpectralSpan);
    raw.filter1SpectralDepth = bind(ParameterIds::filter1SpectralDepth);
    raw.filter2SpectralDepth = bind(ParameterIds::filter2SpectralDepth);
    raw.filter1SpectralBands = bind(ParameterIds::filter1SpectralBands);
    raw.filter2SpectralBands = bind(ParameterIds::filter2SpectralBands);
    raw.filter1SpectralWidth = bind(ParameterIds::filter1SpectralWidth);
    raw.filter2SpectralWidth = bind(ParameterIds::filter2SpectralWidth);
    raw.filter1SpectralPattern = bind(ParameterIds::filter1SpectralPattern);
    raw.filter2SpectralPattern = bind(ParameterIds::filter2SpectralPattern);
    raw.filter1SpectralShift = bind(ParameterIds::filter1SpectralShift);
    raw.filter2SpectralShift = bind(ParameterIds::filter2SpectralShift);
    raw.filter1SpectralContrast = bind(
        ParameterIds::filter1SpectralContrast);
    raw.filter2SpectralContrast = bind(
        ParameterIds::filter2SpectralContrast);
    raw.filter1SpectralTilt = bind(ParameterIds::filter1SpectralTilt);
    raw.filter2SpectralTilt = bind(ParameterIds::filter2SpectralTilt);
    raw.filter1Slope = bind(ParameterIds::filter1Slope);
    raw.filter2Slope = bind(ParameterIds::filter2Slope);
    raw.filter1Enabled = bind(ParameterIds::filter1Enabled);
    raw.filter2Enabled = bind(ParameterIds::filter2Enabled);
    raw.filter1DistortionType = bind(ParameterIds::filter1DistortionType);
    raw.filter2DistortionType = bind(ParameterIds::filter2DistortionType);
    raw.filter1Drive = bind(ParameterIds::filter1Drive);
    raw.filter2Drive = bind(ParameterIds::filter2Drive);
    raw.filter1DistortionPlacement = bind(
        ParameterIds::filter1DistortionPlacement);
    raw.filter2DistortionPlacement = bind(
        ParameterIds::filter2DistortionPlacement);
    raw.mix = bind(ParameterIds::mix);
    raw.output = bind(ParameterIds::output);
    raw.bypass = bind(ParameterIds::bypass);
    masterSequencerEnabled = bind("sequencerMasterEnabled");
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
    {
        auto& bankRaw = bank == 0 ? raw : extraBanks[static_cast<size_t>(bank - 1)];
        bankRaw.sequencerEnabled = bind(dusk::sequencer::bankId("sequencerEnabled", bank));
        bankRaw.sequencerHostSync = bind(dusk::sequencer::bankId("sequencerHostSync", bank));
        bankRaw.sequencerRate = bind(dusk::sequencer::bankId("sequencerRate", bank));
        bankRaw.sequencerStart = bind(dusk::sequencer::bankId("sequencerStart", bank));
        bankRaw.sequencerEnd = bind(dusk::sequencer::bankId("sequencerEnd", bank));
        bankRaw.sequencerDirection = bind(dusk::sequencer::bankId("sequencerDirection", bank));
        bankRaw.sequencerDirectionMode = bind(dusk::sequencer::bankId("sequencerDirectionMode", bank));
        bankRaw.sequencerBipolar = bind(dusk::sequencer::bankId("sequencerBipolar", bank));
        bankRaw.sequencerUnipolarNegative = bind(dusk::sequencer::bankId("sequencerUnipolarNegative", bank));
        bankRaw.sequencerAttack = bind(dusk::sequencer::bankId("sequencerAttack", bank));
        bankRaw.sequencerRelease = bind(dusk::sequencer::bankId("sequencerRelease", bank));
        bankRaw.sequencerPeak = bind(dusk::sequencer::bankId("sequencerPeak", bank));
        bankRaw.sequencerMove = bind(dusk::sequencer::bankId("sequencerMove", bank));
        for (int step = 0; step < dusk::sequencer::stepCount; ++step)
        {
            const auto index = static_cast<size_t>(step);
            bankRaw.sequencerSteps[index] = bind(
                dusk::sequencer::stepParameterId(step, bank));
        }
        for (int slot = 0; slot < dusk::sequencer::targetSlotCount; ++slot)
        {
            const auto index = static_cast<size_t>(slot);
            bankRaw.sequencerTargets[index] = bind(
                dusk::sequencer::targetParameterId(slot, bank));
            bankRaw.sequencerTargetEnabled[index] = bind(
                dusk::sequencer::targetEnabledParameterId(slot, bank));
            bankRaw.sequencerTargetDepth[index] = bind(
                dusk::sequencer::targetDepthParameterId(slot, bank));
            bankRaw.sequencerTargetPhase[index] = bind(dusk::sequencer::targetPhaseParameterId(slot, bank));
        }
    }
    raw.sequencerGateShortLength = bind("sequencerGateShortLength");
    raw.sequencerGateLongLength = bind("sequencerGateLongLength");
    raw.sequencerGateAttack = bind("sequencerGateAttack");
    raw.sequencerGateRelease = bind("sequencerGateRelease");
    raw.sequencerGateMode = bind("sequencerGateMode");
    for (int step = 0; step < dusk::sequencer::stepCount; ++step)
        raw.sequencerGateSteps[static_cast<size_t>(step)] = bind(dusk::sequencer::gateStepParameterId(step));
    const std::array<const char*, 8> envIds { "envSensitivity","envAttack","envRelease","envHP","envLP","envDepth","envEnabled","envExternal" };
    for (size_t i=0; i<envIds.size(); ++i) envControls[i] = bind(envIds[i]);
    for (int i=0; i<dusk::envelope::slotCount; ++i)
    {
        envChoices[static_cast<size_t>(i)] = bind(dusk::sequencer::envTargetId(i));
        envDepths[static_cast<size_t>(i)] = bind(dusk::sequencer::envTargetDepthId(i));
        envEnabledSlots[static_cast<size_t>(i)] = bind(dusk::sequencer::envTargetEnabledId(i));
    }
    for (size_t target = 0; target < dusk::sequencer::targets.size(); ++target)
    {
        const auto& info = dusk::sequencer::targets[target];
        auto* parameter = parameters.getParameter(info.parameterId);
        sequencerTargetParameters[target] = parameter;
        using Response = dusk::sequencer::TargetResponse;
        const bool mirrored = info.response == Response::mirrored ||
            (info.response == Response::automatic &&
                (dynamic_cast<juce::AudioParameterBool*>(parameter) != nullptr ||
                 dynamic_cast<juce::AudioParameterChoice*>(parameter) != nullptr));
        if (mirrored && parameter != nullptr)
        {
            if (dynamic_cast<juce::AudioParameterBool*>(parameter) != nullptr)
                sequencerSelectorChoiceCounts[target] = 2;
            else if (dynamic_cast<juce::AudioParameterChoice*>(parameter) != nullptr)
                sequencerSelectorChoiceCounts[target] = parameter->getNumSteps();
            else
            {
                const auto& range = parameter->getNormalisableRange();
                sequencerSelectorChoiceCounts[target] = range.interval > 0.0f
                    ? juce::jmax(1, juce::roundToInt((range.end-range.start)/range.interval)+1) : 0;
            }
        }
    }
}

float DuskAudioProcessor::load(const std::atomic<float>* value) noexcept
{
    const float loaded = value != nullptr
        ? value->load(std::memory_order_relaxed) : 0.0f;
    return std::isfinite(loaded) ? loaded : 0.0f;
}

dusk::sequencer::TargetLayout DuskAudioProcessor::sequencerTargetLayout() const noexcept
{
    dusk::sequencer::TargetLayout layout;
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
    {
        const auto& bankRaw = bankPointers(bank);
        for (size_t slot = 0; slot < bankRaw.sequencerTargets.size(); ++slot)
            layout.choices[static_cast<size_t>(bank)][slot] = juce::roundToInt(load(bankRaw.sequencerTargets[slot]));
    }
    return layout;
}

bool DuskAudioProcessor::validateSequencerTargetState(const juce::ValueTree& state)
{
    using namespace dusk::sequencer;
    TargetLayout layout;
    for (int bank = 0; bank < bankCount; ++bank)
        for (int slot = 0; slot < targetSlotCount; ++slot)
        {
            const auto id = targetParameterId(slot, bank);
            int matches = 0;
            for (int i = 0; i < state.getNumChildren(); ++i)
            {
                const auto child = state.getChild(i);
                if (child.getProperty("id").toString() != id) continue;
                if (++matches != 1 || !child.hasProperty("value")) return false;
                const auto valueText = child.getProperty("value").toString();
                const auto* begin = valueText.toRawUTF8();
                const auto* end = begin + valueText.getNumBytesAsUTF8();
                double value = 0.0;
                const auto parsed = std::from_chars(begin, end, value);
                if (parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value) || value < 0.0
                    || value > static_cast<double>(targets.size()) || std::floor(value) != value) return false;
                layout.choices[static_cast<size_t>(bank)][static_cast<size_t>(slot)] = static_cast<int>(value);
            }
            if (matches != 1) return false;
        }
    return layout.valid();
}

int DuskAudioProcessor::assignedSequencerBank(int targetChoice) const noexcept
{
    if (!dusk::sequencer::TargetLayout::validChoice(targetChoice)) return -1;
    // Label colour follows ownership, not enabled state.
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
        for (auto* choice : bankPointers(bank).sequencerTargets)
            if (dusk::sequencer::targetChoicesSharePosition(juce::roundToInt(load(choice)), targetChoice)) return bank;
    return -1;
}

dca::targetOwnership::DropPlan DuskAudioProcessor::planSequencerTargetDrop(int choice, int bank) const noexcept
{
    return sequencerTargetLayout().plan(choice, bank);
}

void DuskAudioProcessor::setSequencerTargetValue(const juce::String& id, float value)
{
    if (auto* parameter = parameters.getParameter(id))
    {
        const auto normalised = parameter->convertTo0to1(value);
        if (parameter->getValue() == normalised) return;
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(normalised);
        parameter->endChangeGesture();
    }
}

bool DuskAudioProcessor::commitSequencerTargetDrop(int choice, int bank, dca::targetOwnership::Location expectedOwner)
{
    using namespace dusk::sequencer;
    using dca::targetOwnership::DropKind;
    {
        const juce::ScopedLock lock(midiStateLock);
        // Recheck ownership and capacity after the asynchronous confirmation.
        const auto plan = sequencerTargetLayout().plan(choice, bank);
        if (!(plan.source == expectedOwner)) return false;
        if (plan.kind == DropKind::unchanged) return true;
        if (plan.kind != DropKind::add && plan.kind != DropKind::move) return false;
        const int slot = plan.destination.slot;
        if (plan.kind == DropKind::move)
        {
            const auto& source = bankPointers(plan.source.bank);
            const auto index = static_cast<size_t>(plan.source.slot);
            const auto depth = load(source.sequencerTargetDepth[index]);
            const auto phase = load(source.sequencerTargetPhase[index]);
            const auto enabled = load(source.sequencerTargetEnabled[index]);
            // Clear source before publishing destination; no duplicate exists during the edit.
            setSequencerTargetValue(targetParameterId(plan.source.slot, plan.source.bank), 0.0f);
            setSequencerTargetValue(targetDepthParameterId(slot, bank), depth);
            setSequencerTargetValue(targetPhaseParameterId(slot, bank), phase);
            setSequencerTargetValue(targetEnabledParameterId(slot, bank), enabled);
        }
        else
        {
            setSequencerTargetValue(targetDepthParameterId(slot, bank), 1.0f);
            setSequencerTargetValue(targetPhaseParameterId(slot, bank), 0.0f);
            setSequencerTargetValue(targetEnabledParameterId(slot, bank), 1.0f);
        }
        setSequencerTargetValue(targetParameterId(slot, bank), static_cast<float>(choice));
    }
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
    return true;
}

void DuskAudioProcessor::removeSequencerTarget(int bank, int slot)
{
    using namespace dusk::sequencer;
    if (!juce::isPositiveAndBelow(bank, bankCount) || !juce::isPositiveAndBelow(slot, targetSlotCount)) return;
    {
        const juce::ScopedLock lock(midiStateLock);
        setSequencerTargetValue(targetParameterId(slot, bank), 0.0f);
    }
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

void DuskAudioProcessor::randomiseSequencerTargets(int bank)
{
    using namespace dusk::sequencer;
    if (!juce::isPositiveAndBelow(bank, bankCount)) return;
    {
        const juce::ScopedLock lock(midiStateLock);
        const auto layout = sequencerTargetLayout();
        if (!layout.valid()) return;
        juce::Random random;
        const auto replacement = layout.randomBank(bank, [&random](int count) { return random.nextInt(count); });
        // Clear the whole edited bank before reassigning, so slot permutations cannot duplicate targets.
        for (int slot = 0; slot < targetSlotCount; ++slot)
            setSequencerTargetValue(targetParameterId(slot, bank), 0.0f);
        for (int slot = 0; slot < targetSlotCount; ++slot)
        {
            setSequencerTargetValue(targetEnabledParameterId(slot, bank), random.nextBool() ? 1.0f : 0.0f);
            setSequencerTargetValue(targetDepthParameterId(slot, bank), random.nextFloat());
            setSequencerTargetValue(targetParameterId(slot, bank), static_cast<float>(replacement[static_cast<size_t>(slot)]));
        }
    }
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

DuskAudioProcessor::TargetHighlights DuskAudioProcessor::getTargetHighlights() const noexcept
{
    using namespace dusk::sequencer;
    TargetHighlights result;
    result.sequencerOwners = sequencerTargetLayout().owners();
    for (auto* target : envChoices)
    {
        const auto choice = juce::roundToInt(load(target));
        if (isEnvelopeDestination(choice))
            result.envelopeOwners[static_cast<size_t>(canonicalTargetChoice(choice))] = true;
    }
    return result;
}

bool DuskAudioProcessor::isEnvelopeTargetAssigned(int choice) const noexcept
{
    using namespace dusk::sequencer;
    if (!isEnvelopeDestination(choice)) return false;
    const int canonical=canonicalTargetChoice(choice);
    for (auto* target : envChoices)
        if (canonicalTargetChoice(juce::roundToInt(load(target)))==canonical) return true;
    return false;
}

bool DuskAudioProcessor::addEnvelopeTarget(int choice)
{
    using namespace dusk::sequencer;
    if (!isEnvelopeDestination(choice) || isEnvelopeTargetAssigned(choice)) return false;
    const juce::ScopedLock lock(midiStateLock);
    for (int slot=0;slot<dusk::envelope::slotCount;++slot)
        if (load(envChoices[static_cast<size_t>(slot)])==0)
        {
            setSequencerTargetValue(envTargetDepthId(slot),1);
            setSequencerTargetValue(envTargetEnabledId(slot),1);
            setSequencerTargetValue(envTargetId(slot),static_cast<float>(choice));
            updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
            return true;
        }
    return false;
}

void DuskAudioProcessor::removeEnvelopeTarget(int slot)
{
    if (slot<0 || slot>=dusk::envelope::slotCount) return;
    setSequencerTargetValue(dusk::sequencer::envTargetId(slot),0);
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

std::array<std::uint32_t, dusk::envelope::historySize> DuskAudioProcessor::envelopeDisplay() const noexcept
{
    std::array<std::uint32_t, dusk::envelope::historySize> result {};
    if (!isEnvelopeEffective()) return result;
    auto write=envHistoryWrite.load(std::memory_order_acquire);
    for (size_t i=0;i<result.size();++i)
        result[i]=envHistory[(write+i)%result.size()].load(std::memory_order_relaxed);
    return result;
}

bool DuskAudioProcessor::isSequencerTargetAssigned(int targetChoice) const noexcept
{ return assignedSequencerBank(targetChoice) >= 0; }
float DuskAudioProcessor::applySequencerFrames(int targetChoice, float baseValue,
    const std::array<dusk::sequencer::ModulationFrame, dusk::sequencer::bankCount>& frames) const noexcept
{
    if (targetChoice <= 0 || targetChoice > static_cast<int>(sequencerTargetParameters.size())) return baseValue;
    auto* parameter = sequencerTargetParameters[static_cast<size_t>(targetChoice - 1)];
    if (parameter == nullptr) return baseValue;
    const int frameChoice = dusk::sequencer::canonicalTargetChoice(targetChoice);
    bool assigned = false;
    for (const auto& frame : frames) assigned = assigned || frame[static_cast<size_t>(frameChoice)].assigned;
    auto& animated = sequencerAnimatedNormalised[static_cast<size_t>(targetChoice - 1)];
    const float envAmount = envAmounts[static_cast<size_t>(frameChoice)];
    const bool envAssigned = envAmount != 0.0f;
    if (!assigned && !envAssigned) { animated.store(-1.0f, std::memory_order_relaxed); return baseValue; }
    const float base = juce::jlimit(0.0f, 1.0f, parameter->convertTo0to1(baseValue));
    const int selectorChoiceCount = sequencerSelectorChoiceCounts[static_cast<size_t>(targetChoice - 1)];
    float value = targetChoice == dusk::sequencer::bypassTargetChoice
        ? dusk::sequencer::combineBypassAsPower(base, frames)
        : dusk::sequencer::combineModulation(base, frames, frameChoice, selectorChoiceCount);
    if (envAssigned)
    {
        if (selectorChoiceCount == 0)
            value = dusk::envelope::modulate(value,envBlockLevel,envAmount);
        else if (std::abs(envAmount)>=0.5f)
        {
            const bool on=(envBlockLevel>=0.5f)==(envAmount>0.0f);
            value=(on != (targetChoice==dusk::sequencer::bypassTargetChoice)) ? 1.0f : 0.0f;
        }
    }
    const float actual = parameter->convertFrom0to1(value);
    animated.store(selectorChoiceCount > 0 ? parameter->convertTo0to1(actual) : value, std::memory_order_relaxed);
    return actual;
}
std::optional<float> DuskAudioProcessor::getSequencerAnimatedNormalised(const juce::String& parameterId) const noexcept
{
    return getSequencerAnimatedNormalised(dusk::sequencer::targetChoiceForParameter(parameterId));
}

std::optional<float> DuskAudioProcessor::getSequencerAnimatedNormalised(int choice) const noexcept
{
    if (choice <= 0 || choice > static_cast<int>(sequencerAnimatedNormalised.size())) return std::nullopt;
    // Most controls are not modulated. Avoid ownership scans for those
    // whose audio-thread animation snapshot is already inactive.
    const float value = sequencerAnimatedNormalised[static_cast<size_t>(choice - 1)].load(std::memory_order_relaxed);
    if (!std::isfinite(value) || value < 0.0f) return std::nullopt;
    if ((!(load(masterSequencerEnabled) >= 0.5f && isSequencerTargetAssigned(choice))
            && !(isEnvelopeEffective() && isEnvelopeTargetAssigned(choice)))
        || lastCallbackWasBypassed.load(std::memory_order_relaxed)) return std::nullopt;
    const auto lastCallback = lastProcessBlockMs.load(std::memory_order_relaxed);
    if (lastCallback == 0 || juce::Time::getMillisecondCounter() - lastCallback > 250u) return std::nullopt;
    return juce::jlimit(0.0f, 1.0f, value);
}

bool DuskAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    const auto sidechain=layouts.getChannelSet(true,1);
    return input == output
        && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
        && (sidechain.isDisabled() || sidechain == juce::AudioChannelSet::mono() || sidechain == juce::AudioChannelSet::stereo());
}

void DuskAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    currentSampleRate = juce::jmax(1.0, sampleRate);
    coreAsymmetryDcCoefficient = onePoleCoefficient(
        5.0f, currentSampleRate);
    rectifyDcCoefficient = onePoleCoefficient(18.0f, currentSampleRate);
    crackleDcCoefficient = onePoleCoefficient(22.0f, currentSampleRate);
    lightningDcCoefficient = onePoleCoefficient(28.0f, currentSampleRate);
    ampDcCoefficient = onePoleCoefficient(24.0f, currentSampleRate);
    ampToneCoefficient = onePoleCoefficient(9000.0f, currentSampleRate);
    bumpyDcCoefficient = onePoleCoefficient(22.0f, currentSampleRate);
    bumpyToneCoefficient = onePoleCoefficient(1450.0f, currentSampleRate);
    asymmetricalDcCoefficient = onePoleCoefficient(22.0f, currentSampleRate);
    razorToneCoefficient = onePoleCoefficient(2100.0f, currentSampleRate);
    razorDcCoefficient = onePoleCoefficient(26.0f, currentSampleRate);
    distortionCombDampingCoefficient = onePoleCoefficient(
        7600.0f, currentSampleRate);
    stressedDcCoefficient = onePoleCoefficient(26.0f, currentSampleRate);
    samuraiToneCoefficient = onePoleCoefficient(2700.0f, currentSampleRate);
    samuraiDcCoefficient = onePoleCoefficient(28.0f, currentSampleRate);
    freshToneCoefficient = onePoleCoefficient(3400.0f, currentSampleRate);
    fuzzDcCoefficient = onePoleCoefficient(18.0f, currentSampleRate);
    fuzzToneCoefficient = onePoleCoefficient(5200.0f, currentSampleRate);
    prepareCombState();
    resetProcessingState();

    const auto resetSmoother = [this](LinearSmoother& smoother, float value)
    {
        smoother.reset(currentSampleRate, smoothingSeconds);
        smoother.setCurrentAndTargetValue(value);
    };
    const auto resetNonlinearSmoother = [this](
        LinearSmoother& smoother, float value)
    {
        smoother.reset(currentSampleRate, nonlinearSmoothingSeconds);
        smoother.setCurrentAndTargetValue(value);
    };
    const std::array<const std::atomic<float>*, filterEngineCount> drives {
        raw.filter1Drive, raw.filter2Drive
    };
    const std::array<const std::atomic<float>*, filterEngineCount>
        filterTypes { raw.filter1Type, raw.filter2Type };
    const std::array<const std::atomic<float>*, filterEngineCount> cutoffs {
        raw.filter1Cutoff, raw.filter2Cutoff
    };
    const std::array<const std::atomic<float>*, filterEngineCount> resonances {
        raw.filter1Resonance, raw.filter2Resonance
    };
    const std::array<const std::atomic<float>*, filterEngineCount>
        resonanceShapes {
            raw.filter1ResonanceShape, raw.filter2ResonanceShape
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        resonanceLimits {
            raw.filter1ResonanceLimit, raw.filter2ResonanceLimit
        };
    const std::array<const std::atomic<float>*, filterEngineCount> bassLosses {
        raw.filter1BassLoss, raw.filter2BassLoss
    };
    const std::array<const std::atomic<float>*, filterEngineCount>
        coreSaturations {
            raw.filter1CoreSaturation, raw.filter2CoreSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        saturationAsymmetries {
            raw.filter1SaturationAsymmetry,
            raw.filter2SaturationAsymmetry
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        poleSpreads {
            raw.filter1PoleSpread, raw.filter2PoleSpread
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        feedbacks {
            raw.filter1Feedback, raw.filter2Feedback
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        feedbackLimits {
            raw.filter1FeedbackLimit, raw.filter2FeedbackLimit
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        ladderStageSaturations {
            raw.filter1LadderStageSaturation,
            raw.filter2LadderStageSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        ladderFeedbackSaturations {
            raw.filter1LadderFeedbackSaturation,
            raw.filter2LadderFeedbackSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        ladderResonanceCompensations {
            raw.filter1LadderResonanceCompensation,
            raw.filter2LadderResonanceCompensation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        otaCellDrives {
            raw.filter1OtaCellDrive, raw.filter2OtaCellDrive
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        otaFeedbackDampings {
            raw.filter1OtaFeedbackDamping,
            raw.filter2OtaFeedbackDamping
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        otaResonanceCompensations {
            raw.filter1OtaResonanceCompensation,
            raw.filter2OtaResonanceCompensation
        };
    const std::array<const std::atomic<float>*, filterEngineCount> combModes {
        raw.filter1CombMode, raw.filter2CombMode
    };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combFrequencies { raw.filter1CombFrequency, raw.filter2CombFrequency };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combFeedbacks { raw.filter1CombFeedback, raw.filter2CombFeedback };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combDampings { raw.filter1CombDamping, raw.filter2CombDamping };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combFineTunes { raw.filter1CombFineTune, raw.filter2CombFineTune };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combPolarities { raw.filter1CombPolarity, raw.filter2CombPolarity };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combStereoSpreads {
            raw.filter1CombStereoSpread, raw.filter2CombStereoSpread
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combDispersions { raw.filter1CombDispersion, raw.filter2CombDispersion };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combLoopSaturations {
            raw.filter1CombLoopSaturation, raw.filter2CombLoopSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        combFeedbackLimits {
            raw.filter1CombFeedbackLimit, raw.filter2CombFeedbackLimit
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantVowels { raw.filter1FormantVowel, raw.filter2FormantVowel };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantShifts { raw.filter1FormantShift, raw.filter2FormantShift };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantFocuses { raw.filter1FormantFocus, raw.filter2FormantFocus };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantOneLevels {
            raw.filter1FormantOneLevel, raw.filter2FormantOneLevel
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantTwoLevels {
            raw.filter1FormantTwoLevel, raw.filter2FormantTwoLevel
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantThreeLevels {
            raw.filter1FormantThreeLevel, raw.filter2FormantThreeLevel
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantBandwidths {
            raw.filter1FormantBandwidth, raw.filter2FormantBandwidth
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantSpreads { raw.filter1FormantSpread, raw.filter2FormantSpread };
    const std::array<const std::atomic<float>*, filterEngineCount>
        formantTilts { raw.filter1FormantTilt, raw.filter2FormantTilt };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserFrequencies {
            raw.filter1PhaserFrequency, raw.filter2PhaserFrequency
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserFeedbacks {
            raw.filter1PhaserFeedback, raw.filter2PhaserFeedback
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserDepths { raw.filter1PhaserDepth, raw.filter2PhaserDepth };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserStages { raw.filter1PhaserStages, raw.filter2PhaserStages };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserSpreads { raw.filter1PhaserSpread, raw.filter2PhaserSpread };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserSkews { raw.filter1PhaserSkew, raw.filter2PhaserSkew };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserDampings { raw.filter1PhaserDamping, raw.filter2PhaserDamping };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserStageSaturations {
            raw.filter1PhaserStageSaturation,
            raw.filter2PhaserStageSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        phaserStereos { raw.filter1PhaserStereo, raw.filter2PhaserStereo };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalFrequencies {
            raw.filter1ModalFrequency, raw.filter2ModalFrequency
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalDecays { raw.filter1ModalDecay, raw.filter2ModalDecay };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalBodies { raw.filter1ModalBody, raw.filter2ModalBody };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalModes { raw.filter1ModalModes, raw.filter2ModalModes };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalRatios { raw.filter1ModalRatio, raw.filter2ModalRatio };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalInharmonicities {
            raw.filter1ModalInharmonicity, raw.filter2ModalInharmonicity
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalDecayTilts {
            raw.filter1ModalDecayTilt, raw.filter2ModalDecayTilt
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalDampings { raw.filter1ModalDamping, raw.filter2ModalDamping };
    const std::array<const std::atomic<float>*, filterEngineCount>
        modalExcitations {
            raw.filter1ModalExcitation, raw.filter2ModalExcitation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        sallenKeyQCurves {
            raw.filter1SallenKeyQCurve, raw.filter2SallenKeyQCurve
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        sallenKeyCellGains {
            raw.filter1SallenKeyCellGain, raw.filter2SallenKeyCellGain
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        sallenKeyStageCouplings {
            raw.filter1SallenKeyStageCoupling,
            raw.filter2SallenKeyStageCoupling
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        sallenKeyComponentVariations {
            raw.filter1SallenKeyComponentVariation,
            raw.filter2SallenKeyComponentVariation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        sallenKeyOpAmpSaturations {
            raw.filter1SallenKeyOpAmpSaturation,
            raw.filter2SallenKeyOpAmpSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        sallenKeyHighFrequencyDampings {
            raw.filter1SallenKeyHighFrequencyDamping,
            raw.filter2SallenKeyHighFrequencyDamping
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        diodeLadderSaturations {
            raw.filter1DiodeLadderSaturation,
            raw.filter2DiodeLadderSaturation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        diodeLadderFeedbackClips {
            raw.filter1DiodeLadderFeedbackClip,
            raw.filter2DiodeLadderFeedbackClip
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        diodeLadderBiases {
            raw.filter1DiodeLadderBias, raw.filter2DiodeLadderBias
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        diodeLadderStageTilts {
            raw.filter1DiodeLadderStageTilt,
            raw.filter2DiodeLadderStageTilt
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        diodeLadderResonanceLosses {
            raw.filter1DiodeLadderResonanceLoss,
            raw.filter2DiodeLadderResonanceLoss
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        diodeLadderResonanceCompensations {
            raw.filter1DiodeLadderResonanceCompensation,
            raw.filter2DiodeLadderResonanceCompensation
        };
    const std::array<const std::atomic<float>*, filterEngineCount> filterGains {
        raw.filter1Gain, raw.filter2Gain
    };
    const std::array<const std::atomic<float>*, filterEngineCount>
        steinerDiodeDrives {
            raw.filter1SteinerDiodeDrive, raw.filter2SteinerDiodeDrive
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        steinerFeedbackClips {
            raw.filter1SteinerFeedbackClip, raw.filter2SteinerFeedbackClip
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        steinerBiases { raw.filter1SteinerBias, raw.filter2SteinerBias };
    const std::array<const std::atomic<float>*, filterEngineCount>
        steinerPoleSpreads {
            raw.filter1SteinerPoleSpread, raw.filter2SteinerPoleSpread
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        steinerResonanceCurves {
            raw.filter1SteinerResonanceCurve,
            raw.filter2SteinerResonanceCurve
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        steinerResonanceCompensations {
            raw.filter1SteinerResonanceCompensation,
            raw.filter2SteinerResonanceCompensation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        vactrolRises { raw.filter1VactrolRise, raw.filter2VactrolRise };
    const std::array<const std::atomic<float>*, filterEngineCount>
        vactrolFalls { raw.filter1VactrolFall, raw.filter2VactrolFall };
    const std::array<const std::atomic<float>*, filterEngineCount>
        vactrolMemories {
            raw.filter1VactrolMemory, raw.filter2VactrolMemory
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        vactrolLevelCouplings {
            raw.filter1VactrolLevelCoupling,
            raw.filter2VactrolLevelCoupling
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        vactrolWarmths {
            raw.filter1VactrolWarmth, raw.filter2VactrolWarmth
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        vactrolBleeds {
            raw.filter1VactrolBleed, raw.filter2VactrolBleed
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        korg35ChipDrives {
            raw.filter1Korg35ChipDrive, raw.filter2Korg35ChipDrive
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        korg35FeedbackClips {
            raw.filter1Korg35FeedbackClip, raw.filter2Korg35FeedbackClip
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        korg35Biases { raw.filter1Korg35Bias, raw.filter2Korg35Bias };
    const std::array<const std::atomic<float>*, filterEngineCount>
        korg35FeedbackTones {
            raw.filter1Korg35FeedbackTone, raw.filter2Korg35FeedbackTone
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        korg35BassLosses {
            raw.filter1Korg35BassLoss, raw.filter2Korg35BassLoss
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        korg35ResonanceCompensations {
            raw.filter1Korg35ResonanceCompensation,
            raw.filter2Korg35ResonanceCompensation
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralCentres {
            raw.filter1SpectralCentre, raw.filter2SpectralCentre
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralSpans { raw.filter1SpectralSpan, raw.filter2SpectralSpan };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralDepths { raw.filter1SpectralDepth, raw.filter2SpectralDepth };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralBands { raw.filter1SpectralBands, raw.filter2SpectralBands };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralWidths { raw.filter1SpectralWidth, raw.filter2SpectralWidth };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralPatterns {
            raw.filter1SpectralPattern, raw.filter2SpectralPattern
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralShifts { raw.filter1SpectralShift, raw.filter2SpectralShift };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralContrasts {
            raw.filter1SpectralContrast, raw.filter2SpectralContrast
        };
    const std::array<const std::atomic<float>*, filterEngineCount>
        spectralTilts { raw.filter1SpectralTilt, raw.filter2SpectralTilt };
    const std::array<const std::atomic<float>*, filterEngineCount>
        architectures {
            raw.filter1Architecture, raw.filter2Architecture
        };
    const std::array<const std::atomic<float>*, filterEngineCount> slopes {
        raw.filter1Slope, raw.filter2Slope
    };
    const std::array<const std::atomic<float>*, filterEngineCount> enabled {
        raw.filter1Enabled, raw.filter2Enabled
    };
    const std::array<const std::atomic<float>*, filterEngineCount> types {
        raw.filter1DistortionType, raw.filter2DistortionType
    };
    for (int engine = 0; engine < filterEngineCount; ++engine)
    {
        const auto index = static_cast<size_t>(engine);
        resetSmoother(driveValue[index], juce::jlimit(
            0.0f, 1.0f, load(drives[index]) * 0.01f));
        resetSmoother(filterTypeValue[index], juce::jlimit(
            0.0f, 8.0f, load(filterTypes[index])));
        resetSmoother(cutoffValue[index], juce::jlimit(
            20.0f, 20000.0f, load(cutoffs[index])));
        resetSmoother(resonanceValue[index], juce::jlimit(
            0.0f, 1.0f, load(resonances[index]) * 0.01f));
        resetSmoother(resonanceShapeValue[index], juce::jlimit(
            -1.0f, 1.0f, load(resonanceShapes[index]) * 0.01f));
        resetSmoother(resonanceLimitValue[index], juce::jlimit(
            0.0f, 1.0f, load(resonanceLimits[index]) * 0.01f));
        resetSmoother(bassLossValue[index], juce::jlimit(
            0.0f, 1.0f, load(bassLosses[index]) * 0.01f));
        coreSaturationValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        coreSaturationValue[index].setCurrentAndTargetValue(juce::jlimit(
            0.0f, 1.0f, load(coreSaturations[index]) * 0.01f));
        saturationAsymmetryValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        saturationAsymmetryValue[index].setCurrentAndTargetValue(
            juce::jlimit(-1.0f, 1.0f,
                load(saturationAsymmetries[index]) * 0.01f));
        resetSmoother(poleSpreadValue[index], juce::jlimit(
            0.0f, 1.0f, load(poleSpreads[index]) * 0.01f));
        feedbackValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        feedbackValue[index].setCurrentAndTargetValue(juce::jlimit(
            0.0f, 1.0f, load(feedbacks[index]) * 0.01f));
        feedbackLimitValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        feedbackLimitValue[index].setCurrentAndTargetValue(juce::jlimit(
            0.0f, 1.0f, load(feedbackLimits[index]) * 0.01f));
        ladderStageSaturationValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        ladderStageSaturationValue[index].setCurrentAndTargetValue(
            juce::jlimit(0.0f, 1.0f,
                load(ladderStageSaturations[index]) * 0.01f));
        ladderFeedbackSaturationValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        ladderFeedbackSaturationValue[index].setCurrentAndTargetValue(
            juce::jlimit(0.0f, 1.0f,
                load(ladderFeedbackSaturations[index]) * 0.01f));
        ladderResonanceCompensationValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        ladderResonanceCompensationValue[index].setCurrentAndTargetValue(
            juce::jlimit(0.0f, 1.0f,
                load(ladderResonanceCompensations[index]) * 0.01f));
        otaCellDriveValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        otaCellDriveValue[index].setCurrentAndTargetValue(juce::jlimit(
            0.0f, 1.0f, load(otaCellDrives[index]) * 0.01f));
        otaFeedbackDampingValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        otaFeedbackDampingValue[index].setCurrentAndTargetValue(juce::jlimit(
            0.0f, 1.0f, load(otaFeedbackDampings[index]) * 0.01f));
        otaResonanceCompensationValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        otaResonanceCompensationValue[index].setCurrentAndTargetValue(
            juce::jlimit(0.0f, 1.0f,
                load(otaResonanceCompensations[index]) * 0.01f));
        combFrequencyValue[index].reset(
            currentSampleRate, combFrequencySmoothingSeconds);
        combFrequencyValue[index].setCurrentAndTargetValue(juce::jlimit(
            20.0f, 8000.0f, load(combFrequencies[index])));
        resetSmoother(combFeedbackValue[index], juce::jlimit(
            0.0f, 1.0f, load(combFeedbacks[index]) * 0.01f));
        resetSmoother(combDampingValue[index], juce::jlimit(
            0.0f, 1.0f, load(combDampings[index]) * 0.01f));
        resetSmoother(combFineTuneValue[index], juce::jlimit(
            -100.0f, 100.0f, load(combFineTunes[index])));
        resetSmoother(combPolarityValue[index], juce::jlimit(
            -1.0f, 1.0f, load(combPolarities[index]) * 0.01f));
        resetSmoother(combStereoSpreadValue[index], juce::jlimit(
            -100.0f, 100.0f, load(combStereoSpreads[index])));
        resetSmoother(combDispersionValue[index], juce::jlimit(
            0.0f, 1.0f, load(combDispersions[index]) * 0.01f));
        resetSmoother(combLoopSaturationValue[index], juce::jlimit(
            0.0f, 1.0f, load(combLoopSaturations[index]) * 0.01f));
        resetSmoother(combFeedbackLimitValue[index], juce::jlimit(
            0.0f, 1.0f, load(combFeedbackLimits[index]) * 0.01f));
        resetNonlinearSmoother(formantVowelValue[index], juce::jlimit(
            0.0f, 100.0f, load(formantVowels[index])));
        resetNonlinearSmoother(formantShiftValue[index], juce::jlimit(
            -24.0f, 24.0f, load(formantShifts[index])));
        resetNonlinearSmoother(formantFocusValue[index], juce::jlimit(
            0.0f, 100.0f, load(formantFocuses[index])));
        resetNonlinearSmoother(formantOneLevelValue[index], juce::jlimit(
            0.0f, 200.0f, load(formantOneLevels[index])));
        resetNonlinearSmoother(formantTwoLevelValue[index], juce::jlimit(
            0.0f, 200.0f, load(formantTwoLevels[index])));
        resetNonlinearSmoother(formantThreeLevelValue[index], juce::jlimit(
            0.0f, 200.0f, load(formantThreeLevels[index])));
        resetNonlinearSmoother(formantBandwidthValue[index], juce::jlimit(
            50.0f, 200.0f, load(formantBandwidths[index])));
        resetNonlinearSmoother(formantSpreadValue[index], juce::jlimit(
            -100.0f, 100.0f, load(formantSpreads[index])));
        resetNonlinearSmoother(formantTiltValue[index], juce::jlimit(
            -100.0f, 100.0f, load(formantTilts[index])));
        phaserFrequencyValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        phaserFrequencyValue[index].setCurrentAndTargetValue(juce::jlimit(
            20.0f, 20000.0f, load(phaserFrequencies[index])));
        resetNonlinearSmoother(phaserFeedbackValue[index], juce::jlimit(
            -95.0f, 95.0f, load(phaserFeedbacks[index])));
        resetNonlinearSmoother(phaserDepthValue[index], juce::jlimit(
            0.0f, 100.0f, load(phaserDepths[index])));
        resetNonlinearSmoother(phaserStagesValue[index], juce::jlimit(
            2.0f, 12.0f, load(phaserStages[index])));
        resetNonlinearSmoother(phaserSpreadValue[index], juce::jlimit(
            0.0f, 100.0f, load(phaserSpreads[index])));
        resetNonlinearSmoother(phaserSkewValue[index], juce::jlimit(
            -100.0f, 100.0f, load(phaserSkews[index])));
        resetNonlinearSmoother(phaserDampingValue[index], juce::jlimit(
            0.0f, 100.0f, load(phaserDampings[index])));
        resetNonlinearSmoother(phaserStageSaturationValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(phaserStageSaturations[index])));
        resetNonlinearSmoother(phaserStereoValue[index], juce::jlimit(
            -100.0f, 100.0f, load(phaserStereos[index])));
        modalFrequencyValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        modalFrequencyValue[index].setCurrentAndTargetValue(juce::jlimit(
            20.0f, 4000.0f, load(modalFrequencies[index])));
        resetNonlinearSmoother(modalDecayValue[index], juce::jlimit(
            20.0f, 5000.0f, load(modalDecays[index])));
        resetNonlinearSmoother(modalBodyValue[index], juce::jlimit(
            0.0f, 100.0f, load(modalBodies[index])));
        resetNonlinearSmoother(modalModesValue[index], juce::jlimit(
            1.0f, 8.0f, load(modalModes[index])));
        resetNonlinearSmoother(modalRatioValue[index], juce::jlimit(
            0.0f, 100.0f, load(modalRatios[index])));
        resetNonlinearSmoother(modalInharmonicityValue[index], juce::jlimit(
            -100.0f, 100.0f, load(modalInharmonicities[index])));
        resetNonlinearSmoother(modalDecayTiltValue[index], juce::jlimit(
            -100.0f, 100.0f, load(modalDecayTilts[index])));
        resetNonlinearSmoother(modalDampingValue[index], juce::jlimit(
            0.0f, 100.0f, load(modalDampings[index])));
        resetNonlinearSmoother(modalExcitationValue[index], juce::jlimit(
            -100.0f, 100.0f, load(modalExcitations[index])));
        resetNonlinearSmoother(sallenKeyQCurveValue[index], juce::jlimit(
            -100.0f, 100.0f, load(sallenKeyQCurves[index])));
        resetNonlinearSmoother(sallenKeyCellGainValue[index], juce::jlimit(
            0.0f, 100.0f, load(sallenKeyCellGains[index])));
        resetNonlinearSmoother(sallenKeyStageCouplingValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(sallenKeyStageCouplings[index])));
        resetNonlinearSmoother(sallenKeyComponentVariationValue[index],
            juce::jlimit(-100.0f, 100.0f,
                load(sallenKeyComponentVariations[index])));
        resetNonlinearSmoother(sallenKeyOpAmpSaturationValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(sallenKeyOpAmpSaturations[index])));
        resetNonlinearSmoother(sallenKeyHighFrequencyDampingValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(sallenKeyHighFrequencyDampings[index])));
        resetNonlinearSmoother(diodeLadderSaturationValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(diodeLadderSaturations[index])));
        resetNonlinearSmoother(diodeLadderFeedbackClipValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(diodeLadderFeedbackClips[index])));
        resetNonlinearSmoother(diodeLadderBiasValue[index], juce::jlimit(
            -100.0f, 100.0f, load(diodeLadderBiases[index])));
        resetNonlinearSmoother(diodeLadderStageTiltValue[index],
            juce::jlimit(-100.0f, 100.0f,
                load(diodeLadderStageTilts[index])));
        resetNonlinearSmoother(diodeLadderResonanceLossValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(diodeLadderResonanceLosses[index])));
        resetNonlinearSmoother(
            diodeLadderResonanceCompensationValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(diodeLadderResonanceCompensations[index])));
        resetNonlinearSmoother(filterGainValue[index], juce::jlimit(
            -18.0f, 18.0f, load(filterGains[index])));
        resetNonlinearSmoother(steinerDiodeDriveValue[index], juce::jlimit(
            0.0f, 100.0f, load(steinerDiodeDrives[index])));
        resetNonlinearSmoother(steinerFeedbackClipValue[index], juce::jlimit(
            0.0f, 100.0f, load(steinerFeedbackClips[index])));
        resetNonlinearSmoother(steinerBiasValue[index], juce::jlimit(
            -100.0f, 100.0f, load(steinerBiases[index])));
        resetNonlinearSmoother(steinerPoleSpreadValue[index], juce::jlimit(
            -100.0f, 100.0f, load(steinerPoleSpreads[index])));
        resetNonlinearSmoother(steinerResonanceCurveValue[index],
            juce::jlimit(-100.0f, 100.0f,
                load(steinerResonanceCurves[index])));
        resetNonlinearSmoother(
            steinerResonanceCompensationValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(steinerResonanceCompensations[index])));
        resetNonlinearSmoother(vactrolRiseValue[index], juce::jlimit(
            0.0f, 100.0f, load(vactrolRises[index])));
        resetNonlinearSmoother(vactrolFallValue[index], juce::jlimit(
            0.0f, 100.0f, load(vactrolFalls[index])));
        resetNonlinearSmoother(vactrolMemoryValue[index], juce::jlimit(
            0.0f, 100.0f, load(vactrolMemories[index])));
        resetNonlinearSmoother(vactrolLevelCouplingValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(vactrolLevelCouplings[index])));
        resetNonlinearSmoother(vactrolWarmthValue[index], juce::jlimit(
            0.0f, 100.0f, load(vactrolWarmths[index])));
        resetNonlinearSmoother(vactrolBleedValue[index], juce::jlimit(
            0.0f, 100.0f, load(vactrolBleeds[index])));
        resetNonlinearSmoother(korg35ChipDriveValue[index], juce::jlimit(
            0.0f, 100.0f, load(korg35ChipDrives[index])));
        resetNonlinearSmoother(korg35FeedbackClipValue[index], juce::jlimit(
            0.0f, 100.0f, load(korg35FeedbackClips[index])));
        resetNonlinearSmoother(korg35BiasValue[index], juce::jlimit(
            -100.0f, 100.0f, load(korg35Biases[index])));
        resetNonlinearSmoother(korg35FeedbackToneValue[index], juce::jlimit(
            0.0f, 100.0f, load(korg35FeedbackTones[index])));
        resetNonlinearSmoother(korg35BassLossValue[index], juce::jlimit(
            0.0f, 100.0f, load(korg35BassLosses[index])));
        resetNonlinearSmoother(korg35ResonanceCompensationValue[index],
            juce::jlimit(0.0f, 100.0f,
                load(korg35ResonanceCompensations[index])));
        spectralCentreValue[index].reset(
            currentSampleRate, combFrequencySmoothingSeconds);
        spectralCentreValue[index].setCurrentAndTargetValue(juce::jlimit(
            40.0f, 8000.0f, load(spectralCentres[index])));
        resetNonlinearSmoother(spectralSpanValue[index], juce::jlimit(
            0.5f, 6.0f, load(spectralSpans[index])));
        resetNonlinearSmoother(spectralDepthValue[index], juce::jlimit(
            0.0f, 100.0f, load(spectralDepths[index])));
        resetNonlinearSmoother(spectralBandsValue[index], juce::jlimit(
            2.0f, 8.0f, load(spectralBands[index])));
        resetNonlinearSmoother(spectralWidthValue[index], juce::jlimit(
            0.0f, 100.0f, load(spectralWidths[index])));
        resetNonlinearSmoother(spectralPatternValue[index], juce::jlimit(
            0.0f, 100.0f, load(spectralPatterns[index])));
        resetNonlinearSmoother(spectralShiftValue[index], juce::jlimit(
            -100.0f, 100.0f, load(spectralShifts[index])));
        resetNonlinearSmoother(spectralContrastValue[index], juce::jlimit(
            0.0f, 100.0f, load(spectralContrasts[index])));
        resetNonlinearSmoother(spectralTiltValue[index], juce::jlimit(
            -100.0f, 100.0f, load(spectralTilts[index])));
        const int selectedCombMode = juce::jlimit(
            0, combModeCount - 1,
            static_cast<int>(std::lround(load(combModes[index]))));
        currentCombMode[index] = selectedCombMode;
        previousCombMode[index] = selectedCombMode;
        resetSmoother(combModeCrossfadeValue[index], 1.0f);
        resetSmoother(slopeValue[index], juce::jlimit(
            6.0f, 48.0f, load(slopes[index])));
        const int selectedArchitecture = dusk::architecture::normaliseChoice(
            static_cast<int>(std::lround(load(architectures[index]))));
        currentArchitectureChoice[index] = selectedArchitecture;
        previousArchitectureChoice[index] = selectedArchitecture;
        architectureCrossfadeValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        architectureCrossfadeValue[index].setCurrentAndTargetValue(1.0f);
        resetSmoother(filterEnabledValue[index],
            load(enabled[index]) >= 0.5f ? 1.0f : 0.0f);
        currentDistortionType[index] = distortionAlgorithmForChoice(
            static_cast<int>(std::lround(load(types[index]))));
        previousDistortionType[index] = currentDistortionType[index];
        resetSmoother(distortionTypeCrossfade[index], 1.0f);
    }
    resetSmoother(mixValue,
        juce::jlimit(0.0f, 1.0f, load(raw.mix) * 0.01f));
    resetSmoother(outputGainValue,
        juce::Decibels::decibelsToGain(load(raw.output)));
    resetSmoother(bypassValue, load(raw.bypass) >= 0.5f ? 1.0f : 0.0f);
    bankClocks = {};
    midiPhrases.reset();
    envTriggerEdges.reset();
    previousFrames = {};
    sequencerGateEnvelopes.reset();
    sequencerDisplaySteps.store(0, std::memory_order_relaxed);
}

void DuskAudioProcessor::releaseResources()
{
    resetProcessingState();
    sequencerDisplaySteps.store(0, std::memory_order_relaxed);
}

void DuskAudioProcessor::resetFilterState() noexcept
{
    svfIntegratorOne.fill(0.0f);
    svfIntegratorTwo.fill(0.0f);
    onePoleState.fill(0.0f);
    bassShelfState.fill(0.0f);
    coreAsymmetryDcInput.fill(0.0f);
    coreAsymmetryDcOutput.fill(0.0f);
    filterFeedbackReturn.fill(0.0f);
    for (auto& stage : ladderStageState)
        stage.fill(0.0f);
    for (auto& stage : otaStageState)
        stage.fill(0.0f);
    otaFeedbackReturn.fill(0.0f);
    otaFeedbackDampingState.fill(0.0f);
    resetCombState();
    for (auto& band : formantIntegratorOne)
        band.fill(0.0f);
    for (auto& band : formantIntegratorTwo)
        band.fill(0.0f);
    for (auto& stage : phaserAllPassState)
        stage.fill(0.0f);
    phaserFeedbackReturn.fill(0.0f);
    for (auto& mode : modalOutputOne)
        mode.fill(0.0f);
    for (auto& mode : modalOutputTwo)
        mode.fill(0.0f);
    modalInputOne.fill(0.0f);
    modalInputTwo.fill(0.0f);
    for (auto& cell : sallenKeyIntegratorOne)
        cell.fill(0.0f);
    for (auto& cell : sallenKeyIntegratorTwo)
        cell.fill(0.0f);
    sallenKeyOnePoleState.fill(0.0f);
    for (auto& stage : diodeLadderStageState)
        stage.fill(0.0f);
    for (auto& cache : diodeLadderCoefficientCache)
        cache.valid = false;
    diodeLadderDcInput.fill(0.0f);
    diodeLadderDcOutput.fill(0.0f);
    for (auto& cell : steinerIntegratorOne)
        cell.fill(0.0f);
    for (auto& cell : steinerIntegratorTwo)
        cell.fill(0.0f);
    for (auto& cell : steinerFeedbackReturn)
        cell.fill(0.0f);
    steinerOnePoleState.fill(0.0f);
    steinerDcInput.fill(0.0f);
    steinerDcOutput.fill(0.0f);
    for (auto& cell : vactrolIntegratorOne)
        cell.fill(0.0f);
    for (auto& cell : vactrolIntegratorTwo)
        cell.fill(0.0f);
    vactrolOnePoleState.fill(0.0f);
    vactrolCutoffState.fill(0.0f);
    vactrolEnvelopeState.fill(0.0f);
    for (auto& cell : korg35StageOneState)
        cell.fill(0.0f);
    for (auto& cell : korg35StageTwoState)
        cell.fill(0.0f);
    for (auto& cell : korg35FeedbackToneState)
        cell.fill(0.0f);
    for (auto& cache : korg35CoefficientCache)
        cache.valid = false;
    korg35OnePoleState.fill(0.0f);
    korg35BassLossState.fill(0.0f);
    korg35DcInput.fill(0.0f);
    korg35DcOutput.fill(0.0f);
    for (auto& band : spectralIntegratorOne)
        band.fill(0.0f);
    for (auto& band : spectralIntegratorTwo)
        band.fill(0.0f);
    spectralCoefficientCountdown.fill(0);
    for (auto& stage : slopeIntegratorOne)
        stage.fill(0.0f);
    for (auto& stage : slopeIntegratorTwo)
        stage.fill(0.0f);
}

void DuskAudioProcessor::resetProcessingState() noexcept
{
    resetDistortionState();
    resetFilterState();
    envDetector.reset();
    envTriggerEdges.reset();
    envCoefficientSettings.fill(-1000.0f);
    envAmounts.fill(0);
    envBlockLevel=0;
    envWasActive=false;
    envEffective.store(false,std::memory_order_relaxed);
    envHistoryCounter=0;
    envDetectedPeak=0;
    for(auto& cell:envHistory) cell.store(0,std::memory_order_relaxed);
    envHistoryWrite.store(0,std::memory_order_release);
}

std::complex<double> DuskAudioProcessor::getCleanSvfResponse(
    double frequencyHz, double sampleRate, float cutoffHz,
    float resonancePercent, float slopeDbPerOctave,
    float resonanceShapePercent, float bassLossPercent,
    float resonanceLimitPercent, float poleSpreadPercent,
    float feedbackPercent, float gainDb, int filterTypeChoice) noexcept
{
    const double safeSampleRate = juce::jmax(1.0, sampleRate);
    const double safeFrequency = juce::jlimit(
        0.0, safeSampleRate * 0.5, frequencyHz);
    const double safeCutoff = juce::jlimit(
        20.0, juce::jmin(20000.0, safeSampleRate * 0.45),
        static_cast<double>(cutoffHz));
    const auto z = std::polar(
        1.0, juce::MathConstants<double>::twoPi
                 * safeFrequency / safeSampleRate);
    const double maximumCutoff = juce::jmin(
        20000.0, safeSampleRate * 0.45);
    const auto stageResponse = [safeSampleRate, z, gainDb](
        double stageCutoff, double resonance)
    {
        const double g = std::tan(
            juce::MathConstants<double>::pi
                * stageCutoff / safeSampleRate);
        const double damping = 1.41421356 - 1.36421356 * resonance;
        const double a1 = 1.0 / (1.0 + g * (g + damping));
        const double a2 = g * a1;
        const double a3 = g * a2;
        const auto m00 = z - (2.0 * a1 - 1.0);
        const std::complex<double> m01(2.0 * a2, 0.0);
        const std::complex<double> m10(-2.0 * a2, 0.0);
        const auto m11 = z - (1.0 - 2.0 * a3);
        const auto determinant = m00 * m11 - m01 * m10;
        if (std::abs(determinant) < 1.0e-18)
            return std::array<std::complex<double>,
                              dusk::filtertype::count> {};
        const std::complex<double> b0(2.0 * a2, 0.0);
        const std::complex<double> b1(2.0 * a3, 0.0);
        const auto state0 = (b0 * m11 - m01 * b1) / determinant;
        const auto state1 = (m00 * b1 - b0 * m10) / determinant;
        const auto low = std::complex<double>(
            a3 + a2 * state0 + (1.0 - a3) * state1);
        const auto band = std::complex<double>(
            a2 + a1 * state0 - a2 * state1);
        const auto high = std::complex<double>(1.0, 0.0)
                        - damping * band - low;
        return dusk::filtertype::outputs(
            std::complex<double>(1.0, 0.0), low, band, high, gainDb);
    };
    const auto onePoleResponse = [safeSampleRate, z](double stageCutoff)
    {
        const double g = std::tan(
            juce::MathConstants<double>::pi
                * stageCutoff / safeSampleRate);
        const double a = g / (1.0 + g);
        return std::complex<double>(
            a + (1.0 - a) * (2.0 * a)
                / (z - (1.0 - 2.0 * a)));
    };

    // Exact z-domain response of the audio path below. The lower half blends
    // a true one-pole response into the resonant two-pole core. Above 12 dB,
    // three neutral two-pole stages progressively descend from the top of the
    // usable band, reaching 24, 36 and 48 dB/octave without fixed switches.
    // Selectable distortion remains outside this small-signal calculation.
    // Feedback Limit is nonlinear but has unity slope at the origin, so the
    // graph can represent the exact low-level one-sample feedback loop.
    const double resonance = shapedResonance(
        juce::jlimit(0.0, 1.0,
            static_cast<double>(resonancePercent) * 0.01),
        juce::jlimit(-1.0, 1.0,
            static_cast<double>(resonanceShapePercent) * 0.01))
        * juce::jlimit(0.0, 1.0,
            static_cast<double>(resonanceLimitPercent) * 0.01);
    const double slope = juce::jlimit(
        6.0, 48.0, static_cast<double>(slopeDbPerOctave));
    const double poleSpread = juce::jlimit(
        0.0, 1.0, static_cast<double>(poleSpreadPercent) * 0.01);
    const double feedbackGain = 0.995 * juce::jlimit(
        0.0, 1.0, static_cast<double>(feedbackPercent) * 0.01);
    const int filterType = juce::jlimit(
        0, dusk::filtertype::count - 1, filterTypeChoice);
    const bool equaliserType = dusk::filtertype::usesGain(filterType);
    const auto selectResponse = [filterType](
        const std::array<std::complex<double>,
                         dusk::filtertype::count>& outputs,
        bool normaliseBand)
    {
        const double gain = filterType == 1 && normaliseBand
            ? 1.41421356 : 1.0;
        return outputs[static_cast<size_t>(filterType)] * gain;
    };
    const auto primaryOutputs = stageResponse(safeCutoff, resonance);
    const auto primary = selectResponse(primaryOutputs, false);
    std::complex<double> response;
    if (equaliserType)
    {
        response = primary;
    }
    else if (slope < 12.0)
    {
        const double blend = (slope - 6.0) / 6.0;
        const auto onePoleLow = onePoleResponse(safeCutoff);
        const auto onePoleHigh = std::complex<double>(1.0, 0.0)
                               - onePoleLow;
        const auto lowerSlopeResponses = dusk::filtertype::outputs(
            std::complex<double>(1.0, 0.0), onePoleLow,
            primaryOutputs[1], onePoleHigh, gainDb);
        const auto lowerSlopeResponse = lowerSlopeResponses[
            static_cast<size_t>(filterType)];
        response = lowerSlopeResponse * (1.0 - blend) + primary * blend;
    }
    else
    {
        response = primary;
        const double extraStageAmount = (slope - 12.0) / 12.0;
        for (int stage = 0; stage < 3; ++stage)
        {
            const double amount = juce::jlimit(
                0.0, 1.0, extraStageAmount - static_cast<double>(stage));
            double additionalCutoff = safeCutoff;
            double activation = amount;
            if (filterType == 0)
            {
                additionalCutoff = juce::jlimit(
                    safeCutoff, maximumCutoff,
                    safeCutoff / juce::jmax(1.0e-6, amount));
                activation = juce::jlimit(0.0, 1.0, amount * 20.0);
            }
            else if (filterType == 2)
            {
                additionalCutoff = juce::jlimit(
                    20.0, safeCutoff, safeCutoff * amount);
                activation = juce::jlimit(0.0, 1.0, amount * 20.0);
            }
            constexpr std::array<double, 3> spreadPattern
                { 1.0, -1.0, 0.0 };
            const double typeDirection = filterType == 2 ? -1.0 : 1.0;
            const double spreadOctaves = 3.0 * poleSpread * amount
                * spreadPattern[static_cast<size_t>(stage)] * typeDirection;
            additionalCutoff = juce::jlimit(
                20.0, maximumCutoff,
                additionalCutoff * std::pow(2.0, spreadOctaves));
            const auto additionalStage = selectResponse(
                stageResponse(additionalCutoff, 0.0), true);
            response *= (1.0 - activation) + activation * additionalStage;
        }
    }

    // Model the resonance-linked low-end thinning of classic feedback
    // filters with a smooth low shelf two octaves below Cutoff. At 0% the
    // shelf is exactly unity; at 100% and maximum effective resonance it
    // reaches -24 dB while leaving the cutoff peak substantially intact.
    const double resonanceInfluence = resonance * juce::jlimit(
        0.0, 1.0, (slope - 6.0) / 6.0);
    const double bassLoss = juce::jlimit(
        0.0, 1.0, static_cast<double>(bassLossPercent) * 0.01);
    const double lowGain = std::pow(
        10.0, (-24.0 * bassLoss * resonanceInfluence) / 20.0);
    const double shelfCutoff = juce::jlimit(
        20.0, maximumCutoff, safeCutoff * 0.25);
    const auto shelfLowPass = onePoleResponse(shelfCutoff);
    const auto openLoopResponse = response
        * (1.0 + (lowGain - 1.0) * shelfLowPass);
    const auto feedbackDenominator = std::complex<double>(1.0, 0.0)
        - feedbackGain * openLoopResponse / z;
    if (std::abs(feedbackDenominator) < 1.0e-12)
        return openLoopResponse * 1.0e12;
    return openLoopResponse / feedbackDenominator;
}

std::complex<double> DuskAudioProcessor::getLadderResponse(
    double frequencyHz, double sampleRate, float cutoffHz,
    float resonancePercent, float slopeDbPerOctave,
    float resonanceCompensationPercent, float gainDb,
    int filterTypeChoice) noexcept
{
    const double safeSampleRate = juce::jmax(1.0, sampleRate);
    const double safeFrequency = juce::jlimit(
        0.0, safeSampleRate * 0.5, frequencyHz);
    const double safeCutoff = juce::jlimit(
        20.0, juce::jmin(20000.0, safeSampleRate * 0.45),
        static_cast<double>(cutoffHz));
    const auto z = std::polar(
        1.0, juce::MathConstants<double>::twoPi
                 * safeFrequency / safeSampleRate);
    const double g = std::tan(
        juce::MathConstants<double>::pi * safeCutoff / safeSampleRate);
    const double coefficient = g / (1.0 + g);
    const auto onePole = std::complex<double>(
        coefficient + (1.0 - coefficient) * (2.0 * coefficient)
            / (z - (1.0 - 2.0 * coefficient)));
    const int filterType = juce::jlimit(
        0, dusk::filtertype::count - 1, filterTypeChoice);
    const auto responseForPoles = [onePole, filterType, gainDb](int poles)
    {
        poles = juce::jlimit(1, maximumLadderStages, poles);
        const auto low = std::pow(onePole, poles);
        const auto high = std::pow(
            std::complex<double>(1.0, 0.0) - onePole, poles);
        int lowOrder = (poles + 1) / 2;
        int highOrder = poles - lowOrder;
        if (highOrder == 0)
            highOrder = 1;
        const auto band = std::pow(2.0, 0.5 * (lowOrder + highOrder))
            * std::pow(onePole, lowOrder)
            * std::pow(std::complex<double>(1.0, 0.0) - onePole,
                       highOrder);
        return dusk::filtertype::outputs(
            std::complex<double>(1.0, 0.0), low, band, high, gainDb)
                [static_cast<size_t>(filterType)];
    };
    const double polePosition = dusk::filtertype::usesGain(filterType)
        ? 2.0 : juce::jlimit(
        1.0, static_cast<double>(maximumLadderStages),
        static_cast<double>(slopeDbPerOctave) / 6.0);
    const int lowerPoles = juce::jlimit(
        1, maximumLadderStages, static_cast<int>(std::floor(polePosition)));
    const int upperPoles = juce::jmin(maximumLadderStages, lowerPoles + 1);
    const double poleFraction = polePosition - lowerPoles;
    const auto selectedResponse = responseForPoles(lowerPoles)
        + (responseForPoles(upperPoles) - responseForPoles(lowerPoles))
            * poleFraction;
    const auto lowerLow = std::pow(onePole, lowerPoles);
    const auto upperLow = std::pow(onePole, upperPoles);
    const auto feedbackResponse = lowerLow
        + (upperLow - lowerLow) * poleFraction;
    const double resonance = juce::jlimit(
        0.0, 1.0, static_cast<double>(resonancePercent) * 0.01);
    const double compensation = juce::jlimit(
        0.0, 1.0,
        static_cast<double>(resonanceCompensationPercent) * 0.01);
    const double inputGain = 1.0 + 3.0 * resonance * compensation;
    const auto criticalFeedback = [](int poles)
    {
        if (poles <= 2)
            return 8.0;
        const double cornerMagnitude = std::cos(
            juce::MathConstants<double>::pi / poles);
        return 1.0 / std::pow(cornerMagnitude, poles);
    };
    const double maximumFeedback = criticalFeedback(lowerPoles)
        + (criticalFeedback(upperPoles) - criticalFeedback(lowerPoles))
            * poleFraction;
    const double feedbackGain = 0.98 * maximumFeedback * resonance;
    const auto denominator = std::complex<double>(1.0, 0.0)
        + feedbackGain * feedbackResponse;
    if (std::abs(denominator) < 1.0e-12)
        return selectedResponse * inputGain * 1.0e12;
    return selectedResponse * inputGain / denominator;
}

std::complex<double> DuskAudioProcessor::getOtaResponse(
    double frequencyHz, double sampleRate, float cutoffHz,
    float resonancePercent, float slopeDbPerOctave,
    float feedbackDampingPercent, float resonanceCompensationPercent,
    float gainDb,
    int filterTypeChoice) noexcept
{
    const double safeSampleRate = juce::jmax(1.0, sampleRate);
    const double safeFrequency = juce::jlimit(
        0.0, safeSampleRate * 0.5, frequencyHz);
    const double maximumCutoff = juce::jmin(
        20000.0, safeSampleRate * 0.45);
    const double safeCutoff = juce::jlimit(
        20.0, maximumCutoff, static_cast<double>(cutoffHz));
    const auto z = std::polar(
        1.0, juce::MathConstants<double>::twoPi
                 * safeFrequency / safeSampleRate);
    const double g = std::tan(
        juce::MathConstants<double>::pi * safeCutoff / safeSampleRate);
    const double coefficient = g / (1.0 + g);
    const auto cell = std::complex<double>(
        coefficient + (1.0 - coefficient) * (2.0 * coefficient)
            / (z - (1.0 - 2.0 * coefficient)));
    const int filterType = juce::jlimit(
        0, dusk::filtertype::count - 1, filterTypeChoice);
    const auto responseForCells = [cell, filterType, gainDb](int cells)
    {
        cells = juce::jlimit(1, maximumOtaStages, cells);
        const auto low = std::pow(cell, cells);
        const auto high = std::pow(
            std::complex<double>(1.0, 0.0) - cell, cells);
        int lowOrder = (cells + 1) / 2;
        int highOrder = cells - lowOrder;
        if (highOrder == 0)
            highOrder = 1;
        const auto band = std::pow(2.0, 0.5 * (lowOrder + highOrder))
            * std::pow(cell, lowOrder)
            * std::pow(std::complex<double>(1.0, 0.0) - cell,
                       highOrder);
        return dusk::filtertype::outputs(
            std::complex<double>(1.0, 0.0), low, band, high, gainDb)
                [static_cast<size_t>(filterType)];
    };
    const double cellPosition = dusk::filtertype::usesGain(filterType)
        ? 2.0 : juce::jlimit(
        1.0, static_cast<double>(maximumOtaStages),
        static_cast<double>(slopeDbPerOctave) / 6.0);
    const int lowerCells = juce::jlimit(
        1, maximumOtaStages, static_cast<int>(std::floor(cellPosition)));
    const int upperCells = juce::jmin(maximumOtaStages, lowerCells + 1);
    const double cellFraction = cellPosition - lowerCells;
    const auto selectedResponse = responseForCells(lowerCells)
        + (responseForCells(upperCells) - responseForCells(lowerCells))
            * cellFraction;
    const auto lowerLow = std::pow(cell, lowerCells);
    const auto upperLow = std::pow(cell, upperCells);
    const auto feedbackResponse = lowerLow
        + (upperLow - lowerLow) * cellFraction;
    const double resonance = juce::jlimit(
        0.0, 1.0, static_cast<double>(resonancePercent) * 0.01);
    const double damping = juce::jlimit(
        0.0, 1.0, static_cast<double>(feedbackDampingPercent) * 0.01);
    const double effectiveDamping = std::pow(damping, 0.75);
    const double dampingCutoff = juce::jlimit(
        100.0, maximumCutoff,
        maximumCutoff * std::pow(0.005, effectiveDamping));
    const double dampingCoefficient = 1.0 - std::exp(
        -juce::MathConstants<double>::twoPi
            * dampingCutoff / safeSampleRate);
    const auto dampingResponse = dampingCoefficient * z
        / (z - (1.0 - dampingCoefficient));
    const double dampingStability = 1.0 - 0.82 * effectiveDamping;
    const double feedbackGain = 0.95 * dampingStability * resonance;
    const double compensation = juce::jlimit(
        0.0, 1.0,
        static_cast<double>(resonanceCompensationPercent) * 0.01);
    const double inputGain = 1.0 + 3.0 * resonance * compensation;
    const auto denominator = std::complex<double>(1.0, 0.0)
        + feedbackGain * dampingResponse * feedbackResponse / z;
    if (std::abs(denominator) < 1.0e-12)
        return selectedResponse * inputGain * 1.0e12;
    return selectedResponse * inputGain / denominator;
}

std::complex<double> DuskAudioProcessor::getArchitectureResponse(
    int architectureChoice, double frequencyHz, double sampleRate,
    float cutoffHz, float resonancePercent, float slopeDbPerOctave,
    float resonanceShapePercent, float bassLossPercent,
    float resonanceLimitPercent, float poleSpreadPercent,
    float feedbackPercent, float ladderStageSaturationPercent,
    float ladderResonanceCompensationPercent,
    float otaCellDrivePercent, float otaFeedbackDampingPercent,
    float otaResonanceCompensationPercent,
    float combFrequencyHz, float combFeedbackPercent,
    float combDampingPercent, float combFineTuneCents,
    float combPolarityPercent, float combDispersionPercent,
    int combModeChoice,
    float formantVowelPercent, float formantShiftSemitones,
    float formantFocusPercent, float formantOneLevelPercent,
    float formantTwoLevelPercent, float formantThreeLevelPercent,
    float formantBandwidthPercent, float formantSpreadPercent,
    float formantTiltPercent,
    float phaserFrequencyHz, float phaserFeedbackPercent,
    float phaserDepthPercent, float phaserStages,
    float phaserSpreadPercent, float phaserSkewPercent,
    float phaserDampingPercent,
    float modalFrequencyHz, float modalDecayMilliseconds,
    float modalBodyPercent, float modalModes,
    float modalRatioPercent, float modalInharmonicityPercent,
    float modalDecayTiltPercent, float modalDampingPercent,
    float modalExcitationPercent,
    float sallenKeyQCurvePercent, float sallenKeyCellGainPercent,
    float sallenKeyStageCouplingPercent,
    float sallenKeyComponentVariationPercent,
    float sallenKeyHighFrequencyDampingPercent,
    float diodeLadderStageTiltPercent,
    float diodeLadderResonanceLossPercent,
    float diodeLadderResonanceCompensationPercent,
    float steinerPoleSpreadPercent,
    float steinerResonanceCurvePercent,
    float steinerResonanceCompensationPercent,
    float vactrolRisePercent, float vactrolFallPercent,
    float vactrolMemoryPercent, float vactrolLevelCouplingPercent,
    float vactrolWarmthPercent, float vactrolBleedPercent,
    float korg35ChipDrivePercent, float korg35FeedbackClipPercent,
    float korg35BiasPercent, float korg35FeedbackTonePercent,
    float korg35BassLossPercent,
    float korg35ResonanceCompensationPercent,
    float spectralCentreHz, float spectralSpanOctaves,
    float spectralDepthPercent, float spectralBands,
    float spectralWidthPercent, float spectralPatternPercent,
    float spectralShiftPercent, float spectralContrastPercent,
    float spectralTiltPercent,
    float filterGainDb,
    int filterTypeChoice) noexcept
{
    juce::ignoreUnused(ladderStageSaturationPercent, otaCellDrivePercent,
                       vactrolRisePercent, vactrolFallPercent,
                       vactrolMemoryPercent, vactrolWarmthPercent,
                       korg35ChipDrivePercent, korg35FeedbackClipPercent,
                       korg35BiasPercent);
    switch (static_cast<dusk::architecture::Id>(
        dusk::architecture::normaliseChoice(architectureChoice)))
    {
        case dusk::architecture::Id::ladder:
            return getLadderResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, ladderResonanceCompensationPercent,
                filterGainDb, filterTypeChoice);
        case dusk::architecture::Id::ota:
            return getOtaResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, otaFeedbackDampingPercent,
                otaResonanceCompensationPercent, filterGainDb,
                filterTypeChoice);
        case dusk::architecture::Id::comb:
            return getCombResponse(
                frequencyHz, sampleRate, combFrequencyHz,
                combFeedbackPercent, combDampingPercent,
                combFineTuneCents, combPolarityPercent,
                combDispersionPercent, combModeChoice);
        case dusk::architecture::Id::formant:
            return getFormantResponse(
                frequencyHz, sampleRate, formantVowelPercent,
                formantShiftSemitones, formantFocusPercent,
                formantOneLevelPercent, formantTwoLevelPercent,
                formantThreeLevelPercent, formantBandwidthPercent,
                formantSpreadPercent, formantTiltPercent);
        case dusk::architecture::Id::phaser:
            return getPhaserResponse(
                frequencyHz, sampleRate, phaserFrequencyHz,
                phaserFeedbackPercent, phaserDepthPercent, phaserStages,
                phaserSpreadPercent, phaserSkewPercent,
                phaserDampingPercent);
        case dusk::architecture::Id::modal:
            return getModalResponse(
                frequencyHz, sampleRate, modalFrequencyHz,
                modalDecayMilliseconds, modalBodyPercent, modalModes,
                modalRatioPercent, modalInharmonicityPercent,
                modalDecayTiltPercent, modalDampingPercent,
                modalExcitationPercent);
        case dusk::architecture::Id::sallenKey:
            return getSallenKeyResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, sallenKeyQCurvePercent,
                sallenKeyCellGainPercent, sallenKeyStageCouplingPercent,
                sallenKeyComponentVariationPercent,
                sallenKeyHighFrequencyDampingPercent, filterGainDb,
                filterTypeChoice);
        case dusk::architecture::Id::diodeLadder:
            return getDiodeLadderResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, diodeLadderStageTiltPercent,
                diodeLadderResonanceLossPercent,
                diodeLadderResonanceCompensationPercent,
                filterGainDb, filterTypeChoice);
        case dusk::architecture::Id::steinerParker:
            return getSteinerParkerResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, steinerPoleSpreadPercent,
                steinerResonanceCurvePercent,
                steinerResonanceCompensationPercent,
                filterGainDb, filterTypeChoice);
        case dusk::architecture::Id::vactrolLpg:
            return getVactrolLpgResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, vactrolLevelCouplingPercent,
                vactrolBleedPercent, filterGainDb, filterTypeChoice);
        case dusk::architecture::Id::korg35:
            return getKorg35Response(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, korg35FeedbackTonePercent,
                korg35BassLossPercent,
                korg35ResonanceCompensationPercent,
                filterGainDb, filterTypeChoice);
        case dusk::architecture::Id::spectralBank:
            return getSpectralBankResponse(
                frequencyHz, sampleRate, spectralCentreHz,
                spectralSpanOctaves, spectralDepthPercent, spectralBands,
                spectralWidthPercent, spectralPatternPercent,
                spectralShiftPercent, spectralContrastPercent,
                spectralTiltPercent);
        case dusk::architecture::Id::cleanSvf:
        default:
            return getCleanSvfResponse(
                frequencyHz, sampleRate, cutoffHz, resonancePercent,
                slopeDbPerOctave, resonanceShapePercent, bassLossPercent,
                resonanceLimitPercent, poleSpreadPercent, feedbackPercent,
                filterGainDb, filterTypeChoice);
    }
}

float DuskAudioProcessor::processSvfFilter(
    float sample, int engine, int channel, float filterTypePosition,
    float cutoffHz, float resonance, float slopeDbPerOctave,
    float bassLoss, float coreSaturation,
    float saturationAsymmetry, float poleSpread,
    float feedback, float feedbackLimit,
    float gainDb,
    bool internalDistortion, float distortionAmount,
    int currentDistortion, int previousDistortion,
    float distortionCrossfade) noexcept
{
    const int safeEngine = juce::jlimit(
        0, filterEngineCount - 1, engine);
    const int safeChannel = juce::jlimit(0, channelCount - 1, channel);
    const auto stateIndex = static_cast<size_t>(
        safeEngine * channelCount + safeChannel);
    const float sampleRate = static_cast<float>(
        juce::jmax(1.0, currentSampleRate));
    const float safeCutoff = juce::jlimit(
        20.0f, juce::jmin(20000.0f, sampleRate * 0.45f), cutoffHz);
    const auto filterTypeGains = dusk::filtertype::gainsForDecibels(gainDb);
    const float maximumCutoff = juce::jmin(
        20000.0f, sampleRate * 0.45f);
    const float safeCoreSaturation = juce::jlimit(
        0.0f, 1.0f, coreSaturation);
    const float safePoleSpread = juce::jlimit(
        0.0f, 1.0f, poleSpread);
    const float feedbackGain = 0.995f * juce::jlimit(
        0.0f, 1.0f, feedback);
    const float feedbackThreshold = 0.10f * std::pow(
        80.0f, juce::jlimit(0.0f, 1.0f, feedbackLimit));
    const float boundedFeedback = feedbackThreshold * std::tanh(
        filterFeedbackReturn[stateIndex] / feedbackThreshold);
    const float internalFeedback = internalDistortion
        ? sanitiseSample(processSelectedDistortion(
            boundedFeedback, distortionAmount, engine, channel,
            currentDistortion, previousDistortion, distortionCrossfade,
            cleanInternalDistortionStateBank), 8.0f)
        : boundedFeedback;
    const float filterInput = sanitiseSample(
        sample + feedbackGain * internalFeedback, 64.0f);
    const float saturationCharacter = upperRangeCharacter(
        safeCoreSaturation);
    const float saturationThreshold = safeCoreSaturation <= 1.0e-6f
        ? 4.0f
        : 4.0f * std::pow(0.0125f, saturationCharacter);
    const float safeAsymmetry = juce::jlimit(
        -1.0f, 1.0f, saturationAsymmetry);
    const float asymmetryCharacter = std::copysign(
        std::pow(std::abs(safeAsymmetry), 1.25f), safeAsymmetry)
        * std::sqrt(saturationCharacter);
    const auto symmetricSaturate = [safeCoreSaturation,
                                    saturationThreshold](float value)
    {
        if (safeCoreSaturation <= 1.0e-6f)
            return value;
        return saturationThreshold * std::tanh(value / saturationThreshold);
    };
    const auto asymmetricSaturate = [safeCoreSaturation,
                                     saturationThreshold,
                                     asymmetryCharacter](float value)
    {
        if (safeCoreSaturation <= 1.0e-6f)
            return value;
        // Different positive and negative thresholds create bounded even
        // harmonics while retaining zero at zero and unity slope at the
        // origin on both sides. The existing delta DC blocker removes the
        // resulting programme-dependent offset without touching core memory.
        const float polarity = value >= 0.0f ? 1.0f : -1.0f;
        const float polarityThreshold = saturationThreshold * std::pow(
            6.0f, -polarity * asymmetryCharacter);
        return polarityThreshold * std::tanh(value / polarityThreshold);
    };
    const auto processStage = [sampleRate, &filterTypeGains](
        float input, float stageCutoff, float stageResonance,
        float& integratorOne, float& integratorTwo)
    {
        const float safeResonance = juce::jlimit(
            0.0f, 1.0f, stageResonance);
        const float g = std::tan(
            juce::MathConstants<float>::pi * stageCutoff / sampleRate);
        const float damping = 1.41421356f
                            - 1.36421356f * safeResonance;
        const float a1 = 1.0f / (1.0f + g * (g + damping));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = input - integratorTwo;
        const float v1 = a1 * integratorOne + a2 * v3;
        const float v2 = integratorTwo
                       + a2 * integratorOne + a3 * v3;
        integratorOne = DuskAudioProcessor::sanitiseSample(
            2.0f * v1 - integratorOne, 64.0f);
        integratorTwo = DuskAudioProcessor::sanitiseSample(
            2.0f * v2 - integratorTwo, 64.0f);
        const float low = DuskAudioProcessor::sanitiseSample(v2, 64.0f);
        const float band = DuskAudioProcessor::sanitiseSample(v1, 64.0f);
        const float high = DuskAudioProcessor::sanitiseSample(
            input - damping * band - low, 64.0f);
        return dusk::filtertype::outputs(
            input, low, band, high, filterTypeGains);
    };
    const auto selectOutput = [](
                                 const std::array<float,
                                     dusk::filtertype::count>& outputs,
                                 float typePosition,
                                 bool normaliseBand)
    {
        const float type = juce::jlimit(
            0.0f, static_cast<float>(dusk::filtertype::count - 1),
            typePosition);
        const int leftIndex = juce::jlimit(
            0, dusk::filtertype::count - 1,
            static_cast<int>(std::floor(type)));
        const int rightIndex = juce::jmin(
            dusk::filtertype::count - 1, leftIndex + 1);
        const float fraction = type - static_cast<float>(leftIndex);
        const auto valueAt = [&outputs, normaliseBand](int index)
        {
            const float gain = index == 1 && normaliseBand
                ? 1.41421356f : 1.0f;
            return outputs[static_cast<size_t>(index)] * gain;
        };
        const float left = valueAt(leftIndex);
        return left + (valueAt(rightIndex) - left) * fraction;
    };
    const auto processOnePole = [sampleRate](
        float input, float stageCutoff, float& state)
    {
        const float g = std::tan(
            juce::MathConstants<float>::pi * stageCutoff / sampleRate);
        const float a = g / (1.0f + g);
        const float v = (input - state) * a;
        const float output = v + state;
        state = DuskAudioProcessor::sanitiseSample(output + v, 64.0f);
        return DuskAudioProcessor::sanitiseSample(output, 64.0f);
    };

    // A true one-pole path provides the 6 dB endpoint and blends into the
    // resonant two-pole core by 12 dB. Additional two-pole stages descend
    // into range to reach 24, 36 and 48 dB. Only the audible stages and one
    // look-ahead stage run, keeping the next state warm for smooth Slope
    // increases. Core Sat and Sat Asym deliberately do not rewrite these
    // persistent states; their memory-preserving shaping is applied to the
    // completed core signal.
    const float type = juce::jlimit(
        0.0f, static_cast<float>(dusk::filtertype::count - 1),
        filterTypePosition);
    const bool equaliserType = dusk::filtertype::usesGain(
        static_cast<int>(std::round(type)));
    const float onePoleLow = processOnePole(
        filterInput, safeCutoff, onePoleState[stateIndex]);
    const float onePoleHigh = filterInput - onePoleLow;
    const auto primaryOutputs = processStage(
        filterInput, safeCutoff, resonance, svfIntegratorOne[stateIndex],
        svfIntegratorTwo[stateIndex]);
    const float primary = selectOutput(primaryOutputs, type, false);
    const auto lowerSlopeOutputs = dusk::filtertype::outputs(
        filterInput, onePoleLow, primaryOutputs[1], onePoleHigh,
        filterTypeGains);
    const float lowerSlopeOutput = selectOutput(
        lowerSlopeOutputs, type, false);
    const float slope = juce::jlimit(
        6.0f, 48.0f, slopeDbPerOctave);
    float cascaded = primary;
    const float extraStageAmount = juce::jmax(
        0.0f, (slope - 12.0f) / 12.0f);
    const int activeExtraStages = juce::jmin(
        3, static_cast<int>(std::ceil(extraStageAmount)) + 1);
    for (int stage = 0;
         stage < activeExtraStages && ! equaliserType; ++stage)
    {
        const auto stageIndex = static_cast<size_t>(stage);
        const float amount = juce::jlimit(
            0.0f, 1.0f,
            extraStageAmount - static_cast<float>(stage));
        const float lowPassCutoff = juce::jlimit(
            safeCutoff, maximumCutoff,
            safeCutoff / juce::jmax(1.0e-6f, amount));
        const float highPassCutoff = juce::jlimit(
            20.0f, safeCutoff, safeCutoff * amount);
        const int leftType = juce::jlimit(
            0, 4, static_cast<int>(std::floor(type)));
        const int rightType = juce::jmin(4, leftType + 1);
        const float typeFraction = type - static_cast<float>(leftType);
        const auto cutoffForType = [lowPassCutoff, highPassCutoff,
                                    safeCutoff](int selectedType)
        {
            if (selectedType == 0)
                return lowPassCutoff;
            if (selectedType == 2)
                return highPassCutoff;
            return safeCutoff;
        };
        const float additionalCutoff = cutoffForType(leftType)
            + (cutoffForType(rightType) - cutoffForType(leftType))
                * typeFraction;
        constexpr std::array<float, 3> spreadPattern
            { 1.0f, -1.0f, 0.0f };
        const auto spreadDirectionForType = [](int selectedType)
        {
            return selectedType == 2 ? -1.0f : 1.0f;
        };
        const float spreadDirection = spreadDirectionForType(leftType)
            + (spreadDirectionForType(rightType)
                - spreadDirectionForType(leftType)) * typeFraction;
        const float spreadOctaves = 3.0f * safePoleSpread * amount
            * spreadPattern[stageIndex] * spreadDirection;
        const float spreadCutoff = juce::jlimit(
            20.0f, maximumCutoff,
            additionalCutoff * std::pow(2.0f, spreadOctaves));
        const auto stageOutputs = processStage(
            cascaded, spreadCutoff, 0.0f,
            slopeIntegratorOne[stageIndex][stateIndex],
            slopeIntegratorTwo[stageIndex][stateIndex]);
        const float edgeActivation = juce::jlimit(
            0.0f, 1.0f, amount * 20.0f);
        const auto activationForType = [edgeActivation, amount](
            int selectedType)
        {
            return selectedType == 0 || selectedType == 2
                ? edgeActivation : amount;
        };
        const float activation = activationForType(leftType)
            + (activationForType(rightType)
                - activationForType(leftType)) * typeFraction;
        const float stageOutput = selectOutput(stageOutputs, type, true);
        cascaded += (stageOutput - cascaded) * activation;
    }
    const float filtered = equaliserType
        ? primary
        : (slope < 12.0f
            ? lowerSlopeOutput + (primary - lowerSlopeOutput)
                * ((slope - 6.0f) / 6.0f)
            : cascaded);
    const float resonanceInfluence = resonance * juce::jlimit(
        0.0f, 1.0f, (slope - 6.0f) / 6.0f);
    const float safeBassLoss = juce::jlimit(0.0f, 1.0f, bassLoss);
    const float lowGain = juce::Decibels::decibelsToGain(
        -24.0f * safeBassLoss * resonanceInfluence);
    const float shelfCutoff = juce::jlimit(
        20.0f, maximumCutoff, safeCutoff * 0.25f);
    const float symmetricCore = symmetricSaturate(filtered);
    const float asymmetricCore = asymmetricSaturate(filtered);
    const float asymmetryDelta = asymmetricCore - symmetricCore;
    const float dcRemovedDelta = sanitiseSample(
        asymmetryDelta - coreAsymmetryDcInput[stateIndex]
            + coreAsymmetryDcCoefficient
                * coreAsymmetryDcOutput[stateIndex],
        64.0f);
    coreAsymmetryDcInput[stateIndex] = sanitiseSample(
        asymmetryDelta, 64.0f);
    coreAsymmetryDcOutput[stateIndex] = dcRemovedDelta;
    const float saturatedCore = sanitiseSample(
        symmetricCore + dcRemovedDelta, 64.0f);
    const float shelfLow = processOnePole(
        saturatedCore, shelfCutoff, bassShelfState[stateIndex]);
    const float output = sanitiseSample(
        saturatedCore + (lowGain - 1.0f) * shelfLow, 64.0f);
    filterFeedbackReturn[stateIndex] = output;
    return output;
}

float DuskAudioProcessor::processLadderFilter(
    float sample, int engine, int channel, float filterTypePosition,
    float cutoffHz, float resonance, float slopeDbPerOctave,
    float stageSaturation, float feedbackSaturation,
    float resonanceCompensation, float gainDb,
    bool internalDistortion, float distortionAmount,
    int currentDistortion, int previousDistortion,
    float distortionCrossfade) noexcept
{
    const int safeEngine = juce::jlimit(
        0, filterEngineCount - 1, engine);
    const int safeChannel = juce::jlimit(0, channelCount - 1, channel);
    const auto stateIndex = static_cast<size_t>(
        safeEngine * channelCount + safeChannel);
    const float sampleRate = static_cast<float>(
        juce::jmax(1.0, currentSampleRate));
    const float safeCutoff = juce::jlimit(
        20.0f, juce::jmin(20000.0f, sampleRate * 0.45f), cutoffHz);
    const auto filterTypeGains = dusk::filtertype::gainsForDecibels(gainDb);
    const float g = std::tan(
        juce::MathConstants<float>::pi * safeCutoff / sampleRate);
    const float coefficient = g / (1.0f + g);
    const float safeResonance = juce::jlimit(0.0f, 1.0f, resonance);
    const float safeSaturation = juce::jlimit(
        0.0f, 1.0f, stageSaturation);
    const float safeFeedbackSaturation = juce::jlimit(
        0.0f, 1.0f, feedbackSaturation);
    const float safeCompensation = juce::jlimit(
        0.0f, 1.0f, resonanceCompensation);
    const float inputGain = 1.0f
        + 3.0f * safeResonance * safeCompensation;
    const float saturationCharacter = upperRangeCharacter(safeSaturation);
    const auto saturate = [safeSaturation,
                           saturationCharacter](float value)
    {
        if (safeSaturation <= 1.0e-6f)
            return value;
        const float drive = 1.0f + 31.0f * saturationCharacter;
        const float curved = std::tanh(drive * value) / drive;
        return value + (curved - value) * saturationCharacter;
    };
    const int filterTypeChoice = juce::jlimit(
        0, dusk::filtertype::count - 1,
        static_cast<int>(std::round(filterTypePosition)));
    const float polePosition = dusk::filtertype::usesGain(filterTypeChoice)
        ? 2.0f : juce::jlimit(
        1.0f, static_cast<float>(maximumLadderStages),
        slopeDbPerOctave / 6.0f);
    const int lowerPoles = juce::jlimit(
        1, maximumLadderStages, static_cast<int>(std::floor(polePosition)));
    const int upperPoles = juce::jmin(maximumLadderStages, lowerPoles + 1);
    const float poleFraction = polePosition - static_cast<float>(lowerPoles);
    const auto criticalFeedback = [](int poles)
    {
        if (poles <= 2)
            return 8.0f;
        const float cornerMagnitude = std::cos(
            juce::MathConstants<float>::pi / static_cast<float>(poles));
        return 1.0f / std::pow(cornerMagnitude, static_cast<float>(poles));
    };
    const float maximumFeedback = criticalFeedback(lowerPoles)
        + (criticalFeedback(upperPoles) - criticalFeedback(lowerPoles))
            * poleFraction;
    const float feedbackGain = 0.98f * maximumFeedback * safeResonance;
    std::array<float, maximumLadderStages + 1> memoryTaps {};
    float memoryInput = 0.0f;
    for (int stage = 0; stage < upperPoles; ++stage)
    {
        const float state = ladderStageState[
            static_cast<size_t>(stage)][stateIndex];
        const float output = coefficient * memoryInput
            + (1.0f - coefficient) * state;
        memoryTaps[static_cast<size_t>(stage + 1)] = output;
        memoryInput = output;
    }
    const float memoryFeedback = memoryTaps[
        static_cast<size_t>(lowerPoles)]
        + (memoryTaps[static_cast<size_t>(upperPoles)]
            - memoryTaps[static_cast<size_t>(lowerPoles)]) * poleFraction;
    const float internalMemoryFeedback = internalDistortion
        ? sanitiseSample(processSelectedDistortion(
            memoryFeedback, distortionAmount, engine, channel,
            currentDistortion, previousDistortion, distortionCrossfade,
            ladderInternalDistortionStateBank), 8.0f)
        : memoryFeedback;
    const float lowerFeedthrough = static_cast<float>(
        std::pow(static_cast<double>(coefficient), lowerPoles));
    const float upperFeedthrough = static_cast<float>(
        std::pow(static_cast<double>(coefficient), upperPoles));
    const float feedbackFeedthrough = lowerFeedthrough
        + (upperFeedthrough - lowerFeedthrough) * poleFraction;
    const float drivenInput = sample * inputGain;
    float ladderInput = (drivenInput
        - feedbackGain * internalMemoryFeedback)
        / (1.0f + feedbackGain * feedbackFeedthrough);
    if (safeFeedbackSaturation > 1.0e-6f
        && feedbackGain > 1.0e-6f)
    {
        const float feedbackCharacter = upperRangeCharacter(
            safeFeedbackSaturation);
        const float feedbackDrive = 1.0f
            + 31.0f * feedbackCharacter;
        for (int iteration = 0; iteration < 4; ++iteration)
        {
            const float feedbackSignal = internalMemoryFeedback
                + feedbackFeedthrough * ladderInput;
            const float curve = std::tanh(
                feedbackDrive * feedbackSignal);
            const float curvedFeedback = curve / feedbackDrive;
            const float saturatedFeedback = feedbackSignal
                + (curvedFeedback - feedbackSignal)
                    * feedbackCharacter;
            const float saturationSlope = 1.0f
                + ((1.0f - curve * curve) - 1.0f)
                    * feedbackCharacter;
            const float derivative = 1.0f
                + feedbackGain * feedbackFeedthrough
                    * saturationSlope;
            if (std::abs(derivative) <= 1.0e-6f)
                break;
            ladderInput -= (ladderInput
                + feedbackGain * saturatedFeedback - drivenInput)
                    / derivative;
            ladderInput = sanitiseSample(ladderInput, 64.0f);
        }
    }
    ladderInput = sanitiseSample(ladderInput, 64.0f);
    std::array<float, maximumLadderStages + 1> taps {};
    taps[0] = ladderInput;
    float stageInput = ladderInput;
    for (int stage = 0; stage < upperPoles; ++stage)
    {
        auto& state = ladderStageState[static_cast<size_t>(stage)][stateIndex];
        const float delta = coefficient
            * (saturate(stageInput) - saturate(state));
        const float output = sanitiseSample(state + delta, 64.0f);
        state = sanitiseSample(output + delta, 64.0f);
        taps[static_cast<size_t>(stage + 1)] = output;
        stageInput = output;
    }
    const auto binomial = [](int n, int k)
    {
        int result = 1;
        for (int index = 1; index <= k; ++index)
            result = result * (n - index + 1) / index;
        return static_cast<float>(result);
    };
    const auto outputsForPoles = [&taps, &binomial,
                                  &filterTypeGains](int poles)
    {
        poles = juce::jlimit(1, maximumLadderStages, poles);
        const float low = taps[static_cast<size_t>(poles)];
        float high = 0.0f;
        for (int index = 0; index <= poles; ++index)
            high += ((index & 1) == 0 ? 1.0f : -1.0f)
                * binomial(poles, index)
                * taps[static_cast<size_t>(index)];
        int lowOrder = (poles + 1) / 2;
        int highOrder = poles - lowOrder;
        if (highOrder == 0)
            highOrder = 1;
        float band = 0.0f;
        for (int index = 0; index <= highOrder; ++index)
            band += ((index & 1) == 0 ? 1.0f : -1.0f)
                * binomial(highOrder, index)
                * taps[static_cast<size_t>(lowOrder + index)];
        band *= std::pow(2.0f, 0.5f * (lowOrder + highOrder));
        return dusk::filtertype::outputs(
            taps[0], low, band, high, filterTypeGains);
    };
    const auto selectType = [filterTypePosition](
        const std::array<float, dusk::filtertype::count>& outputs)
    {
        return dusk::filtertype::select(outputs, filterTypePosition);
    };
    const auto lowerOutputs = outputsForPoles(lowerPoles);
    const auto upperOutputs = outputsForPoles(upperPoles);
    const float lowerSelected = selectType(lowerOutputs);
    const float upperSelected = selectType(upperOutputs);
    return sanitiseSample(
        lowerSelected + (upperSelected - lowerSelected) * poleFraction,
        64.0f);
}

float DuskAudioProcessor::processOtaFilter(
    float sample, int engine, int channel, float filterTypePosition,
    float cutoffHz, float resonance, float slopeDbPerOctave,
    float cellDrive, float feedbackDamping,
    float resonanceCompensation, float gainDb,
    bool internalDistortion, float distortionAmount,
    int currentDistortion, int previousDistortion,
    float distortionCrossfade) noexcept
{
    const int safeEngine = juce::jlimit(0, filterEngineCount - 1, engine);
    const int safeChannel = juce::jlimit(0, channelCount - 1, channel);
    const auto stateIndex = static_cast<size_t>(
        safeEngine * channelCount + safeChannel);
    const float sampleRate = static_cast<float>(
        juce::jmax(1.0, currentSampleRate));
    const float maximumCutoff = juce::jmin(20000.0f, sampleRate * 0.45f);
    const float safeCutoff = juce::jlimit(
        20.0f, maximumCutoff, cutoffHz);
    const auto filterTypeGains = dusk::filtertype::gainsForDecibels(gainDb);
    const float g = std::tan(
        juce::MathConstants<float>::pi * safeCutoff / sampleRate);
    const float coefficient = g / (1.0f + g);
    const float safeResonance = juce::jlimit(0.0f, 1.0f, resonance);
    const float safeDrive = juce::jlimit(0.0f, 1.0f, cellDrive);
    const float safeDamping = juce::jlimit(
        0.0f, 1.0f, feedbackDamping);
    const float safeCompensation = juce::jlimit(
        0.0f, 1.0f, resonanceCompensation);
    const int filterTypeChoice = juce::jlimit(
        0, dusk::filtertype::count - 1,
        static_cast<int>(std::round(filterTypePosition)));
    const float cellPosition = dusk::filtertype::usesGain(filterTypeChoice)
        ? 2.0f : juce::jlimit(
        1.0f, static_cast<float>(maximumOtaStages),
        slopeDbPerOctave / 6.0f);
    const int lowerCells = juce::jlimit(
        1, maximumOtaStages, static_cast<int>(std::floor(cellPosition)));
    const int upperCells = juce::jmin(maximumOtaStages, lowerCells + 1);
    const float cellFraction = cellPosition - static_cast<float>(lowerCells);
    const float effectiveDamping = std::pow(safeDamping, 0.75f);
    const float dampingStability = 1.0f - 0.82f * effectiveDamping;
    const float feedbackGain = 0.95f * dampingStability * safeResonance;
    const float inputGain = 1.0f
        + 3.0f * safeResonance * safeCompensation;
    const float dampingCutoff = juce::jlimit(
        100.0f, maximumCutoff,
        maximumCutoff * std::pow(0.005f, effectiveDamping));
    const float dampingCoefficient = 1.0f - std::exp(
        -juce::MathConstants<float>::twoPi
            * dampingCutoff / sampleRate);
    auto& dampingState = otaFeedbackDampingState[stateIndex];
    dampingState = sanitiseSample(
        dampingState + dampingCoefficient
            * (otaFeedbackReturn[stateIndex] - dampingState),
        64.0f);
    const float boundedFeedback = 2.0f * std::tanh(
        dampingState * 0.5f);
    const float internalFeedback = internalDistortion
        ? sanitiseSample(processSelectedDistortion(
            boundedFeedback, distortionAmount, engine, channel,
            currentDistortion, previousDistortion, distortionCrossfade,
            otaInternalDistortionStateBank), 4.0f)
        : boundedFeedback;
    const float drivenInput = sanitiseSample(
        sample * inputGain - feedbackGain * internalFeedback, 64.0f);
    const float driveCharacter = upperRangeCharacter(safeDrive);
    const float driveGain = 1.0f + 39.0f * driveCharacter;
    const auto saturateDifference = [safeDrive, driveCharacter,
                                     driveGain](float value)
    {
        if (safeDrive <= 1.0e-6f)
            return value;
        const float curved = std::tanh(driveGain * value) / driveGain;
        return value + (curved - value) * driveCharacter;
    };
    std::array<float, maximumOtaStages + 1> taps {};
    taps[0] = drivenInput;
    float cellInput = drivenInput;
    for (int cell = 0; cell < upperCells; ++cell)
    {
        auto& state = otaStageState[static_cast<size_t>(cell)][stateIndex];
        const float delta = coefficient
            * saturateDifference(cellInput - state);
        const float output = sanitiseSample(state + delta, 64.0f);
        state = sanitiseSample(output + delta, 64.0f);
        taps[static_cast<size_t>(cell + 1)] = output;
        cellInput = output;
    }
    const auto binomial = [](int n, int k)
    {
        int result = 1;
        for (int index = 1; index <= k; ++index)
            result = result * (n - index + 1) / index;
        return static_cast<float>(result);
    };
    const auto outputsForCells = [&taps, &binomial,
                                  &filterTypeGains](int cells)
    {
        cells = juce::jlimit(1, maximumOtaStages, cells);
        const float low = taps[static_cast<size_t>(cells)];
        float high = 0.0f;
        for (int index = 0; index <= cells; ++index)
            high += ((index & 1) == 0 ? 1.0f : -1.0f)
                * binomial(cells, index)
                * taps[static_cast<size_t>(index)];
        int lowOrder = (cells + 1) / 2;
        int highOrder = cells - lowOrder;
        if (highOrder == 0)
            highOrder = 1;
        float band = 0.0f;
        for (int index = 0; index <= highOrder; ++index)
            band += ((index & 1) == 0 ? 1.0f : -1.0f)
                * binomial(highOrder, index)
                * taps[static_cast<size_t>(lowOrder + index)];
        band *= std::pow(2.0f, 0.5f * (lowOrder + highOrder));
        return dusk::filtertype::outputs(
            taps[0], low, band, high, filterTypeGains);
    };
    const auto selectType = [filterTypePosition](
        const std::array<float, dusk::filtertype::count>& outputs)
    {
        return dusk::filtertype::select(outputs, filterTypePosition);
    };
    const auto lowerOutputs = outputsForCells(lowerCells);
    const auto upperOutputs = outputsForCells(upperCells);
    const float lowerSelected = selectType(lowerOutputs);
    const float upperSelected = selectType(upperOutputs);
    otaFeedbackReturn[stateIndex] = sanitiseSample(
        taps[static_cast<size_t>(lowerCells)]
            + (taps[static_cast<size_t>(upperCells)]
                - taps[static_cast<size_t>(lowerCells)]) * cellFraction,
        64.0f);
    return sanitiseSample(
        lowerSelected + (upperSelected - lowerSelected) * cellFraction,
        64.0f);
}

float DuskAudioProcessor::processFilterArchitecture(
    float sample, int engine, int channel, bool internalDistortion) noexcept
{
    const auto index = static_cast<size_t>(engine);
    const auto value = [index](const auto& controls)
    {
        return controls[index].getCurrentValue();
    };
    const float filterTypePosition = value(filterTypeValue);
    const float cutoffHz = value(cutoffValue);
    const float basicResonance = value(resonanceValue);
    const float slopeDbPerOctave = value(slopeValue);
    const float filterGainDb = value(filterGainValue);
    const float distortionAmount = value(driveValue);
    const int currentDistortion = currentDistortionType[index];
    const int previousDistortion = previousDistortionType[index];
    const float distortionCrossfade = value(distortionTypeCrossfade);
    const auto processArchitecture = [&](int architecture)
    {
        switch (static_cast<dusk::architecture::Id>(
            dusk::architecture::normaliseChoice(architecture)))
        {
            case dusk::architecture::Id::ladder:
                return processLadderFilter(
                    sample, engine, channel, filterTypePosition, cutoffHz,
                    basicResonance, slopeDbPerOctave,
                    value(ladderStageSaturationValue),
                    value(ladderFeedbackSaturationValue),
                    value(ladderResonanceCompensationValue), filterGainDb,
                    internalDistortion, distortionAmount, currentDistortion,
                    previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::ota:
                return processOtaFilter(
                    sample, engine, channel, filterTypePosition, cutoffHz,
                    basicResonance, slopeDbPerOctave,
                    value(otaCellDriveValue),
                    value(otaFeedbackDampingValue),
                    value(otaResonanceCompensationValue), filterGainDb,
                    internalDistortion, distortionAmount, currentDistortion,
                    previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::comb:
                return processCombFilter(
                    sample, engine, channel, previousCombMode[index],
                    currentCombMode[index], value(combModeCrossfadeValue),
                    value(combFrequencyValue), value(combFeedbackValue),
                    value(combDampingValue), value(combFineTuneValue),
                    value(combPolarityValue), value(combStereoSpreadValue),
                    value(combDispersionValue),
                    value(combLoopSaturationValue),
                    value(combFeedbackLimitValue), internalDistortion,
                    distortionAmount, currentDistortion, previousDistortion,
                    distortionCrossfade);
            case dusk::architecture::Id::formant:
                return processFormantFilter(
                    sample, engine, channel, value(formantVowelValue),
                    value(formantShiftValue), value(formantFocusValue),
                    value(formantOneLevelValue),
                    value(formantTwoLevelValue),
                    value(formantThreeLevelValue),
                    value(formantBandwidthValue), value(formantSpreadValue),
                    value(formantTiltValue), internalDistortion,
                    distortionAmount, currentDistortion, previousDistortion,
                    distortionCrossfade);
            case dusk::architecture::Id::phaser:
                return processPhaserFilter(
                    sample, engine, channel, value(phaserFrequencyValue),
                    value(phaserFeedbackValue), value(phaserDepthValue),
                    value(phaserStagesValue), value(phaserSpreadValue),
                    value(phaserSkewValue), value(phaserDampingValue),
                    value(phaserStageSaturationValue),
                    value(phaserStereoValue), internalDistortion,
                    distortionAmount, currentDistortion, previousDistortion,
                    distortionCrossfade);
            case dusk::architecture::Id::modal:
                return processModalFilter(
                    sample, engine, channel, value(modalFrequencyValue),
                    value(modalDecayValue), value(modalBodyValue),
                    value(modalModesValue), value(modalRatioValue),
                    value(modalInharmonicityValue),
                    value(modalDecayTiltValue), value(modalDampingValue),
                    value(modalExcitationValue), internalDistortion,
                    distortionAmount, currentDistortion, previousDistortion,
                    distortionCrossfade);
            case dusk::architecture::Id::sallenKey:
                return processSallenKeyFilter(
                    sample, engine, channel, filterTypePosition, cutoffHz,
                    basicResonance, slopeDbPerOctave,
                    value(sallenKeyQCurveValue),
                    value(sallenKeyCellGainValue),
                    value(sallenKeyStageCouplingValue),
                    value(sallenKeyComponentVariationValue),
                    value(sallenKeyOpAmpSaturationValue),
                    value(sallenKeyHighFrequencyDampingValue), filterGainDb,
                    internalDistortion, distortionAmount, currentDistortion,
                    previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::diodeLadder:
                return processDiodeLadderFilter(
                    sample, engine, channel, internalDistortion, distortionAmount,
                    currentDistortion, previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::steinerParker:
                return processSteinerParkerFilter(
                    sample, engine, channel, filterTypePosition, cutoffHz,
                    basicResonance, slopeDbPerOctave,
                    value(steinerDiodeDriveValue),
                    value(steinerFeedbackClipValue),
                    value(steinerBiasValue), value(steinerPoleSpreadValue),
                    value(steinerResonanceCurveValue),
                    value(steinerResonanceCompensationValue), filterGainDb,
                    internalDistortion, distortionAmount, currentDistortion,
                    previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::vactrolLpg:
                return processVactrolLpgFilter(
                    sample, engine, channel, filterTypePosition, cutoffHz,
                    basicResonance, slopeDbPerOctave,
                    value(vactrolRiseValue), value(vactrolFallValue),
                    value(vactrolMemoryValue),
                    value(vactrolLevelCouplingValue),
                    value(vactrolWarmthValue), value(vactrolBleedValue),
                    filterGainDb, internalDistortion, distortionAmount,
                    currentDistortion, previousDistortion,
                    distortionCrossfade);
            case dusk::architecture::Id::korg35:
                return processKorg35Filter(
                    sample, engine, channel, internalDistortion, distortionAmount,
                    currentDistortion, previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::spectralBank:
                return processSpectralBankFilter(
                    sample, engine, channel, value(spectralCentreValue),
                    value(spectralSpanValue), value(spectralDepthValue),
                    value(spectralBandsValue), value(spectralWidthValue),
                    value(spectralPatternValue), value(spectralShiftValue),
                    value(spectralContrastValue), value(spectralTiltValue),
                    internalDistortion, distortionAmount, currentDistortion,
                    previousDistortion, distortionCrossfade);
            case dusk::architecture::Id::cleanSvf:
            default:
            {
                const float cleanResonance = shapedResonance(
                    basicResonance, value(resonanceShapeValue))
                    * value(resonanceLimitValue);
                return processSvfFilter(
                    sample, engine, channel, filterTypePosition, cutoffHz,
                    cleanResonance, slopeDbPerOctave, value(bassLossValue),
                    value(coreSaturationValue),
                    value(saturationAsymmetryValue), value(poleSpreadValue),
                    value(feedbackValue), value(feedbackLimitValue),
                    filterGainDb, internalDistortion, distortionAmount,
                    currentDistortion, previousDistortion,
                    distortionCrossfade);
            }
        }
    };
    const float blend = juce::jlimit(
        0.0f, 1.0f, value(architectureCrossfadeValue));
    const int safePrevious = dusk::architecture::normaliseChoice(
        previousArchitectureChoice[index]);
    const int safeCurrent = dusk::architecture::normaliseChoice(
        currentArchitectureChoice[index]);
    if (safePrevious == safeCurrent || blend >= 1.0f)
        return sanitiseSample(processArchitecture(safeCurrent), 64.0f);
    const float previousOutput = processArchitecture(safePrevious);
    const float currentOutput = processArchitecture(safeCurrent);
    return sanitiseSample(
        previousOutput + (currentOutput - previousOutput) * blend, 64.0f);
}

float DuskAudioProcessor::nextNoiseSample(uint32_t& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return static_cast<float>(static_cast<int32_t>(state))
        / 2147483648.0f;
}

float DuskAudioProcessor::sanitiseSample(float sample, float limit) noexcept
{
    if (! std::isfinite(sample))
        return 0.0f;
    return juce::jlimit(-limit, limit, sample);
}

void DuskAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    lastProcessBlockMs.store(
        juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
    lastCallbackWasBypassed.store(false, std::memory_order_relaxed);
    juce::ScopedNoDenormals noDenormals;
    captureMidiCC(midi);
    const int sampleCount = buffer.getNumSamples();
    auto mainOutput = getBusBuffer(buffer, false, 0);
    const int hostChannels = mainOutput.getNumChannels();
    const int activeChannels = juce::jmin(channelCount, hostChannels);
    for (int channel = activeChannels; channel < hostChannels; ++channel)
        mainOutput.clear(channel, 0, sampleCount);
    if (sampleCount <= 0 || activeChannels <= 0)
        return;
    if (pendingProcessingReset.exchange(false, std::memory_order_acq_rel))
    {
        resetProcessingState();
        bankClocks = {}; midiPhrases.reset();
    }

    using namespace dusk::sequencer;
    using dca::sequencerTrigger::Mode;
    using dca::sequencerTrigger::isStep;
    using dca::sequencerTrigger::isPlayed;
    using dca::sequencerTrigger::usesEnvelope;
    const bool midiInitiallyHeld = midiPhrases.held>0;
    int midiRises=0, lastPhraseOffset=0, lastNoteOffset=-1, lastReleaseOffset=sampleCount;
    for (const auto metadata : midi)
    {
        const auto message=metadata.getMessage();
        const int offset=juce::jlimit(0,sampleCount-1,metadata.samplePosition);
        if(message.isNoteOn())
        {
            lastNoteOffset=offset;
            if(midiPhrases.noteOn(message.getChannel(),message.getNoteNumber()))
            { ++midiRises; lastPhraseOffset=offset; lastReleaseOffset=sampleCount; }
        }
        else if(message.isNoteOff() || message.isAllNotesOff() || message.isAllSoundOff())
        {
            const bool wasHeld=midiPhrases.held>0;
            if(message.isNoteOff()) midiPhrases.noteOff(message.getChannel(),message.getNoteNumber());
            else midiPhrases.allOff(message.getChannel());
            if(wasHeld && midiPhrases.held==0) lastReleaseOffset=offset;
        }
    }
    // Detector runs after current sequencer frames: consume the previous
    // callback's complete envelope-edge summary to avoid a modulation cycle.
    const int envRises=envTriggerEdges.rises;
    const bool envelopeHigh=envTriggerEdges.high;
    const bool masterEnabled = load(masterSequencerEnabled) >= 0.5f;
    const int gateMode = juce::jlimit(
        0, 3, juce::roundToInt(load(raw.sequencerGateMode)));
    const bool gateEnabled = gateMode != 3;
    struct GateClock { bool enabled=false, once=false, running=false, stepped=false; double phase=0.0, increment=0.0, stepBase=0.0; int length=32, first=0, last=31, from=0, until=0; Direction direction=Direction::loop; } gateClock;
    std::array<int, bankCount> displaySteps { -1, -1, -1 };
    // Snapshot all slot choices once per block, including disabled banks/targets.
    // Even if a host writes a structural choice directly, only one owner may modulate.
    const auto targetLayout = masterEnabled ? sequencerTargetLayout() : TargetLayout {};
    const auto owners = targetLayout.owners();
    auto priorFrames = previousFrames;
    for (int bank = 0; bank < bankCount; ++bank)
        if (!masterEnabled || load(bankPointers(bank).sequencerEnabled) < 0.5f) priorFrames[static_cast<size_t>(bank)] = {};
    // Discard a previous-block modulation sample if its target has moved or been removed.
    for (int bank = 0; bank < bankCount; ++bank)
        for (size_t choice = 1; choice < owners.size(); ++choice)
            if (priorFrames[static_cast<size_t>(bank)][choice].assigned && owners[choice].bank != bank)
                priorFrames[static_cast<size_t>(bank)][choice] = {};
    std::array<ModulationFrame, bankCount> frames {};
    std::array<bool, targets.size()+1> hardTargets {};
    for (int bank = 0; bank < bankCount; ++bank)
    {
        const auto& bankRaw = bankPointers(bank);
        auto& clock = bankClocks[static_cast<size_t>(bank)];
        const bool sequenceEnabled = masterEnabled && load(bankRaw.sequencerEnabled) >= 0.5f;
        // Bank 1 supplies the shared Gate clock even with modulation disabled.
        const bool clockEnabled = sequenceEnabled || (bank == 0 && gateEnabled);
        if (!clockEnabled)
        {
            clock.suspend();
            continue;
        }
        const bool hostSync=load(bankRaw.sequencerHostSync)>=0.5f;
        auto direction=static_cast<Direction>(juce::jlimit(0,5,juce::roundToInt(load(bankRaw.sequencerDirection))));
        auto mode=static_cast<Mode>(juce::jlimit(0,4,juce::roundToInt(load(bankRaw.sequencerDirectionMode))));
        if(direction==Direction::played)
        {
            // Legacy host automation can still address the reserved old index.
            direction=Direction::loop;
            if(mode==Mode::normal) mode=Mode::played;
        }
        const bool changed=clock.select(mode,static_cast<int>(direction));
        const bool onceMode=direction==Direction::once;
        const bool stepMode=isStep(mode);
        const bool playedMode=isPlayed(mode);
        const bool envMode=usesEnvelope(mode);
        juce::Optional<juce::AudioPlayHead::PositionInfo> hostPosition;
        if(hostSync)
            if(auto* playhead=getPlayHead()) hostPosition=playhead->getPosition();
        double bpm=120.0;
        if(hostPosition.hasValue())
            if(const auto hostBpm=hostPosition->getBpm())
                if(std::isfinite(*hostBpm) && *hostBpm>0.0) bpm=juce::jlimit(10.0,1000.0,*hostBpm);
        const bool sourceHigh=envMode?envelopeHigh:midiPhrases.held>0;
        const int rises=envMode?envRises:midiRises;
        const int triggerOffset=envMode?0:lastPhraseOffset;
        const bool phraseTriggered=playedMode && (rises>0 || (changed && sourceHigh));
        const bool normalOnceTriggered=mode==Mode::normal && onceMode && lastNoteOffset>=0;
        if(normalOnceTriggered || phraseTriggered) clock.onceRunning=true;
        if(!onceMode) clock.onceRunning=false;
        const auto previousTick=clock.stepTick;
        const double previousElapsed=clock.stepElapsed;
        if(stepMode) clock.advanceSteps(rises);
        const bool playedDuring=sourceHigh || (!envMode && (midiInitiallyHeld || rises>0))
            || (envMode && rises>0);
        const bool clockRunning=stepMode ? clock.stepTick>=0
            : playedMode ? playedDuring && (!onceMode || clock.onceRunning)
            : !onceMode || clock.onceRunning;
        clock.sourceHeld=sourceHigh;

        std::array<float, dusk::sequencer::stepCount> steps {};
        const bool bipolar = sequenceEnabled && load(bankRaw.sequencerBipolar) >= 0.5f;
        const bool unipolarNegative = sequenceEnabled && ! bipolar
            && load(bankRaw.sequencerUnipolarNegative) >= 0.5f;
        const bool sequenceModulating = sequenceEnabled && clockRunning;
        const auto modulatedPrevious = [this, bank, sequenceModulating, &priorFrames](int target, const std::atomic<float>* parameter)
        {
            const float base = load(parameter);
            return sequenceModulating ? applySequencerFrames(dusk::sequencer::bankControlChoice(target, bank), base, priorFrames) : base;
        };
        if (sequenceEnabled)
        {
            float sequenceMinimum = 1.0f;
            float sequenceMaximum = 0.0f;
            for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            {
                const auto index = static_cast<size_t>(step);
                steps[index] = juce::jlimit(
                    0.0f, 1.0f, load(bankRaw.sequencerSteps[index]));
                sequenceMinimum = juce::jmin(sequenceMinimum, steps[index]);
                sequenceMaximum = juce::jmax(sequenceMaximum, steps[index]);
            }
            const float peak = juce::jlimit(-1.0f, 1.0f, modulatedPrevious(
                dusk::sequencer::sequencerDepthTargetChoice, bankRaw.sequencerPeak));
            const float move = juce::jlimit(-1.0f, 1.0f, modulatedPrevious(
                dusk::sequencer::sequencerOffsetTargetChoice, bankRaw.sequencerMove));
            if (std::abs(peak) > 0.000001f || std::abs(move) > 0.000001f)
                for (auto& value : steps)
                    value = dusk::sequencer::applyDepthOffset(
                        value, sequenceMinimum, sequenceMaximum,
                        peak, move, bipolar);
        }

        const int rate = juce::jlimit(
            0, dusk::sequencer::rateChoiceCount - 1,
            static_cast<int>(std::lround(load(bankRaw.sequencerRate))));
        const double beatsPerStep = dusk::sequencer::beatsForRate(rate);
        const double phaseIncrement = bpm / (
            60.0 * beatsPerStep * currentSampleRate);
        if(normalOnceTriggered || phraseTriggered)
            clock.freePhase=-static_cast<double>(normalOnceTriggered?lastNoteOffset:triggerOffset)*phaseIncrement;
        double clockPhaseAtBlockStart=clock.freePhase;
        double sequencePhase=clock.freePhase+0.5*static_cast<double>(sampleCount)*phaseIncrement;
        int activeFrom=0, activeUntil=sampleCount;
        if(playedMode)
        {
            if(phraseTriggered) activeFrom=triggerOffset;
            if(!envMode && !sourceHigh) activeUntil=lastReleaseOffset;
            if(activeUntil>activeFrom)
                sequencePhase=clock.freePhase+0.5*static_cast<double>(activeFrom+activeUntil)*phaseIncrement;
        }
        if(mode==Mode::normal && hostSync && !onceMode && hostPosition.hasValue())
            if(const auto ppq=hostPosition->getPpqPosition())
                if(std::isfinite(*ppq)){sequencePhase=*ppq/beatsPerStep; clockPhaseAtBlockStart=sequencePhase;}
        if(clockRunning && !stepMode)
            clock.freePhase+=static_cast<double>(playedMode?activeUntil:sampleCount)*phaseIncrement;
        if(!onceMode && clock.freePhase>1048576.0)
            clock.freePhase=std::fmod(clock.freePhase,static_cast<double>(stepCount*8));

        const int firstStep = juce::jlimit(
            1, dusk::sequencer::stepCount - 1,
            static_cast<int>(std::lround(modulatedPrevious(
                dusk::sequencer::sequencerStartTargetChoice,
                bankRaw.sequencerStart)))) - 1;
        const int lastStep = juce::jlimit(
            firstStep + 2, dusk::sequencer::stepCount,
            static_cast<int>(std::lround(modulatedPrevious(
                dusk::sequencer::sequencerEndTargetChoice,
                bankRaw.sequencerEnd)))) - 1;
        const float attack = juce::jlimit(0.0f, 1.0f, modulatedPrevious(
            dusk::sequencer::sequencerAttackTargetChoice, bankRaw.sequencerAttack));
        const float release = juce::jlimit(0.0f, 1.0f, modulatedPrevious(
            dusk::sequencer::sequencerReleaseTargetChoice,
            bankRaw.sequencerRelease));
        const int onceLength = lastStep - firstStep + 1;
        double stepBase=0.0;
        if(stepMode && clock.stepTick>=0)
        {
            const int cycle=direction==Direction::bounce?2*(onceLength-1):direction==Direction::random?8*onceLength:onceLength;
            clock.constrainStep(onceLength,cycle,onceMode);
            const bool finishedOnce=onceMode && previousTick>=onceLength-1;
            if(finishedOnce) clock.stepElapsed=previousElapsed;
            stepBase=static_cast<double>(clock.stepTick);
            sequencePhase=stepBase;
            if(rises>0 && !finishedOnce) activeFrom=triggerOffset;
            clockPhaseAtBlockStart=stepBase+clock.stepElapsed-static_cast<double>(activeFrom)*phaseIncrement;
            clock.stepElapsed=(std::min)(0.999999,clock.stepElapsed+static_cast<double>(sampleCount-activeFrom)*phaseIncrement);
        }
        const bool onceBlockRunning=onceMode && clock.onceRunning;
        const bool inRange=!onceMode || stepMode || (onceBlockRunning && oncePhaseActive(sequencePhase,onceLength));
        const bool sequenceActive=sequenceEnabled && clockRunning && inRange && activeUntil>activeFrom;
        if(onceBlockRunning && !stepMode && clock.freePhase>=onceLength) clock.onceRunning=false;
        if(playedMode && !sourceHigh) clock.onceRunning=false;
        float canonical=onceMode?0.5f:1.0f;
        if(sequenceActive)
            canonical=dusk::sequencer::evaluate(steps,sequencePhase,firstStep,lastStep,direction,
                stepMode?0.0f:attack,stepMode?0.0f:release);
        auto& frame = frames[static_cast<size_t>(bank)];
        if (sequenceActive)
            for (size_t slot = 0; slot < bankRaw.sequencerTargets.size(); ++slot)
            {
                if (load(bankRaw.sequencerTargetEnabled[slot]) < 0.5f) continue;
                const int choice = targetLayout.choices[static_cast<size_t>(bank)][slot];
                if (!TargetLayout::validChoice(choice)) continue;
                if (!(owners[static_cast<size_t>(choice)] == dca::targetOwnership::Location { bank, static_cast<int>(slot) })) continue;
                auto& destination = frame[static_cast<size_t>(canonicalTargetChoice(choice))];
                if (destination.assigned) continue;
                float value = canonical;
                const float phase = load(bankRaw.sequencerTargetPhase[slot]);
                if (phase > 0.0f && phase < 1.0f)
                    value = dusk::sequencer::evaluate(steps, dusk::sequencer::phaseWithTargetOffset(sequencePhase, onceLength, direction, phase), firstStep, lastStep, direction, stepMode?0.0f:attack, stepMode?0.0f:release);
                destination = { value, load(bankRaw.sequencerTargetDepth[slot]), true, bipolar, unipolarNegative };
                hardTargets[static_cast<size_t>(canonicalTargetChoice(choice))] = hardStepModulation(destination, stepMode, attack, release);
            }
        // Display every bank at the final sample, like Gate, independently of
        // the block-rate modulation evaluation. Each bank retains its own clock.
        const double displayPhase=stepMode?stepBase:clockPhaseAtBlockStart+static_cast<double>(sampleCount-1)*phaseIncrement;
        const bool displayActive=sequenceEnabled && clockRunning && (!playedMode || sourceHigh)
            && (!onceMode || stepMode || oncePhaseActive(displayPhase,onceLength));
        displaySteps[static_cast<size_t>(bank)]=displayActive?firstStep+dusk::sequencer::positionForPhase(displayPhase,onceLength,direction).current:-1;
        if(bank==0)
            gateClock={gateEnabled,onceMode&&!stepMode,clockRunning,stepMode,clockPhaseAtBlockStart,phaseIncrement,stepBase,
                onceLength,firstStep,lastStep,activeFrom,activeUntil,direction};
    }
    previousFrames = frames;
    for (size_t target = 1; target <= sequencerAnimatedNormalised.size(); ++target)
    {
        bool assigned = false;
        for (const auto& frame : frames) assigned = assigned || frame[static_cast<size_t>(canonicalTargetChoice(static_cast<int>(target)))].assigned;
        if (!assigned) sequencerAnimatedNormalised[target - 1].store(-1.0f, std::memory_order_relaxed);
    }
    const auto sequenced = [this, &frames](int target, const std::atomic<float>* parameter)
    { return applySequencerFrames(target, load(parameter), frames); };
    // Evaluate envelope controls AFTER the sequencer, then scan only the
    // chosen input bus before writing any output. Never feed ENV back to
    // sequencer or ENV controls. Effect destinations combine in that order.
    envAmounts.fill(0.0f);
    envTriggerEdges.beginBlock();
    const bool envOn=sequenced(envEnabledTargetChoice,envControls[6])>=0.5f;
    const bool external=sequenced(envExternalTargetChoice,envControls[7])>=0.5f;
    const bool sideAvailable=getBusCount(true)>1 && getChannelCountOfBus(true,1)>0;
    envExternalAvailable.store(sideAvailable,std::memory_order_relaxed);
    const bool envActive=envOn && (!external || sideAvailable);
    envEffective.store(envActive,std::memory_order_relaxed);
    const float sens=sequenced(envSensitivityTargetChoice,envControls[0]);
    const float att=sequenced(envAttackTargetChoice,envControls[1]);
    const float rel=sequenced(envReleaseTargetChoice,envControls[2]);
    const float hp=sequenced(envHPTargetChoice,envControls[3]);
    const float lp=sequenced(envLPTargetChoice,envControls[4]);
    const float depth=sequenced(envDepthTargetChoice,envControls[5])*0.01f;
    if (envActive)
    {
        if (!envWasActive || external!=envLastExternal) { envDetector.reset(); envTriggerEdges.reset(); envDetectedPeak=0; envHistoryCounter=0; }
        if (sens != envCoefficientSettings[0]) envGain = juce::Decibels::decibelsToGain(sens);
        if (att != envCoefficientSettings[1]) envAttackCoefficient = dusk::envelope::timeCoefficient(att,currentSampleRate);
        if (rel != envCoefficientSettings[2]) envReleaseCoefficient = dusk::envelope::timeCoefficient(rel,currentSampleRate);
        if (hp != envCoefficientSettings[3]) envHPCoefficient = onePoleCoefficient(hp,currentSampleRate);
        if (lp != envCoefficientSettings[4]) envLPCoefficient = onePoleCoefficient(lp,currentSampleRate);
        envCoefficientSettings = { sens, att, rel, hp, lp };
        const bool highPass = hp > 20, lowPass = lp < 20000;
        const auto input=getBusBuffer(buffer,true,external?1:0);
        const auto* inL=input.getReadPointer(0);
        const auto* inR=input.getNumChannels()>1?input.getReadPointer(1):inL;
        const unsigned graphPeriod=static_cast<unsigned>(juce::jmax(1.0,currentSampleRate/100.0));
        for(int sample=0;sample<sampleCount;++sample)
        {
            float detected=0;
            envBlockLevel=envDetector.step(inL[sample], inR[sample], envHPCoefficient, envLPCoefficient,
                highPass, lowPass, envGain, envAttackCoefficient, envReleaseCoefficient, detected);
            envTriggerEdges.observe(envBlockLevel);
            envDetectedPeak=juce::jmax(envDetectedPeak,detected);
            if (++envHistoryCounter>=graphPeriod)
            {
                envHistoryCounter=0;
                const auto write=envHistoryWrite.load(std::memory_order_relaxed);
                envHistory[write % envHistory.size()].store(dusk::envelope::pack(envDetectedPeak,envBlockLevel),std::memory_order_relaxed);
                envHistoryWrite.store((write+1)%static_cast<unsigned>(envHistory.size()),std::memory_order_release);
                envDetectedPeak=0;
            }
        }
        std::array<bool,dusk::sequencer::targets.size()+1> envOwned {};
        for (size_t slot=0;slot<envChoices.size();++slot)
        {
            const int choice=juce::roundToInt(load(envChoices[slot]));
            if (!isEnvelopeDestination(choice) || load(envEnabledSlots[slot])<0.5f) continue;
            const auto key=static_cast<size_t>(canonicalTargetChoice(choice));
            if (!envOwned[key]) { envOwned[key]=true; envAmounts[key]=depth*(2.0f*load(envDepths[slot])-1.0f); }
        }
    }
    else
    {
        envBlockLevel=0;
        envTriggerEdges.reset();
        if (envWasActive)
        {
            envDetector.reset();
            for (auto& cell:envHistory) cell.store(0,std::memory_order_relaxed);
        }
    }
    envWasActive=envActive;
    envLastExternal=external;

    const auto hard = [&hardTargets](int choice) noexcept
    { return hardTargets[static_cast<size_t>(canonicalTargetChoice(choice))]; };

    setModulatedTarget(driveValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1DriveTargetChoice,
            raw.filter1Drive) * 0.01f), hard(filter1DriveTargetChoice));
    setModulatedTarget(driveValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2DriveTargetChoice,
            raw.filter2Drive) * 0.01f), hard(filter2DriveTargetChoice));
    filterTypeValue[0].setTargetValue(juce::jlimit(
        0.0f, 8.0f, load(raw.filter1Type)));
    filterTypeValue[1].setTargetValue(juce::jlimit(
        0.0f, 8.0f, load(raw.filter2Type)));
    setModulatedTarget(cutoffValue[0], juce::jlimit(
        20.0f, 20000.0f, sequenced(
            dusk::sequencer::filter1CutoffTargetChoice,
            raw.filter1Cutoff)), hard(filter1CutoffTargetChoice));
    setModulatedTarget(resonanceValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1ResonanceTargetChoice,
            raw.filter1Resonance) * 0.01f), hard(filter1ResonanceTargetChoice));
    setModulatedTarget(cutoffValue[1], juce::jlimit(
        20.0f, 20000.0f, sequenced(
            dusk::sequencer::filter2CutoffTargetChoice,
            raw.filter2Cutoff)), hard(filter2CutoffTargetChoice));
    setModulatedTarget(resonanceValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2ResonanceTargetChoice,
            raw.filter2Resonance) * 0.01f), hard(filter2ResonanceTargetChoice));
    setModulatedTarget(resonanceShapeValue[0], juce::jlimit(
        -1.0f, 1.0f, sequenced(
            dusk::sequencer::filter1ResonanceShapeTargetChoice,
            raw.filter1ResonanceShape) * 0.01f), hard(filter1ResonanceShapeTargetChoice));
    setModulatedTarget(resonanceShapeValue[1], juce::jlimit(
        -1.0f, 1.0f, sequenced(
            dusk::sequencer::filter2ResonanceShapeTargetChoice,
            raw.filter2ResonanceShape) * 0.01f), hard(filter2ResonanceShapeTargetChoice));
    setModulatedTarget(resonanceLimitValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1ResonanceLimitTargetChoice,
            raw.filter1ResonanceLimit) * 0.01f), hard(filter1ResonanceLimitTargetChoice));
    setModulatedTarget(resonanceLimitValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2ResonanceLimitTargetChoice,
            raw.filter2ResonanceLimit) * 0.01f), hard(filter2ResonanceLimitTargetChoice));
    setModulatedTarget(bassLossValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1BassLossTargetChoice,
            raw.filter1BassLoss) * 0.01f), hard(filter1BassLossTargetChoice));
    setModulatedTarget(bassLossValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2BassLossTargetChoice,
            raw.filter2BassLoss) * 0.01f), hard(filter2BassLossTargetChoice));
    setModulatedTarget(coreSaturationValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CoreSaturationTargetChoice,
            raw.filter1CoreSaturation) * 0.01f), hard(filter1CoreSaturationTargetChoice));
    setModulatedTarget(coreSaturationValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CoreSaturationTargetChoice,
            raw.filter2CoreSaturation) * 0.01f), hard(filter2CoreSaturationTargetChoice));
    setModulatedTarget(saturationAsymmetryValue[0], juce::jlimit(
        -1.0f, 1.0f, sequenced(
            dusk::sequencer::filter1SaturationAsymmetryTargetChoice,
            raw.filter1SaturationAsymmetry) * 0.01f), hard(filter1SaturationAsymmetryTargetChoice));
    setModulatedTarget(saturationAsymmetryValue[1], juce::jlimit(
        -1.0f, 1.0f, sequenced(
            dusk::sequencer::filter2SaturationAsymmetryTargetChoice,
            raw.filter2SaturationAsymmetry) * 0.01f), hard(filter2SaturationAsymmetryTargetChoice));
    setModulatedTarget(poleSpreadValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1PoleSpreadTargetChoice,
            raw.filter1PoleSpread) * 0.01f), hard(filter1PoleSpreadTargetChoice));
    setModulatedTarget(poleSpreadValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2PoleSpreadTargetChoice,
            raw.filter2PoleSpread) * 0.01f), hard(filter2PoleSpreadTargetChoice));
    setModulatedTarget(feedbackValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1FeedbackTargetChoice,
            raw.filter1Feedback) * 0.01f), hard(filter1FeedbackTargetChoice));
    setModulatedTarget(feedbackValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2FeedbackTargetChoice,
            raw.filter2Feedback) * 0.01f), hard(filter2FeedbackTargetChoice));
    setModulatedTarget(feedbackLimitValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1FeedbackLimitTargetChoice,
            raw.filter1FeedbackLimit) * 0.01f), hard(filter1FeedbackLimitTargetChoice));
    setModulatedTarget(feedbackLimitValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2FeedbackLimitTargetChoice,
            raw.filter2FeedbackLimit) * 0.01f), hard(filter2FeedbackLimitTargetChoice));
    setModulatedTarget(ladderStageSaturationValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1LadderStageSaturationTargetChoice,
            raw.filter1LadderStageSaturation) * 0.01f), hard(filter1LadderStageSaturationTargetChoice));
    setModulatedTarget(ladderStageSaturationValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2LadderStageSaturationTargetChoice,
            raw.filter2LadderStageSaturation) * 0.01f), hard(filter2LadderStageSaturationTargetChoice));
    setModulatedTarget(ladderFeedbackSaturationValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1LadderFeedbackSaturationTargetChoice,
            raw.filter1LadderFeedbackSaturation) * 0.01f), hard(filter1LadderFeedbackSaturationTargetChoice));
    setModulatedTarget(ladderFeedbackSaturationValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2LadderFeedbackSaturationTargetChoice,
            raw.filter2LadderFeedbackSaturation) * 0.01f), hard(filter2LadderFeedbackSaturationTargetChoice));
    setModulatedTarget(ladderResonanceCompensationValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1LadderResonanceCompensationTargetChoice,
            raw.filter1LadderResonanceCompensation) * 0.01f), hard(filter1LadderResonanceCompensationTargetChoice));
    setModulatedTarget(ladderResonanceCompensationValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2LadderResonanceCompensationTargetChoice,
            raw.filter2LadderResonanceCompensation) * 0.01f), hard(filter2LadderResonanceCompensationTargetChoice));
    setModulatedTarget(otaCellDriveValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1OtaCellDriveTargetChoice,
            raw.filter1OtaCellDrive) * 0.01f), hard(filter1OtaCellDriveTargetChoice));
    setModulatedTarget(otaCellDriveValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2OtaCellDriveTargetChoice,
            raw.filter2OtaCellDrive) * 0.01f), hard(filter2OtaCellDriveTargetChoice));
    setModulatedTarget(otaFeedbackDampingValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1OtaFeedbackDampingTargetChoice,
            raw.filter1OtaFeedbackDamping) * 0.01f), hard(filter1OtaFeedbackDampingTargetChoice));
    setModulatedTarget(otaFeedbackDampingValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2OtaFeedbackDampingTargetChoice,
            raw.filter2OtaFeedbackDamping) * 0.01f), hard(filter2OtaFeedbackDampingTargetChoice));
    setModulatedTarget(otaResonanceCompensationValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1OtaResonanceCompensationTargetChoice,
            raw.filter1OtaResonanceCompensation) * 0.01f), hard(filter1OtaResonanceCompensationTargetChoice));
    setModulatedTarget(otaResonanceCompensationValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2OtaResonanceCompensationTargetChoice,
            raw.filter2OtaResonanceCompensation) * 0.01f), hard(filter2OtaResonanceCompensationTargetChoice));
    setModulatedTarget(combFrequencyValue[0], juce::jlimit(
        20.0f, 8000.0f, sequenced(
            dusk::sequencer::filter1CombFrequencyTargetChoice,
            raw.filter1CombFrequency)), hard(filter1CombFrequencyTargetChoice));
    setModulatedTarget(combFrequencyValue[1], juce::jlimit(
        20.0f, 8000.0f, sequenced(
            dusk::sequencer::filter2CombFrequencyTargetChoice,
            raw.filter2CombFrequency)), hard(filter2CombFrequencyTargetChoice));
    setModulatedTarget(combFeedbackValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CombFeedbackTargetChoice,
            raw.filter1CombFeedback) * 0.01f), hard(filter1CombFeedbackTargetChoice));
    setModulatedTarget(combFeedbackValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CombFeedbackTargetChoice,
            raw.filter2CombFeedback) * 0.01f), hard(filter2CombFeedbackTargetChoice));
    setModulatedTarget(combDampingValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CombDampingTargetChoice,
            raw.filter1CombDamping) * 0.01f), hard(filter1CombDampingTargetChoice));
    setModulatedTarget(combDampingValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CombDampingTargetChoice,
            raw.filter2CombDamping) * 0.01f), hard(filter2CombDampingTargetChoice));
    setModulatedTarget(combFineTuneValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1CombFineTuneTargetChoice,
            raw.filter1CombFineTune)), hard(filter1CombFineTuneTargetChoice));
    setModulatedTarget(combFineTuneValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2CombFineTuneTargetChoice,
            raw.filter2CombFineTune)), hard(filter2CombFineTuneTargetChoice));
    setModulatedTarget(combPolarityValue[0], juce::jlimit(
        -1.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CombPolarityTargetChoice,
            raw.filter1CombPolarity) * 0.01f), hard(filter1CombPolarityTargetChoice));
    setModulatedTarget(combPolarityValue[1], juce::jlimit(
        -1.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CombPolarityTargetChoice,
            raw.filter2CombPolarity) * 0.01f), hard(filter2CombPolarityTargetChoice));
    setModulatedTarget(combStereoSpreadValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1CombStereoSpreadTargetChoice,
            raw.filter1CombStereoSpread)), hard(filter1CombStereoSpreadTargetChoice));
    setModulatedTarget(combStereoSpreadValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2CombStereoSpreadTargetChoice,
            raw.filter2CombStereoSpread)), hard(filter2CombStereoSpreadTargetChoice));
    setModulatedTarget(combDispersionValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CombDispersionTargetChoice,
            raw.filter1CombDispersion) * 0.01f), hard(filter1CombDispersionTargetChoice));
    setModulatedTarget(combDispersionValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CombDispersionTargetChoice,
            raw.filter2CombDispersion) * 0.01f), hard(filter2CombDispersionTargetChoice));
    setModulatedTarget(combLoopSaturationValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CombLoopSaturationTargetChoice,
            raw.filter1CombLoopSaturation) * 0.01f), hard(filter1CombLoopSaturationTargetChoice));
    setModulatedTarget(combLoopSaturationValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CombLoopSaturationTargetChoice,
            raw.filter2CombLoopSaturation) * 0.01f), hard(filter2CombLoopSaturationTargetChoice));
    setModulatedTarget(combFeedbackLimitValue[0], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter1CombFeedbackLimitTargetChoice,
            raw.filter1CombFeedbackLimit) * 0.01f), hard(filter1CombFeedbackLimitTargetChoice));
    setModulatedTarget(combFeedbackLimitValue[1], juce::jlimit(
        0.0f, 1.0f, sequenced(
            dusk::sequencer::filter2CombFeedbackLimitTargetChoice,
            raw.filter2CombFeedbackLimit) * 0.01f), hard(filter2CombFeedbackLimitTargetChoice));
    setModulatedTarget(formantVowelValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1FormantVowelTargetChoice,
            raw.filter1FormantVowel)), hard(filter1FormantVowelTargetChoice));
    setModulatedTarget(formantVowelValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2FormantVowelTargetChoice,
            raw.filter2FormantVowel)), hard(filter2FormantVowelTargetChoice));
    setModulatedTarget(formantShiftValue[0], juce::jlimit(
        -24.0f, 24.0f, sequenced(
            dusk::sequencer::filter1FormantShiftTargetChoice,
            raw.filter1FormantShift)), hard(filter1FormantShiftTargetChoice));
    setModulatedTarget(formantShiftValue[1], juce::jlimit(
        -24.0f, 24.0f, sequenced(
            dusk::sequencer::filter2FormantShiftTargetChoice,
            raw.filter2FormantShift)), hard(filter2FormantShiftTargetChoice));
    setModulatedTarget(formantFocusValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1FormantFocusTargetChoice,
            raw.filter1FormantFocus)), hard(filter1FormantFocusTargetChoice));
    setModulatedTarget(formantFocusValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2FormantFocusTargetChoice,
            raw.filter2FormantFocus)), hard(filter2FormantFocusTargetChoice));
    setModulatedTarget(formantOneLevelValue[0], juce::jlimit(
        0.0f, 200.0f, sequenced(
            dusk::sequencer::filter1FormantOneLevelTargetChoice,
            raw.filter1FormantOneLevel)), hard(filter1FormantOneLevelTargetChoice));
    setModulatedTarget(formantOneLevelValue[1], juce::jlimit(
        0.0f, 200.0f, sequenced(
            dusk::sequencer::filter2FormantOneLevelTargetChoice,
            raw.filter2FormantOneLevel)), hard(filter2FormantOneLevelTargetChoice));
    setModulatedTarget(formantTwoLevelValue[0], juce::jlimit(
        0.0f, 200.0f, sequenced(
            dusk::sequencer::filter1FormantTwoLevelTargetChoice,
            raw.filter1FormantTwoLevel)), hard(filter1FormantTwoLevelTargetChoice));
    setModulatedTarget(formantTwoLevelValue[1], juce::jlimit(
        0.0f, 200.0f, sequenced(
            dusk::sequencer::filter2FormantTwoLevelTargetChoice,
            raw.filter2FormantTwoLevel)), hard(filter2FormantTwoLevelTargetChoice));
    setModulatedTarget(formantThreeLevelValue[0], juce::jlimit(
        0.0f, 200.0f, sequenced(
            dusk::sequencer::filter1FormantThreeLevelTargetChoice,
            raw.filter1FormantThreeLevel)), hard(filter1FormantThreeLevelTargetChoice));
    setModulatedTarget(formantThreeLevelValue[1], juce::jlimit(
        0.0f, 200.0f, sequenced(
            dusk::sequencer::filter2FormantThreeLevelTargetChoice,
            raw.filter2FormantThreeLevel)), hard(filter2FormantThreeLevelTargetChoice));
    setModulatedTarget(formantBandwidthValue[0], juce::jlimit(
        50.0f, 200.0f, sequenced(
            dusk::sequencer::filter1FormantBandwidthTargetChoice,
            raw.filter1FormantBandwidth)), hard(filter1FormantBandwidthTargetChoice));
    setModulatedTarget(formantBandwidthValue[1], juce::jlimit(
        50.0f, 200.0f, sequenced(
            dusk::sequencer::filter2FormantBandwidthTargetChoice,
            raw.filter2FormantBandwidth)), hard(filter2FormantBandwidthTargetChoice));
    setModulatedTarget(formantSpreadValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1FormantSpreadTargetChoice,
            raw.filter1FormantSpread)), hard(filter1FormantSpreadTargetChoice));
    setModulatedTarget(formantSpreadValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2FormantSpreadTargetChoice,
            raw.filter2FormantSpread)), hard(filter2FormantSpreadTargetChoice));
    setModulatedTarget(formantTiltValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1FormantTiltTargetChoice,
            raw.filter1FormantTilt)), hard(filter1FormantTiltTargetChoice));
    setModulatedTarget(formantTiltValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2FormantTiltTargetChoice,
            raw.filter2FormantTilt)), hard(filter2FormantTiltTargetChoice));
    setModulatedTarget(phaserFrequencyValue[0], juce::jlimit(
        20.0f, 20000.0f, sequenced(
            dusk::sequencer::filter1PhaserFrequencyTargetChoice,
            raw.filter1PhaserFrequency)), hard(filter1PhaserFrequencyTargetChoice));
    setModulatedTarget(phaserFrequencyValue[1], juce::jlimit(
        20.0f, 20000.0f, sequenced(
            dusk::sequencer::filter2PhaserFrequencyTargetChoice,
            raw.filter2PhaserFrequency)), hard(filter2PhaserFrequencyTargetChoice));
    setModulatedTarget(phaserFeedbackValue[0], juce::jlimit(
        -95.0f, 95.0f, sequenced(
            dusk::sequencer::filter1PhaserFeedbackTargetChoice,
            raw.filter1PhaserFeedback)), hard(filter1PhaserFeedbackTargetChoice));
    setModulatedTarget(phaserFeedbackValue[1], juce::jlimit(
        -95.0f, 95.0f, sequenced(
            dusk::sequencer::filter2PhaserFeedbackTargetChoice,
            raw.filter2PhaserFeedback)), hard(filter2PhaserFeedbackTargetChoice));
    setModulatedTarget(phaserDepthValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1PhaserDepthTargetChoice,
            raw.filter1PhaserDepth)), hard(filter1PhaserDepthTargetChoice));
    setModulatedTarget(phaserDepthValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2PhaserDepthTargetChoice,
            raw.filter2PhaserDepth)), hard(filter2PhaserDepthTargetChoice));
    setModulatedTarget(phaserStagesValue[0], juce::jlimit(
        2.0f, 12.0f, sequenced(
            dusk::sequencer::filter1PhaserStagesTargetChoice,
            raw.filter1PhaserStages)), hard(filter1PhaserStagesTargetChoice));
    setModulatedTarget(phaserStagesValue[1], juce::jlimit(
        2.0f, 12.0f, sequenced(
            dusk::sequencer::filter2PhaserStagesTargetChoice,
            raw.filter2PhaserStages)), hard(filter2PhaserStagesTargetChoice));
    setModulatedTarget(phaserSpreadValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1PhaserSpreadTargetChoice,
            raw.filter1PhaserSpread)), hard(filter1PhaserSpreadTargetChoice));
    setModulatedTarget(phaserSpreadValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2PhaserSpreadTargetChoice,
            raw.filter2PhaserSpread)), hard(filter2PhaserSpreadTargetChoice));
    setModulatedTarget(phaserSkewValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1PhaserSkewTargetChoice,
            raw.filter1PhaserSkew)), hard(filter1PhaserSkewTargetChoice));
    setModulatedTarget(phaserSkewValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2PhaserSkewTargetChoice,
            raw.filter2PhaserSkew)), hard(filter2PhaserSkewTargetChoice));
    setModulatedTarget(phaserDampingValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1PhaserDampingTargetChoice,
            raw.filter1PhaserDamping)), hard(filter1PhaserDampingTargetChoice));
    setModulatedTarget(phaserDampingValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2PhaserDampingTargetChoice,
            raw.filter2PhaserDamping)), hard(filter2PhaserDampingTargetChoice));
    setModulatedTarget(phaserStageSaturationValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1PhaserStageSaturationTargetChoice,
            raw.filter1PhaserStageSaturation)), hard(filter1PhaserStageSaturationTargetChoice));
    setModulatedTarget(phaserStageSaturationValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2PhaserStageSaturationTargetChoice,
            raw.filter2PhaserStageSaturation)), hard(filter2PhaserStageSaturationTargetChoice));
    setModulatedTarget(phaserStereoValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1PhaserStereoTargetChoice,
            raw.filter1PhaserStereo)), hard(filter1PhaserStereoTargetChoice));
    setModulatedTarget(phaserStereoValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2PhaserStereoTargetChoice,
            raw.filter2PhaserStereo)), hard(filter2PhaserStereoTargetChoice));
    setModulatedTarget(modalFrequencyValue[0], juce::jlimit(
        20.0f, 4000.0f, sequenced(
            dusk::sequencer::filter1ModalFrequencyTargetChoice,
            raw.filter1ModalFrequency)), hard(filter1ModalFrequencyTargetChoice));
    setModulatedTarget(modalFrequencyValue[1], juce::jlimit(
        20.0f, 4000.0f, sequenced(
            dusk::sequencer::filter2ModalFrequencyTargetChoice,
            raw.filter2ModalFrequency)), hard(filter2ModalFrequencyTargetChoice));
    setModulatedTarget(modalDecayValue[0], juce::jlimit(
        20.0f, 5000.0f, sequenced(
            dusk::sequencer::filter1ModalDecayTargetChoice,
            raw.filter1ModalDecay)), hard(filter1ModalDecayTargetChoice));
    setModulatedTarget(modalDecayValue[1], juce::jlimit(
        20.0f, 5000.0f, sequenced(
            dusk::sequencer::filter2ModalDecayTargetChoice,
            raw.filter2ModalDecay)), hard(filter2ModalDecayTargetChoice));
    setModulatedTarget(modalBodyValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1ModalBodyTargetChoice,
            raw.filter1ModalBody)), hard(filter1ModalBodyTargetChoice));
    setModulatedTarget(modalBodyValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2ModalBodyTargetChoice,
            raw.filter2ModalBody)), hard(filter2ModalBodyTargetChoice));
    setModulatedTarget(modalModesValue[0], juce::jlimit(
        1.0f, 8.0f, sequenced(
            dusk::sequencer::filter1ModalModesTargetChoice,
            raw.filter1ModalModes)), hard(filter1ModalModesTargetChoice));
    setModulatedTarget(modalModesValue[1], juce::jlimit(
        1.0f, 8.0f, sequenced(
            dusk::sequencer::filter2ModalModesTargetChoice,
            raw.filter2ModalModes)), hard(filter2ModalModesTargetChoice));
    setModulatedTarget(modalRatioValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1ModalRatioTargetChoice,
            raw.filter1ModalRatio)), hard(filter1ModalRatioTargetChoice));
    setModulatedTarget(modalRatioValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2ModalRatioTargetChoice,
            raw.filter2ModalRatio)), hard(filter2ModalRatioTargetChoice));
    setModulatedTarget(modalInharmonicityValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1ModalInharmonicityTargetChoice,
            raw.filter1ModalInharmonicity)), hard(filter1ModalInharmonicityTargetChoice));
    setModulatedTarget(modalInharmonicityValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2ModalInharmonicityTargetChoice,
            raw.filter2ModalInharmonicity)), hard(filter2ModalInharmonicityTargetChoice));
    setModulatedTarget(modalDecayTiltValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1ModalDecayTiltTargetChoice,
            raw.filter1ModalDecayTilt)), hard(filter1ModalDecayTiltTargetChoice));
    setModulatedTarget(modalDecayTiltValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2ModalDecayTiltTargetChoice,
            raw.filter2ModalDecayTilt)), hard(filter2ModalDecayTiltTargetChoice));
    setModulatedTarget(modalDampingValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1ModalDampingTargetChoice,
            raw.filter1ModalDamping)), hard(filter1ModalDampingTargetChoice));
    setModulatedTarget(modalDampingValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2ModalDampingTargetChoice,
            raw.filter2ModalDamping)), hard(filter2ModalDampingTargetChoice));
    setModulatedTarget(modalExcitationValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1ModalExcitationTargetChoice,
            raw.filter1ModalExcitation)), hard(filter1ModalExcitationTargetChoice));
    setModulatedTarget(modalExcitationValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2ModalExcitationTargetChoice,
            raw.filter2ModalExcitation)), hard(filter2ModalExcitationTargetChoice));
    setModulatedTarget(sallenKeyQCurveValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SallenKeyQCurveTargetChoice,
            raw.filter1SallenKeyQCurve)), hard(filter1SallenKeyQCurveTargetChoice));
    setModulatedTarget(sallenKeyQCurveValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SallenKeyQCurveTargetChoice,
            raw.filter2SallenKeyQCurve)), hard(filter2SallenKeyQCurveTargetChoice));
    setModulatedTarget(sallenKeyCellGainValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SallenKeyCellGainTargetChoice,
            raw.filter1SallenKeyCellGain)), hard(filter1SallenKeyCellGainTargetChoice));
    setModulatedTarget(sallenKeyCellGainValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SallenKeyCellGainTargetChoice,
            raw.filter2SallenKeyCellGain)), hard(filter2SallenKeyCellGainTargetChoice));
    setModulatedTarget(sallenKeyStageCouplingValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SallenKeyStageCouplingTargetChoice,
            raw.filter1SallenKeyStageCoupling)), hard(filter1SallenKeyStageCouplingTargetChoice));
    setModulatedTarget(sallenKeyStageCouplingValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SallenKeyStageCouplingTargetChoice,
            raw.filter2SallenKeyStageCoupling)), hard(filter2SallenKeyStageCouplingTargetChoice));
    setModulatedTarget(sallenKeyComponentVariationValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SallenKeyComponentVariationTargetChoice,
            raw.filter1SallenKeyComponentVariation)), hard(filter1SallenKeyComponentVariationTargetChoice));
    setModulatedTarget(sallenKeyComponentVariationValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SallenKeyComponentVariationTargetChoice,
            raw.filter2SallenKeyComponentVariation)), hard(filter2SallenKeyComponentVariationTargetChoice));
    setModulatedTarget(sallenKeyOpAmpSaturationValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SallenKeyOpAmpSaturationTargetChoice,
            raw.filter1SallenKeyOpAmpSaturation)), hard(filter1SallenKeyOpAmpSaturationTargetChoice));
    setModulatedTarget(sallenKeyOpAmpSaturationValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SallenKeyOpAmpSaturationTargetChoice,
            raw.filter2SallenKeyOpAmpSaturation)), hard(filter2SallenKeyOpAmpSaturationTargetChoice));
    setModulatedTarget(sallenKeyHighFrequencyDampingValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SallenKeyHighFrequencyDampingTargetChoice,
            raw.filter1SallenKeyHighFrequencyDamping)), hard(filter1SallenKeyHighFrequencyDampingTargetChoice));
    setModulatedTarget(sallenKeyHighFrequencyDampingValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SallenKeyHighFrequencyDampingTargetChoice,
            raw.filter2SallenKeyHighFrequencyDamping)), hard(filter2SallenKeyHighFrequencyDampingTargetChoice));
    setModulatedTarget(diodeLadderSaturationValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1DiodeLadderSaturationTargetChoice,
            raw.filter1DiodeLadderSaturation)), hard(filter1DiodeLadderSaturationTargetChoice));
    setModulatedTarget(diodeLadderSaturationValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2DiodeLadderSaturationTargetChoice,
            raw.filter2DiodeLadderSaturation)), hard(filter2DiodeLadderSaturationTargetChoice));
    setModulatedTarget(diodeLadderFeedbackClipValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1DiodeLadderFeedbackClipTargetChoice,
            raw.filter1DiodeLadderFeedbackClip)), hard(filter1DiodeLadderFeedbackClipTargetChoice));
    setModulatedTarget(diodeLadderFeedbackClipValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2DiodeLadderFeedbackClipTargetChoice,
            raw.filter2DiodeLadderFeedbackClip)), hard(filter2DiodeLadderFeedbackClipTargetChoice));
    setModulatedTarget(diodeLadderBiasValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1DiodeLadderBiasTargetChoice,
            raw.filter1DiodeLadderBias)), hard(filter1DiodeLadderBiasTargetChoice));
    setModulatedTarget(diodeLadderBiasValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2DiodeLadderBiasTargetChoice,
            raw.filter2DiodeLadderBias)), hard(filter2DiodeLadderBiasTargetChoice));
    setModulatedTarget(diodeLadderStageTiltValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1DiodeLadderStageTiltTargetChoice,
            raw.filter1DiodeLadderStageTilt)), hard(filter1DiodeLadderStageTiltTargetChoice));
    setModulatedTarget(diodeLadderStageTiltValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2DiodeLadderStageTiltTargetChoice,
            raw.filter2DiodeLadderStageTilt)), hard(filter2DiodeLadderStageTiltTargetChoice));
    setModulatedTarget(diodeLadderResonanceLossValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1DiodeLadderResonanceLossTargetChoice,
            raw.filter1DiodeLadderResonanceLoss)), hard(filter1DiodeLadderResonanceLossTargetChoice));
    setModulatedTarget(diodeLadderResonanceLossValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2DiodeLadderResonanceLossTargetChoice,
            raw.filter2DiodeLadderResonanceLoss)), hard(filter2DiodeLadderResonanceLossTargetChoice));
    setModulatedTarget(diodeLadderResonanceCompensationValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1DiodeLadderResonanceCompensationTargetChoice,
            raw.filter1DiodeLadderResonanceCompensation)), hard(filter1DiodeLadderResonanceCompensationTargetChoice));
    setModulatedTarget(diodeLadderResonanceCompensationValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2DiodeLadderResonanceCompensationTargetChoice,
            raw.filter2DiodeLadderResonanceCompensation)), hard(filter2DiodeLadderResonanceCompensationTargetChoice));
    setModulatedTarget(filterGainValue[0], juce::jlimit(
        -18.0f, 18.0f, sequenced(
            dusk::sequencer::filter1GainTargetChoice,
            raw.filter1Gain)), hard(filter1GainTargetChoice));
    setModulatedTarget(filterGainValue[1], juce::jlimit(
        -18.0f, 18.0f, sequenced(
            dusk::sequencer::filter2GainTargetChoice,
            raw.filter2Gain)), hard(filter2GainTargetChoice));
    setModulatedTarget(steinerDiodeDriveValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SteinerDiodeDriveTargetChoice,
            raw.filter1SteinerDiodeDrive)), hard(filter1SteinerDiodeDriveTargetChoice));
    setModulatedTarget(steinerDiodeDriveValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SteinerDiodeDriveTargetChoice,
            raw.filter2SteinerDiodeDrive)), hard(filter2SteinerDiodeDriveTargetChoice));
    setModulatedTarget(steinerFeedbackClipValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SteinerFeedbackClipTargetChoice,
            raw.filter1SteinerFeedbackClip)), hard(filter1SteinerFeedbackClipTargetChoice));
    setModulatedTarget(steinerFeedbackClipValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SteinerFeedbackClipTargetChoice,
            raw.filter2SteinerFeedbackClip)), hard(filter2SteinerFeedbackClipTargetChoice));
    setModulatedTarget(steinerBiasValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SteinerBiasTargetChoice,
            raw.filter1SteinerBias)), hard(filter1SteinerBiasTargetChoice));
    setModulatedTarget(steinerBiasValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SteinerBiasTargetChoice,
            raw.filter2SteinerBias)), hard(filter2SteinerBiasTargetChoice));
    setModulatedTarget(steinerPoleSpreadValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SteinerPoleSpreadTargetChoice,
            raw.filter1SteinerPoleSpread)), hard(filter1SteinerPoleSpreadTargetChoice));
    setModulatedTarget(steinerPoleSpreadValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SteinerPoleSpreadTargetChoice,
            raw.filter2SteinerPoleSpread)), hard(filter2SteinerPoleSpreadTargetChoice));
    setModulatedTarget(steinerResonanceCurveValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SteinerResonanceCurveTargetChoice,
            raw.filter1SteinerResonanceCurve)), hard(filter1SteinerResonanceCurveTargetChoice));
    setModulatedTarget(steinerResonanceCurveValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SteinerResonanceCurveTargetChoice,
            raw.filter2SteinerResonanceCurve)), hard(filter2SteinerResonanceCurveTargetChoice));
    setModulatedTarget(steinerResonanceCompensationValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SteinerResonanceCompensationTargetChoice,
            raw.filter1SteinerResonanceCompensation)), hard(filter1SteinerResonanceCompensationTargetChoice));
    setModulatedTarget(steinerResonanceCompensationValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SteinerResonanceCompensationTargetChoice,
            raw.filter2SteinerResonanceCompensation)), hard(filter2SteinerResonanceCompensationTargetChoice));
    setModulatedTarget(vactrolRiseValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1VactrolRiseTargetChoice,
            raw.filter1VactrolRise)), hard(filter1VactrolRiseTargetChoice));
    setModulatedTarget(vactrolRiseValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2VactrolRiseTargetChoice,
            raw.filter2VactrolRise)), hard(filter2VactrolRiseTargetChoice));
    setModulatedTarget(vactrolFallValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1VactrolFallTargetChoice,
            raw.filter1VactrolFall)), hard(filter1VactrolFallTargetChoice));
    setModulatedTarget(vactrolFallValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2VactrolFallTargetChoice,
            raw.filter2VactrolFall)), hard(filter2VactrolFallTargetChoice));
    setModulatedTarget(vactrolMemoryValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1VactrolMemoryTargetChoice,
            raw.filter1VactrolMemory)), hard(filter1VactrolMemoryTargetChoice));
    setModulatedTarget(vactrolMemoryValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2VactrolMemoryTargetChoice,
            raw.filter2VactrolMemory)), hard(filter2VactrolMemoryTargetChoice));
    setModulatedTarget(vactrolLevelCouplingValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1VactrolLevelCouplingTargetChoice,
            raw.filter1VactrolLevelCoupling)), hard(filter1VactrolLevelCouplingTargetChoice));
    setModulatedTarget(vactrolLevelCouplingValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2VactrolLevelCouplingTargetChoice,
            raw.filter2VactrolLevelCoupling)), hard(filter2VactrolLevelCouplingTargetChoice));
    setModulatedTarget(vactrolWarmthValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1VactrolWarmthTargetChoice,
            raw.filter1VactrolWarmth)), hard(filter1VactrolWarmthTargetChoice));
    setModulatedTarget(vactrolWarmthValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2VactrolWarmthTargetChoice,
            raw.filter2VactrolWarmth)), hard(filter2VactrolWarmthTargetChoice));
    setModulatedTarget(vactrolBleedValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1VactrolBleedTargetChoice,
            raw.filter1VactrolBleed)), hard(filter1VactrolBleedTargetChoice));
    setModulatedTarget(vactrolBleedValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2VactrolBleedTargetChoice,
            raw.filter2VactrolBleed)), hard(filter2VactrolBleedTargetChoice));
    setModulatedTarget(korg35ChipDriveValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1Korg35ChipDriveTargetChoice,
            raw.filter1Korg35ChipDrive)), hard(filter1Korg35ChipDriveTargetChoice));
    setModulatedTarget(korg35ChipDriveValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2Korg35ChipDriveTargetChoice,
            raw.filter2Korg35ChipDrive)), hard(filter2Korg35ChipDriveTargetChoice));
    setModulatedTarget(korg35FeedbackClipValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1Korg35FeedbackClipTargetChoice,
            raw.filter1Korg35FeedbackClip)), hard(filter1Korg35FeedbackClipTargetChoice));
    setModulatedTarget(korg35FeedbackClipValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2Korg35FeedbackClipTargetChoice,
            raw.filter2Korg35FeedbackClip)), hard(filter2Korg35FeedbackClipTargetChoice));
    setModulatedTarget(korg35BiasValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1Korg35BiasTargetChoice,
            raw.filter1Korg35Bias)), hard(filter1Korg35BiasTargetChoice));
    setModulatedTarget(korg35BiasValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2Korg35BiasTargetChoice,
            raw.filter2Korg35Bias)), hard(filter2Korg35BiasTargetChoice));
    setModulatedTarget(korg35FeedbackToneValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1Korg35FeedbackToneTargetChoice,
            raw.filter1Korg35FeedbackTone)), hard(filter1Korg35FeedbackToneTargetChoice));
    setModulatedTarget(korg35FeedbackToneValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2Korg35FeedbackToneTargetChoice,
            raw.filter2Korg35FeedbackTone)), hard(filter2Korg35FeedbackToneTargetChoice));
    setModulatedTarget(korg35BassLossValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1Korg35BassLossTargetChoice,
            raw.filter1Korg35BassLoss)), hard(filter1Korg35BassLossTargetChoice));
    setModulatedTarget(korg35BassLossValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2Korg35BassLossTargetChoice,
            raw.filter2Korg35BassLoss)), hard(filter2Korg35BassLossTargetChoice));
    setModulatedTarget(korg35ResonanceCompensationValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1Korg35ResonanceCompensationTargetChoice,
            raw.filter1Korg35ResonanceCompensation)), hard(filter1Korg35ResonanceCompensationTargetChoice));
    setModulatedTarget(korg35ResonanceCompensationValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2Korg35ResonanceCompensationTargetChoice,
            raw.filter2Korg35ResonanceCompensation)), hard(filter2Korg35ResonanceCompensationTargetChoice));
    setModulatedTarget(spectralCentreValue[0], juce::jlimit(
        40.0f, 8000.0f, sequenced(
            dusk::sequencer::filter1SpectralCentreTargetChoice,
            raw.filter1SpectralCentre)), hard(filter1SpectralCentreTargetChoice));
    setModulatedTarget(spectralCentreValue[1], juce::jlimit(
        40.0f, 8000.0f, sequenced(
            dusk::sequencer::filter2SpectralCentreTargetChoice,
            raw.filter2SpectralCentre)), hard(filter2SpectralCentreTargetChoice));
    setModulatedTarget(spectralSpanValue[0], juce::jlimit(
        0.5f, 6.0f, sequenced(
            dusk::sequencer::filter1SpectralSpanTargetChoice,
            raw.filter1SpectralSpan)), hard(filter1SpectralSpanTargetChoice));
    setModulatedTarget(spectralSpanValue[1], juce::jlimit(
        0.5f, 6.0f, sequenced(
            dusk::sequencer::filter2SpectralSpanTargetChoice,
            raw.filter2SpectralSpan)), hard(filter2SpectralSpanTargetChoice));
    setModulatedTarget(spectralDepthValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SpectralDepthTargetChoice,
            raw.filter1SpectralDepth)), hard(filter1SpectralDepthTargetChoice));
    setModulatedTarget(spectralDepthValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SpectralDepthTargetChoice,
            raw.filter2SpectralDepth)), hard(filter2SpectralDepthTargetChoice));
    setModulatedTarget(spectralBandsValue[0], juce::jlimit(
        2.0f, 8.0f, sequenced(
            dusk::sequencer::filter1SpectralBandsTargetChoice,
            raw.filter1SpectralBands)), hard(filter1SpectralBandsTargetChoice));
    setModulatedTarget(spectralBandsValue[1], juce::jlimit(
        2.0f, 8.0f, sequenced(
            dusk::sequencer::filter2SpectralBandsTargetChoice,
            raw.filter2SpectralBands)), hard(filter2SpectralBandsTargetChoice));
    setModulatedTarget(spectralWidthValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SpectralWidthTargetChoice,
            raw.filter1SpectralWidth)), hard(filter1SpectralWidthTargetChoice));
    setModulatedTarget(spectralWidthValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SpectralWidthTargetChoice,
            raw.filter2SpectralWidth)), hard(filter2SpectralWidthTargetChoice));
    setModulatedTarget(spectralPatternValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SpectralPatternTargetChoice,
            raw.filter1SpectralPattern)), hard(filter1SpectralPatternTargetChoice));
    setModulatedTarget(spectralPatternValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SpectralPatternTargetChoice,
            raw.filter2SpectralPattern)), hard(filter2SpectralPatternTargetChoice));
    setModulatedTarget(spectralShiftValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SpectralShiftTargetChoice,
            raw.filter1SpectralShift)), hard(filter1SpectralShiftTargetChoice));
    setModulatedTarget(spectralShiftValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SpectralShiftTargetChoice,
            raw.filter2SpectralShift)), hard(filter2SpectralShiftTargetChoice));
    setModulatedTarget(spectralContrastValue[0], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SpectralContrastTargetChoice,
            raw.filter1SpectralContrast)), hard(filter1SpectralContrastTargetChoice));
    setModulatedTarget(spectralContrastValue[1], juce::jlimit(
        0.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SpectralContrastTargetChoice,
            raw.filter2SpectralContrast)), hard(filter2SpectralContrastTargetChoice));
    setModulatedTarget(spectralTiltValue[0], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter1SpectralTiltTargetChoice,
            raw.filter1SpectralTilt)), hard(filter1SpectralTiltTargetChoice));
    setModulatedTarget(spectralTiltValue[1], juce::jlimit(
        -100.0f, 100.0f, sequenced(
            dusk::sequencer::filter2SpectralTiltTargetChoice,
            raw.filter2SpectralTilt)), hard(filter2SpectralTiltTargetChoice));
    setModulatedTarget(slopeValue[0], juce::jlimit(
        6.0f, 48.0f, sequenced(
            dusk::sequencer::filter1SlopeTargetChoice,
            raw.filter1Slope)), hard(filter1SlopeTargetChoice));
    setModulatedTarget(slopeValue[1], juce::jlimit(
        6.0f, 48.0f, sequenced(
            dusk::sequencer::filter2SlopeTargetChoice,
            raw.filter2Slope)), hard(filter2SlopeTargetChoice));
    setModulatedTarget(filterEnabledValue[0], 
        sequenced(dusk::sequencer::filter1EnabledTargetChoice, raw.filter1Enabled) >= 0.5f ? 1.0f : 0.0f, hard(filter1EnabledTargetChoice));
    setModulatedTarget(filterEnabledValue[1], 
        sequenced(dusk::sequencer::filter2EnabledTargetChoice, raw.filter2Enabled) >= 0.5f ? 1.0f : 0.0f, hard(filter2EnabledTargetChoice));
    setModulatedTarget(mixValue, juce::jlimit(
        0.0f, 1.0f, sequenced(dusk::sequencer::mixTargetChoice,
            raw.mix) * 0.01f), hard(mixTargetChoice));
    setModulatedTarget(outputGainValue, juce::Decibels::decibelsToGain(
        sequenced(dusk::sequencer::outputTargetChoice, raw.output)), hard(outputTargetChoice));
    const bool sequencedBypass = sequenced(dusk::sequencer::bypassTargetChoice, raw.bypass) >= 0.5f;
    setModulatedTarget(bypassValue, sequencedBypass ? 1.0f : 0.0f, hard(bypassTargetChoice));

    const std::array<const std::atomic<float>*, filterEngineCount> types {
        raw.filter1DistortionType, raw.filter2DistortionType
    };
    for (int engine = 0; engine < filterEngineCount; ++engine)
    {
        const auto index = static_cast<size_t>(engine);
        const int selectedDistortion = distortionAlgorithmForChoice(
            static_cast<int>(std::lround(load(types[index]))));
        if (selectedDistortion != currentDistortionType[index])
        {
            previousDistortionType[index] = currentDistortionType[index];
            currentDistortionType[index] = selectedDistortion;
            distortionTypeCrossfade[index].setCurrentAndTargetValue(0.0f);
            distortionTypeCrossfade[index].reset(
                currentSampleRate, smoothingSeconds);
            distortionTypeCrossfade[index].setTargetValue(1.0f);
        }
    }

    const std::array<int, filterEngineCount> combModes {
        juce::jlimit(0, combModeCount - 1,
            static_cast<int>(std::lround(load(raw.filter1CombMode)))),
        juce::jlimit(0, combModeCount - 1,
            static_cast<int>(std::lround(load(raw.filter2CombMode))))
    };
    for (int engine = 0; engine < filterEngineCount; ++engine)
    {
        const auto index = static_cast<size_t>(engine);
        if (combModes[index] == currentCombMode[index])
            continue;
        previousCombMode[index] = currentCombMode[index];
        currentCombMode[index] = combModes[index];
        combModeCrossfadeValue[index].setCurrentAndTargetValue(0.0f);
        combModeCrossfadeValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        combModeCrossfadeValue[index].setTargetValue(1.0f);
    }

    const int routing = juce::jlimit(
        0, 4, static_cast<int>(std::lround(load(raw.routing))));
    const std::array<int, filterEngineCount> architecture {
        dusk::architecture::normaliseChoice(static_cast<int>(std::lround(
            load(raw.filter1Architecture)))),
        dusk::architecture::normaliseChoice(static_cast<int>(std::lround(
            load(raw.filter2Architecture))))
    };
    for (int engine = 0; engine < filterEngineCount; ++engine)
    {
        const auto index = static_cast<size_t>(engine);
        if (architecture[index] == currentArchitectureChoice[index])
            continue;
        previousArchitectureChoice[index] = currentArchitectureChoice[index];
        currentArchitectureChoice[index] = architecture[index];
        architectureCrossfadeValue[index].setCurrentAndTargetValue(0.0f);
        architectureCrossfadeValue[index].reset(
            currentSampleRate, nonlinearSmoothingSeconds);
        architectureCrossfadeValue[index].setTargetValue(1.0f);
    }
    const std::array<int, filterEngineCount> placement {
        juce::jlimit(0, 2, static_cast<int>(std::lround(
            load(raw.filter1DistortionPlacement)))),
        juce::jlimit(0, 2, static_cast<int>(std::lround(
            load(raw.filter2DistortionPlacement))))
    };

    if (sequencedBypass
        && ! bypassValue.isSmoothing()
        && bypassValue.getCurrentValue() >= 0.999999f
        && !gateEnabled && sequencerGateEnvelopes.open())
    {
        std::uint32_t displaySnapshot = 0;
        for (int bank = 0; bank < bankCount; ++bank)
            displaySnapshot |= static_cast<std::uint32_t>(displaySteps[static_cast<size_t>(bank)] + 1) << (6 * bank);
        sequencerDisplaySteps.store(displaySnapshot, std::memory_order_relaxed);
        return;
    }

    std::array<dusk::sequencer::GateStepMode,
               dusk::sequencer::stepCount> gateSteps {};
    if (gateEnabled)
        for (int step = 0; step < dusk::sequencer::stepCount; ++step)
            gateSteps[static_cast<size_t>(step)] =
                dusk::sequencer::gateStepModeFromChoice(
                    load(raw.sequencerGateSteps[static_cast<size_t>(step)]));
    const float shortLength = juce::jlimit(0.10f, 0.60f, sequenced(
        dusk::sequencer::sequencerGateShortTargetChoice,
        raw.sequencerGateShortLength));
    const float longLength = juce::jlimit(0.65f, 0.95f, sequenced(
        dusk::sequencer::sequencerGateLongTargetChoice,
        raw.sequencerGateLongLength));
    const bool gateProcessing = gateEnabled || !sequencerGateEnvelopes.open();
    const double gateAttack = gateProcessing ? dusk::sequencer::gateSmoothingCoefficient(
        juce::jlimit(0.0f, 100.0f, sequenced(dusk::sequencer::sequencerGateAttackTargetChoice,
            raw.sequencerGateAttack)), currentSampleRate) : 0.0f;
    const double gateRelease = gateProcessing ? dusk::sequencer::gateSmoothingCoefficient(
        juce::jlimit(0.0f, 100.0f, sequenced(dusk::sequencer::sequencerGateReleaseTargetChoice,
            raw.sequencerGateRelease)), currentSampleRate) : 0.0f;
    int gateActiveStep = -1;

    // Only the selected architecture (and the outgoing architecture during
    // its short crossfade) can be heard. Advance every other architecture's
    // parameter ramps once per block instead of once per sample. This keeps
    // their eventual values and activation behaviour intact while removing
    // a large amount of redundant work from the audio thread.
    constexpr auto architectureCount = dusk::architecture::descriptors.size();
    std::array<bool, filterEngineCount> engineActive {};
    std::array<std::array<bool, architectureCount>, filterEngineCount>
        architectureActive {};
    for (int engine = 0; engine < filterEngineCount; ++engine)
    {
        const auto index = static_cast<size_t>(engine);
        const bool routed = routing >= 2 || routing == engine;
        const bool enabled = filterEnabledValue[index].isSmoothing()
            || filterEnabledValue[index].getCurrentValue() > 1.0e-6f
            || filterEnabledValue[index].getTargetValue() > 1.0e-6f;
        engineActive[index] = routed && enabled;
        if (! routed || ! enabled)
            continue;

        architectureActive[index][static_cast<size_t>(
            currentArchitectureChoice[index])] = true;
        if (architectureCrossfadeValue[index].isSmoothing())
            architectureActive[index][static_cast<size_t>(
                previousArchitectureChoice[index])] = true;
    }
    // Determine which ramps need a sample clock once per block. Both stereo
    // channels then read the same current value, including during crossfades.
    using Processor = DuskAudioProcessor;
    using Architecture = dusk::architecture::Id;
    using LinearMember = decltype(&Processor::driveValue);
    using FrequencyMember = decltype(&Processor::combFrequencyValue);
    static constexpr LinearMember sharedControls[] {
        &Processor::driveValue,
        &Processor::filterTypeValue,
        &Processor::cutoffValue,
        &Processor::resonanceValue,
        &Processor::resonanceShapeValue,
        &Processor::resonanceLimitValue,
        &Processor::filterGainValue,
        &Processor::slopeValue,
        &Processor::filterEnabledValue,
        &Processor::architectureCrossfadeValue,
        &Processor::distortionTypeCrossfade,
    };
    static constexpr std::pair<Architecture, LinearMember> designerControls[] {
        { Architecture::cleanSvf, &Processor::bassLossValue },
        { Architecture::cleanSvf, &Processor::coreSaturationValue },
        { Architecture::cleanSvf, &Processor::saturationAsymmetryValue },
        { Architecture::cleanSvf, &Processor::poleSpreadValue },
        { Architecture::cleanSvf, &Processor::feedbackValue },
        { Architecture::cleanSvf, &Processor::feedbackLimitValue },
        { Architecture::ladder, &Processor::ladderStageSaturationValue },
        { Architecture::ladder, &Processor::ladderFeedbackSaturationValue },
        { Architecture::ladder, &Processor::ladderResonanceCompensationValue },
        { Architecture::ota, &Processor::otaCellDriveValue },
        { Architecture::ota, &Processor::otaFeedbackDampingValue },
        { Architecture::ota, &Processor::otaResonanceCompensationValue },
        { Architecture::comb, &Processor::combFeedbackValue },
        { Architecture::comb, &Processor::combDampingValue },
        { Architecture::comb, &Processor::combFineTuneValue },
        { Architecture::comb, &Processor::combPolarityValue },
        { Architecture::comb, &Processor::combStereoSpreadValue },
        { Architecture::comb, &Processor::combDispersionValue },
        { Architecture::comb, &Processor::combLoopSaturationValue },
        { Architecture::comb, &Processor::combFeedbackLimitValue },
        { Architecture::comb, &Processor::combModeCrossfadeValue },
        { Architecture::formant, &Processor::formantVowelValue },
        { Architecture::formant, &Processor::formantShiftValue },
        { Architecture::formant, &Processor::formantFocusValue },
        { Architecture::formant, &Processor::formantOneLevelValue },
        { Architecture::formant, &Processor::formantTwoLevelValue },
        { Architecture::formant, &Processor::formantThreeLevelValue },
        { Architecture::formant, &Processor::formantBandwidthValue },
        { Architecture::formant, &Processor::formantSpreadValue },
        { Architecture::formant, &Processor::formantTiltValue },
        { Architecture::phaser, &Processor::phaserFeedbackValue },
        { Architecture::phaser, &Processor::phaserDepthValue },
        { Architecture::phaser, &Processor::phaserStagesValue },
        { Architecture::phaser, &Processor::phaserSpreadValue },
        { Architecture::phaser, &Processor::phaserSkewValue },
        { Architecture::phaser, &Processor::phaserDampingValue },
        { Architecture::phaser, &Processor::phaserStageSaturationValue },
        { Architecture::phaser, &Processor::phaserStereoValue },
        { Architecture::modal, &Processor::modalDecayValue },
        { Architecture::modal, &Processor::modalBodyValue },
        { Architecture::modal, &Processor::modalModesValue },
        { Architecture::modal, &Processor::modalRatioValue },
        { Architecture::modal, &Processor::modalInharmonicityValue },
        { Architecture::modal, &Processor::modalDecayTiltValue },
        { Architecture::modal, &Processor::modalDampingValue },
        { Architecture::modal, &Processor::modalExcitationValue },
        { Architecture::sallenKey, &Processor::sallenKeyQCurveValue },
        { Architecture::sallenKey, &Processor::sallenKeyCellGainValue },
        { Architecture::sallenKey, &Processor::sallenKeyStageCouplingValue },
        { Architecture::sallenKey, &Processor::sallenKeyComponentVariationValue },
        { Architecture::sallenKey, &Processor::sallenKeyOpAmpSaturationValue },
        { Architecture::sallenKey, &Processor::sallenKeyHighFrequencyDampingValue },
        { Architecture::diodeLadder, &Processor::diodeLadderSaturationValue },
        { Architecture::diodeLadder, &Processor::diodeLadderFeedbackClipValue },
        { Architecture::diodeLadder, &Processor::diodeLadderBiasValue },
        { Architecture::diodeLadder, &Processor::diodeLadderStageTiltValue },
        { Architecture::diodeLadder, &Processor::diodeLadderResonanceLossValue },
        { Architecture::diodeLadder, &Processor::diodeLadderResonanceCompensationValue },
        { Architecture::steinerParker, &Processor::steinerDiodeDriveValue },
        { Architecture::steinerParker, &Processor::steinerFeedbackClipValue },
        { Architecture::steinerParker, &Processor::steinerBiasValue },
        { Architecture::steinerParker, &Processor::steinerPoleSpreadValue },
        { Architecture::steinerParker, &Processor::steinerResonanceCurveValue },
        { Architecture::steinerParker, &Processor::steinerResonanceCompensationValue },
        { Architecture::vactrolLpg, &Processor::vactrolRiseValue },
        { Architecture::vactrolLpg, &Processor::vactrolFallValue },
        { Architecture::vactrolLpg, &Processor::vactrolMemoryValue },
        { Architecture::vactrolLpg, &Processor::vactrolLevelCouplingValue },
        { Architecture::vactrolLpg, &Processor::vactrolWarmthValue },
        { Architecture::vactrolLpg, &Processor::vactrolBleedValue },
        { Architecture::korg35, &Processor::korg35ChipDriveValue },
        { Architecture::korg35, &Processor::korg35FeedbackClipValue },
        { Architecture::korg35, &Processor::korg35BiasValue },
        { Architecture::korg35, &Processor::korg35FeedbackToneValue },
        { Architecture::korg35, &Processor::korg35BassLossValue },
        { Architecture::korg35, &Processor::korg35ResonanceCompensationValue },
        { Architecture::spectralBank, &Processor::spectralSpanValue },
        { Architecture::spectralBank, &Processor::spectralDepthValue },
        { Architecture::spectralBank, &Processor::spectralBandsValue },
        { Architecture::spectralBank, &Processor::spectralWidthValue },
        { Architecture::spectralBank, &Processor::spectralPatternValue },
        { Architecture::spectralBank, &Processor::spectralShiftValue },
        { Architecture::spectralBank, &Processor::spectralContrastValue },
        { Architecture::spectralBank, &Processor::spectralTiltValue },
    };
    static constexpr std::pair<Architecture, FrequencyMember> frequencyControls[] {
        { Architecture::comb, &Processor::combFrequencyValue },
        { Architecture::phaser, &Processor::phaserFrequencyValue },
        { Architecture::modal, &Processor::modalFrequencyValue },
        { Architecture::spectralBank, &Processor::spectralCentreValue },
    };

    std::array<LinearSmoother*, filterEngineCount *
        (std::size(sharedControls) + std::size(designerControls))> movingControls;
    std::array<MultiplicativeSmoother*, filterEngineCount *
        std::size(frequencyControls)> movingFrequencies;
    size_t numMovingControls = 0;
    size_t numMovingFrequencies = 0;
    const auto collect = [sampleCount](auto& ramp, bool active,
                                        auto& moving, size_t& count)
    {
        if (! ramp.isSmoothing())
            return;
        if (active)
            moving[count++] = &ramp;
        else
            ramp.skip(sampleCount);
    };
    // A stable engine prepares one set of coefficients for the whole block.
    // During a ramp, prepare them after the smoothers advance and before
    // either channel runs. The outgoing engine also stays current in a fade.
    constexpr auto korgIndex = static_cast<size_t>(Architecture::korg35);
    constexpr auto diodeIndex = static_cast<size_t>(Architecture::diodeLadder);
    const auto updateCoefficients = [
        this, &architectureActive, korgIndex, diodeIndex](size_t engine)
    {
        if (architectureActive[engine][korgIndex])
            updateKorg35Coefficients(engine);
        if (architectureActive[engine][diodeIndex])
            updateDiodeLadderCoefficients(engine);
    };
    std::array<size_t, filterEngineCount> enginesWithMovingCoefficients;
    size_t numMovingEngines = 0;
    for (size_t engine = 0; engine < engineActive.size(); ++engine)
    {
        const auto previousRampCount = numMovingControls + numMovingFrequencies;
        for (const auto member : sharedControls)
            collect((this->*member)[engine], engineActive[engine],
                    movingControls, numMovingControls);
        for (const auto& [id, member] : designerControls)
            collect((this->*member)[engine],
                    architectureActive[engine][static_cast<size_t>(id)],
                    movingControls, numMovingControls);
        for (const auto& [id, member] : frequencyControls)
            collect((this->*member)[engine],
                    architectureActive[engine][static_cast<size_t>(id)],
                    movingFrequencies, numMovingFrequencies);

        if (architectureActive[engine][korgIndex]
            || architectureActive[engine][diodeIndex])
        {
            if (numMovingControls + numMovingFrequencies != previousRampCount)
                enginesWithMovingCoefficients[numMovingEngines++] = engine;
            else
                updateCoefficients(engine);
        }
    }

    auto* left = mainOutput.getWritePointer(0);
    auto* right = activeChannels > 1 ? mainOutput.getWritePointer(1) : nullptr;
    for (int sample = 0; sample < sampleCount; ++sample)
    {
        const float dryL = left[sample];
        const float dryR = right != nullptr ? right[sample] : dryL;
        float gateTarget = 1.0f;
        if (gateEnabled)
        {
            gateActiveStep = -1;
            const double rawPhase=gateClock.phase+static_cast<double>(sample)*gateClock.increment;
            const double gatePhase=gateClock.stepped?juce::jlimit(gateClock.stepBase,gateClock.stepBase+0.999999,rawPhase):rawPhase;
            if(gateClock.enabled && gateClock.running && sample>=gateClock.from && sample<gateClock.until
                && (!gateClock.once || dusk::sequencer::oncePhaseActive(gatePhase,gateClock.length)))
            {
                const auto position=dusk::sequencer::positionForPhase(gatePhase,
                    gateClock.last-gateClock.first+1,gateClock.direction);
                gateActiveStep = gateClock.first + position.current;
                gateTarget = dusk::sequencer::gateStepTarget(
                    gateSteps[static_cast<size_t>(gateActiveStep)],
                    position.fraction, shortLength, longLength);
            }
        }
        const auto gateGains = gateProcessing
            ? sequencerGateEnvelopes.advance(gateMode, gateTarget, gateAttack, gateRelease)
            : std::array<float, 3> { 1.0f, 1.0f, 1.0f };

        float effectInputL = dryL * gateGains[0];
        float effectInputR = dryR * gateGains[0];
        for (size_t i = 0; i < numMovingControls; ++i)
            movingControls[i]->getNextValue();
        for (size_t i = 0; i < numMovingFrequencies; ++i)
            movingFrequencies[i]->getNextValue();
        for (size_t i = 0; i < numMovingEngines; ++i)
            updateCoefficients(enginesWithMovingCoefficients[i]);

        const auto processEngine = [this, &placement](
            float input, int engine, int channel)
        {
            const auto index = static_cast<size_t>(engine);
            const float enabled = filterEnabledValue[index].getCurrentValue();
            if (enabled <= 1.0e-6f)
                return input;
            const auto distort = [this, engine, channel, index](float value)
            {
                return processSelectedDistortion(
                    value, driveValue[index].getCurrentValue(), engine, channel,
                    currentDistortionType[index], previousDistortionType[index],
                    distortionTypeCrossfade[index].getCurrentValue(),
                    externalDistortionStateBank);
            };

            float output = placement[index] == 0 ? distort(input) : input;
            output = processFilterArchitecture(
                output, engine, channel, placement[index] == 1);
            if (placement[index] == 2)
                output = distort(output);
            return input + (output - input) * enabled;
        };
        const auto routeSample = [routing, &processEngine](
            float input, int channel)
        {
            if (routing == 0)
                return processEngine(input, 0, channel);
            if (routing == 1)
                return processEngine(input, 1, channel);
            if (routing == 3)
                return 0.5f * (processEngine(input, 0, channel)
                             + processEngine(input, 1, channel));
            if (routing == 4)
                return processEngine(
                    processEngine(input, 1, channel), 0, channel);
            return processEngine(
                processEngine(input, 0, channel), 1, channel);
        };
        float wetL = routeSample(effectInputL, 0);
        float wetR = routeSample(effectInputR, 1);
        wetL *= gateGains[1];
        wetR *= gateGains[1];
        const float mix = mixValue.getNextValue();
        const float gain = outputGainValue.getNextValue();
        float processedL = gain * (dryL * (1.0f - mix) + wetL * mix);
        float processedR = gain * (dryR * (1.0f - mix) + wetR * mix);
        processedL *= gateGains[2];
        processedR *= gateGains[2];
        const float bypass = bypassValue.getNextValue();
        left[sample] = sanitiseSample(
            processedL + (dryL - processedL) * bypass, 64.0f);
        if (right != nullptr)
            right[sample] = sanitiseSample(
                processedR + (dryR - processedR) * bypass, 64.0f);
    }
    // Publish one coherent display snapshot after the final audio sample.
    std::uint32_t displaySnapshot = static_cast<std::uint32_t>(gateActiveStep + 1) << 18;
    for (int bank = 0; bank < bankCount; ++bank)
        displaySnapshot |= static_cast<std::uint32_t>(displaySteps[static_cast<size_t>(bank)] + 1) << (6 * bank);
    sequencerDisplaySteps.store(displaySnapshot, std::memory_order_relaxed);
    for (int engine = 0; engine < filterEngineCount; ++engine)
    {
        const auto index = static_cast<size_t>(engine);
        if (! distortionTypeCrossfade[index].isSmoothing())
            previousDistortionType[index] = currentDistortionType[index];
        if (! combModeCrossfadeValue[index].isSmoothing())
            previousCombMode[index] = currentCombMode[index];
        if (! architectureCrossfadeValue[index].isSmoothing())
            previousArchitectureChoice[index]
                = currentArchitectureChoice[index];
    }
}

void DuskAudioProcessor::processBlockBypassed(
    juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    lastProcessBlockMs.store(
        juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
    lastCallbackWasBypassed.store(true, std::memory_order_relaxed);
    midiPhrases.reset(); envTriggerEdges.reset(); bankClocks = {};
    envEffective.store(false,std::memory_order_relaxed);
    sequencerDisplaySteps.store(0, std::memory_order_relaxed);
    captureMidiCC(midi);
    juce::AudioProcessor::processBlockBypassed(buffer, midi);
}

void DuskAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const juce::ScopedLock lock(midiStateLock);
    auto state = parameters.copyState();
    state.setProperty("schemaVersion", stateSchemaVersion, nullptr);
    state.setProperty("editorZoomPercent", getEditorZoomPercent(), nullptr);
    if (const int lowerPanel = getEditorLowerPanelState(); lowerPanel >= 0)
        state.setProperty("editorLowerPanelState", lowerPanel, nullptr);
    writeMidiMappingsToState(state);
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destination);
}

void DuskAudioProcessor::setStateInformation(const void* data, int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || ! xml->hasTagName("DuskParameters"))
        return;
    auto state = juce::ValueTree::fromXml(*xml);
    double savedBlend = 0.0;
    const bool hasBlend = state.hasProperty("themePercent");
    if (hasBlend && (!dca::presetState::number(state.getProperty("themePercent"), savedBlend)
                     || savedBlend < 0.0 || savedBlend > 100.0)) return;
    const auto barText = state.getProperty("hideBar", juce::String()).toString();
    const bool hasBar = state.hasProperty("hideBar");
    if (hasBar && barText != "0" && barText != "1") return;
    const auto selectedTheme = state.getProperty("themeFilePath", juce::String()).toString();
    if (selectedTheme.length() > 2048) return;
    // Read optional UI metadata before completing the parameter schema.
    double lowerPanel = -1.0;
    const bool validLowerPanel = state.hasProperty("editorLowerPanelState")
        && dca::presetState::number(state.getProperty("editorLowerPanelState"), lowerPanel)
        && lowerPanel >= 0.0 && lowerPanel < 4 * dusk::sequencer::bankCount
        && std::floor(lowerPanel) == lowerPanel;
    state.removeProperty("editorLowerPanelState", nullptr);
    if (completeCompatibleState(state, true).failed())
        return;
    if (!validateSequencerTargetState(state)) return;
    const juce::ScopedLock lock(midiStateLock);
    if (selectedTheme.isNotEmpty())
    {
        duskTheme::Palette loaded;
        const juce::File file(selectedTheme);
        if (duskTheme::readTheme(file, loaded))
        {
            componentColours = loaded;
            associatedThemeFile = file;
        }
    }
    else associatedThemeFile = juce::File();
    if (hasBar) componentColours.hideBar = barText == "1";
    if (hasBlend) componentColours.themePercent = savedBlend;
    themeRevision.fetch_add(1, std::memory_order_relaxed);
    restoreMidiMappingsFromState(state);
    if (validLowerPanel) setEditorLowerPanelState(static_cast<int>(lowerPanel));
    setEditorZoomPercent(static_cast<int>(state.getProperty("editorZoomPercent", getEditorZoomPercent())));
    state.removeProperty("editorZoomPercent", nullptr);
    state.removeProperty("editorLowerPanelState", nullptr);
    if (componentColours.themePercent)
        state.setProperty("themePercent", *componentColours.themePercent, nullptr);
    state.setProperty("hideBar", componentColours.hideBar ? 1 : 0, nullptr);
    state.setProperty("themeFilePath", associatedThemeFile == juce::File()
        ? juce::String() : associatedThemeFile.getFullPathName(), nullptr);
    setSavedParameterState(state);
    parameters.replaceState(state);
    for (int bank = 0; bank < dusk::sequencer::bankCount; ++bank)
    {
        selectedWaveforms[static_cast<size_t>(bank)] = juce::jlimit(-1, 13, static_cast<int>(state.getProperty("waveform" + juce::String(bank + 1), 4)));
        selectedUserSequences[static_cast<size_t>(bank)] = juce::File();
    }
    pendingProcessingReset.store(true, std::memory_order_release);
}

juce::AudioProcessorEditor* DuskAudioProcessor::createEditor()
{
    return new DuskAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DuskAudioProcessor();
}
