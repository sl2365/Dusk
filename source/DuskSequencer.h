#pragma once

#include <JuceHeader.h>
#include "SequencerTargetOwnership.h"
#include "DuskArchitectures.h"
#include "DuskFilterTypes.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace dusk::sequencer
{
constexpr int bankCount = 3;
constexpr int stepCount = 32;
// Gate parameters are deliberately shared; all other sequence IDs are bank-local.
inline juce::String bankId(const juce::String& id, int bank)
{
    return bank == 0 || id.startsWith("sequencerGate") ? id : id + "_b" + juce::String(bank + 1);
}
inline int bankForId(const juce::String& id)
{
    return id.endsWith("_b2") ? 1 : id.endsWith("_b3") ? 2 : 0;
}
inline juce::String baseId(const juce::String& id)
{
    return bankForId(id) == 0 ? id : id.dropLastCharacters(3);
}

constexpr int targetSlotCount = 16;
constexpr int rateChoiceCount = 14;

enum class Direction
{
    loop = 0,
    bounce,
    reverse,
    played,
    random,
    once
};

enum class GateStepMode
{
    off = 0,
    shortStep,
    longStep,
    rest
};

enum class Waveform
{
    saw = 0,
    sawDouble,
    sawDown,
    sawDownDouble,
    sine,
    sineDouble,
    triangle,
    triangleDouble,
    pulse25,
    pulse25Double,
    square,
    squareDouble,
    pulse75,
    pulse75Double
};

enum class TargetResponse { automatic, continuous, mirrored };

struct TargetInfo
{
    const char* parameterId;
    const char* displayName;
    TargetResponse response = TargetResponse::automatic;
};

inline constexpr std::array<TargetInfo, 223> targets
{{
    { "mix", "Dry / Wet" },
    { "output", "Output" },
    { "filter1Drive", "F1 Drive" },
    { "filter2Drive", "F2 Drive" },
    { "filter1Cutoff", "F1 Cutoff" },
    { "filter1Resonance", "F1 Resonance" },
    { "filter2Cutoff", "F2 Cutoff" },
    { "filter2Resonance", "F2 Resonance" },
    { "sequencerAttack", "Seq Attack" },
    { "sequencerRelease", "Seq Release" },
    { "sequencerPeak", "Seq Depth" },
    { "sequencerMove", "Seq Offset" },
    { "sequencerStart", "Seq Start" },
    { "sequencerEnd", "Seq End" },
    { "sequencerGateShortLength", "Gate Short" },
    { "sequencerGateLongLength", "Gate Long" },
    { "filter1Slope", "F1 Slope" },
    { "filter2Slope", "F2 Slope" },
    { "filter1ResonanceShape", "F1 Res Shape" },
    { "filter2ResonanceShape", "F2 Res Shape" },
    { "filter1BassLoss", "F1 Bass Loss" },
    { "filter2BassLoss", "F2 Bass Loss" },
    { "filter1ResonanceLimit", "F1 Res Limit" },
    { "filter2ResonanceLimit", "F2 Res Limit" },
    { "filter1CoreSaturation", "F1 Core Sat" },
    { "filter2CoreSaturation", "F2 Core Sat" },
    { "filter1SaturationAsymmetry", "F1 Sat Asym" },
    { "filter2SaturationAsymmetry", "F2 Sat Asym" },
    { "filter1PoleSpread", "F1 Pole Spread" },
    { "filter2PoleSpread", "F2 Pole Spread" },
    { "filter1Feedback", "F1 Feedback" },
    { "filter2Feedback", "F2 Feedback" },
    { "filter1FeedbackLimit", "F1 FB Limit" },
    { "filter2FeedbackLimit", "F2 FB Limit" },
    { "filter1LadderStageSaturation", "F1 Stage Sat" },
    { "filter2LadderStageSaturation", "F2 Stage Sat" },
    { "filter1LadderResonanceCompensation", "F1 Res Comp" },
    { "filter2LadderResonanceCompensation", "F2 Res Comp" },
    { "filter1LadderFeedbackSaturation", "F1 FB Sat" },
    { "filter2LadderFeedbackSaturation", "F2 FB Sat" },
    { "filter1OtaCellDrive", "F1 OTA Drive" },
    { "filter2OtaCellDrive", "F2 OTA Drive" },
    { "filter1OtaFeedbackDamping", "F1 OTA Damping" },
    { "filter2OtaFeedbackDamping", "F2 OTA Damping" },
    { "filter1OtaResonanceCompensation", "F1 OTA Res Comp" },
    { "filter2OtaResonanceCompensation", "F2 OTA Res Comp" },
    { "filter1CombFrequency", "F1 Comb Frequency" },
    { "filter2CombFrequency", "F2 Comb Frequency" },
    { "filter1CombFeedback", "F1 Comb Feedback" },
    { "filter2CombFeedback", "F2 Comb Feedback" },
    { "filter1CombDamping", "F1 Comb Damping" },
    { "filter2CombDamping", "F2 Comb Damping" },
    { "filter1CombFineTune", "F1 Comb Fine Tune" },
    { "filter2CombFineTune", "F2 Comb Fine Tune" },
    { "filter1CombPolarity", "F1 Comb Polarity" },
    { "filter2CombPolarity", "F2 Comb Polarity" },
    { "filter1CombStereoSpread", "F1 Comb Stereo" },
    { "filter2CombStereoSpread", "F2 Comb Stereo" },
    { "filter1CombDispersion", "F1 Comb Dispersion" },
    { "filter2CombDispersion", "F2 Comb Dispersion" },
    { "filter1CombLoopSaturation", "F1 Comb Loop Sat" },
    { "filter2CombLoopSaturation", "F2 Comb Loop Sat" },
    { "filter1CombFeedbackLimit", "F1 Comb FB Limit" },
    { "filter2CombFeedbackLimit", "F2 Comb FB Limit" },
    { "filter1FormantVowel", "F1 Formant Vowel" },
    { "filter2FormantVowel", "F2 Formant Vowel" },
    { "filter1FormantShift", "F1 Formant Shift" },
    { "filter2FormantShift", "F2 Formant Shift" },
    { "filter1FormantFocus", "F1 Formant Focus" },
    { "filter2FormantFocus", "F2 Formant Focus" },
    { "filter1FormantOneLevel", "F1 Formant 1 Level" },
    { "filter2FormantOneLevel", "F2 Formant 1 Level" },
    { "filter1FormantTwoLevel", "F1 Formant 2 Level" },
    { "filter2FormantTwoLevel", "F2 Formant 2 Level" },
    { "filter1FormantThreeLevel", "F1 Formant 3 Level" },
    { "filter2FormantThreeLevel", "F2 Formant 3 Level" },
    { "filter1FormantBandwidth", "F1 Formant Width" },
    { "filter2FormantBandwidth", "F2 Formant Width" },
    { "filter1FormantSpread", "F1 Formant Spread" },
    { "filter2FormantSpread", "F2 Formant Spread" },
    { "filter1FormantTilt", "F1 Formant Tilt" },
    { "filter2FormantTilt", "F2 Formant Tilt" },
    { "filter1PhaserFrequency", "F1 Phaser Frequency" },
    { "filter2PhaserFrequency", "F2 Phaser Frequency" },
    { "filter1PhaserFeedback", "F1 Phaser Feedback" },
    { "filter2PhaserFeedback", "F2 Phaser Feedback" },
    { "filter1PhaserDepth", "F1 Phaser Depth" },
    { "filter2PhaserDepth", "F2 Phaser Depth" },
    { "filter1PhaserStages", "F1 Phaser Stages" },
    { "filter2PhaserStages", "F2 Phaser Stages" },
    { "filter1PhaserSpread", "F1 Phaser Spread" },
    { "filter2PhaserSpread", "F2 Phaser Spread" },
    { "filter1PhaserSkew", "F1 Phaser Skew" },
    { "filter2PhaserSkew", "F2 Phaser Skew" },
    { "filter1PhaserDamping", "F1 Phaser Damping" },
    { "filter2PhaserDamping", "F2 Phaser Damping" },
    { "filter1PhaserStageSaturation", "F1 Phaser Stage Sat" },
    { "filter2PhaserStageSaturation", "F2 Phaser Stage Sat" },
    { "filter1PhaserStereo", "F1 Phaser Stereo" },
    { "filter2PhaserStereo", "F2 Phaser Stereo" },
    { "filter1ModalFrequency", "F1 Modal Frequency" },
    { "filter2ModalFrequency", "F2 Modal Frequency" },
    { "filter1ModalDecay", "F1 Modal Decay" },
    { "filter2ModalDecay", "F2 Modal Decay" },
    { "filter1ModalBody", "F1 Modal Body" },
    { "filter2ModalBody", "F2 Modal Body" },
    { "filter1ModalModes", "F1 Modal Modes" },
    { "filter2ModalModes", "F2 Modal Modes" },
    { "filter1ModalRatio", "F1 Modal Ratio" },
    { "filter2ModalRatio", "F2 Modal Ratio" },
    { "filter1ModalInharmonicity", "F1 Modal Inharmonicity" },
    { "filter2ModalInharmonicity", "F2 Modal Inharmonicity" },
    { "filter1ModalDecayTilt", "F1 Modal Decay Tilt" },
    { "filter2ModalDecayTilt", "F2 Modal Decay Tilt" },
    { "filter1ModalDamping", "F1 Modal Damping" },
    { "filter2ModalDamping", "F2 Modal Damping" },
    { "filter1ModalExcitation", "F1 Modal Excitation" },
    { "filter2ModalExcitation", "F2 Modal Excitation" },
    { "filter1SallenKeyQCurve", "F1 SK Q Curve" },
    { "filter2SallenKeyQCurve", "F2 SK Q Curve" },
    { "filter1SallenKeyCellGain", "F1 SK Cell Gain" },
    { "filter2SallenKeyCellGain", "F2 SK Cell Gain" },
    { "filter1SallenKeyStageCoupling", "F1 SK Stage Coupling" },
    { "filter2SallenKeyStageCoupling", "F2 SK Stage Coupling" },
    { "filter1SallenKeyComponentVariation", "F1 SK Component Var" },
    { "filter2SallenKeyComponentVariation", "F2 SK Component Var" },
    { "filter1SallenKeyOpAmpSaturation", "F1 SK Op Sat" },
    { "filter2SallenKeyOpAmpSaturation", "F2 SK Op Sat" },
    { "filter1SallenKeyHighFrequencyDamping", "F1 SK HF Damping" },
    { "filter2SallenKeyHighFrequencyDamping", "F2 SK HF Damping" },
    { "filter1DiodeLadderSaturation", "F1 Diode Saturation" },
    { "filter2DiodeLadderSaturation", "F2 Diode Saturation" },
    { "filter1DiodeLadderFeedbackClip", "F1 Diode FB Clip" },
    { "filter2DiodeLadderFeedbackClip", "F2 Diode FB Clip" },
    { "filter1DiodeLadderBias", "F1 Diode Bias" },
    { "filter2DiodeLadderBias", "F2 Diode Bias" },
    { "filter1DiodeLadderStageTilt", "F1 Diode Stage Tilt" },
    { "filter2DiodeLadderStageTilt", "F2 Diode Stage Tilt" },
    { "filter1DiodeLadderResonanceLoss", "F1 Diode Res Loss" },
    { "filter2DiodeLadderResonanceLoss", "F2 Diode Res Loss" },
    { "filter1DiodeLadderResonanceCompensation", "F1 Diode Res Comp" },
    { "filter2DiodeLadderResonanceCompensation", "F2 Diode Res Comp" },
    { "filter1Gain", "F1 Filter Gain" },
    { "filter2Gain", "F2 Filter Gain" },
    { "filter1SteinerDiodeDrive", "F1 Steiner Diode Drive" },
    { "filter2SteinerDiodeDrive", "F2 Steiner Diode Drive" },
    { "filter1SteinerFeedbackClip", "F1 Steiner FB Clip" },
    { "filter2SteinerFeedbackClip", "F2 Steiner FB Clip" },
    { "filter1SteinerBias", "F1 Steiner Bias" },
    { "filter2SteinerBias", "F2 Steiner Bias" },
    { "filter1SteinerPoleSpread", "F1 Steiner Pole Spread" },
    { "filter2SteinerPoleSpread", "F2 Steiner Pole Spread" },
    { "filter1SteinerResonanceCurve", "F1 Steiner Res Curve" },
    { "filter2SteinerResonanceCurve", "F2 Steiner Res Curve" },
    { "filter1SteinerResonanceCompensation", "F1 Steiner Res Comp" },
    { "filter2SteinerResonanceCompensation", "F2 Steiner Res Comp" },
    { "filter1VactrolRise", "F1 Vactrol Rise" },
    { "filter2VactrolRise", "F2 Vactrol Rise" },
    { "filter1VactrolFall", "F1 Vactrol Fall" },
    { "filter2VactrolFall", "F2 Vactrol Fall" },
    { "filter1VactrolMemory", "F1 Vactrol Memory" },
    { "filter2VactrolMemory", "F2 Vactrol Memory" },
    { "filter1VactrolLevelCoupling", "F1 Vactrol LPG Level" },
    { "filter2VactrolLevelCoupling", "F2 Vactrol LPG Level" },
    { "filter1VactrolWarmth", "F1 Vactrol Warmth" },
    { "filter2VactrolWarmth", "F2 Vactrol Warmth" },
    { "filter1VactrolBleed", "F1 Vactrol Bleed" },
    { "filter2VactrolBleed", "F2 Vactrol Bleed" },
    { "filter1Korg35ChipDrive", "F1 K35 Chip Drive" },
    { "filter2Korg35ChipDrive", "F2 K35 Chip Drive" },
    { "filter1Korg35FeedbackClip", "F1 K35 FB Clip" },
    { "filter2Korg35FeedbackClip", "F2 K35 FB Clip" },
    { "filter1Korg35Bias", "F1 K35 Bias" },
    { "filter2Korg35Bias", "F2 K35 Bias" },
    { "filter1Korg35FeedbackTone", "F1 K35 FB Tone" },
    { "filter2Korg35FeedbackTone", "F2 K35 FB Tone" },
    { "filter1Korg35BassLoss", "F1 K35 Bass Loss" },
    { "filter2Korg35BassLoss", "F2 K35 Bass Loss" },
    { "filter1Korg35ResonanceCompensation", "F1 K35 Res Comp" },
    { "filter2Korg35ResonanceCompensation", "F2 K35 Res Comp" },
    { "filter1SpectralCentre", "F1 Spectral Centre" },
    { "filter2SpectralCentre", "F2 Spectral Centre" },
    { "filter1SpectralSpan", "F1 Spectral Span" },
    { "filter2SpectralSpan", "F2 Spectral Span" },
    { "filter1SpectralDepth", "F1 Spectral Depth" },
    { "filter2SpectralDepth", "F2 Spectral Depth" },
    { "filter1SpectralBands", "F1 Spectral Bands" },
    { "filter2SpectralBands", "F2 Spectral Bands" },
    { "filter1SpectralWidth", "F1 Spectral Width" },
    { "filter2SpectralWidth", "F2 Spectral Width" },
    { "filter1SpectralPattern", "F1 Spectral Pattern" },
    { "filter2SpectralPattern", "F2 Spectral Pattern" },
    { "filter1SpectralShift", "F1 Spectral Shift" },
    { "filter2SpectralShift", "F2 Spectral Shift" },
    { "filter1SpectralContrast", "F1 Spectral Contrast" },
    { "filter2SpectralContrast", "F2 Spectral Contrast" },
    { "filter1SpectralTilt", "F1 Spectral Tilt" },
    { "filter2SpectralTilt", "F2 Spectral Tilt" },
    { "sequencerAttack_b2", "S2 Att" },
    { "sequencerRelease_b2", "S2 Rel" },
    { "sequencerPeak_b2", "S2 Depth" },
    { "sequencerMove_b2", "S2 Offset" },
    { "sequencerStart_b2", "S2 Start" },
    { "sequencerEnd_b2", "S2 End" },
    { "sequencerAttack_b3", "S3 Att" },
    { "sequencerRelease_b3", "S3 Rel" },
    { "sequencerPeak_b3", "S3 Depth" },
    { "sequencerMove_b3", "S3 Offset" },
    { "sequencerStart_b3", "S3 Start" },
    { "sequencerEnd_b3", "S3 End" },
    { "sequencerGateAttack", "Gate Att" },
    { "sequencerGateRelease", "Gate Rel" },
    { "filter1Enabled", "F1 Power" },
    { "filter2Enabled", "F2 Power" },
    { "bypass", "Bypass" },
    { "envSensitivity", "ENV Sens" },
    { "envAttack", "ENV Attack" },
    { "envRelease", "ENV Release" },
    { "envHP", "ENV HP" },
    { "envLP", "ENV LP" },
    { "envDepth", "ENV Depth" },
    { "envEnabled", "ENV Power" },
    { "envExternal", "ENV Source" }
}};

inline constexpr int mixTargetChoice = 1;
inline constexpr int outputTargetChoice = 2;
inline constexpr int filter1DriveTargetChoice = 3;
inline constexpr int filter2DriveTargetChoice = 4;
inline constexpr int filter1CutoffTargetChoice = 5;
inline constexpr int filter1ResonanceTargetChoice = 6;
inline constexpr int filter2CutoffTargetChoice = 7;
inline constexpr int filter2ResonanceTargetChoice = 8;
inline constexpr int sequencerAttackTargetChoice = 9;
inline constexpr int sequencerReleaseTargetChoice = 10;
inline constexpr int sequencerDepthTargetChoice = 11;
inline constexpr int sequencerOffsetTargetChoice = 12;
inline constexpr int sequencerStartTargetChoice = 13;
inline constexpr int sequencerEndTargetChoice = 14;
inline constexpr int sequencerGateShortTargetChoice = 15;
inline constexpr int sequencerGateLongTargetChoice = 16;
inline constexpr int filter1SlopeTargetChoice = 17;
inline constexpr int filter2SlopeTargetChoice = 18;
inline constexpr int filter1ResonanceShapeTargetChoice = 19;
inline constexpr int filter2ResonanceShapeTargetChoice = 20;
inline constexpr int filter1BassLossTargetChoice = 21;
inline constexpr int filter2BassLossTargetChoice = 22;
inline constexpr int filter1ResonanceLimitTargetChoice = 23;
inline constexpr int filter2ResonanceLimitTargetChoice = 24;
inline constexpr int filter1CoreSaturationTargetChoice = 25;
inline constexpr int filter2CoreSaturationTargetChoice = 26;
inline constexpr int filter1SaturationAsymmetryTargetChoice = 27;
inline constexpr int filter2SaturationAsymmetryTargetChoice = 28;
inline constexpr int filter1PoleSpreadTargetChoice = 29;
inline constexpr int filter2PoleSpreadTargetChoice = 30;
inline constexpr int filter1FeedbackTargetChoice = 31;
inline constexpr int filter2FeedbackTargetChoice = 32;
inline constexpr int filter1FeedbackLimitTargetChoice = 33;
inline constexpr int filter2FeedbackLimitTargetChoice = 34;
inline constexpr int filter1LadderStageSaturationTargetChoice = 35;
inline constexpr int filter2LadderStageSaturationTargetChoice = 36;
inline constexpr int filter1LadderResonanceCompensationTargetChoice = 37;
inline constexpr int filter2LadderResonanceCompensationTargetChoice = 38;
inline constexpr int filter1LadderFeedbackSaturationTargetChoice = 39;
inline constexpr int filter2LadderFeedbackSaturationTargetChoice = 40;
inline constexpr int filter1OtaCellDriveTargetChoice = 41;
inline constexpr int filter2OtaCellDriveTargetChoice = 42;
inline constexpr int filter1OtaFeedbackDampingTargetChoice = 43;
inline constexpr int filter2OtaFeedbackDampingTargetChoice = 44;
inline constexpr int filter1OtaResonanceCompensationTargetChoice = 45;
inline constexpr int filter2OtaResonanceCompensationTargetChoice = 46;
inline constexpr int filter1CombFrequencyTargetChoice = 47;
inline constexpr int filter2CombFrequencyTargetChoice = 48;
inline constexpr int filter1CombFeedbackTargetChoice = 49;
inline constexpr int filter2CombFeedbackTargetChoice = 50;
inline constexpr int filter1CombDampingTargetChoice = 51;
inline constexpr int filter2CombDampingTargetChoice = 52;
inline constexpr int filter1CombFineTuneTargetChoice = 53;
inline constexpr int filter2CombFineTuneTargetChoice = 54;
inline constexpr int filter1CombPolarityTargetChoice = 55;
inline constexpr int filter2CombPolarityTargetChoice = 56;
inline constexpr int filter1CombStereoSpreadTargetChoice = 57;
inline constexpr int filter2CombStereoSpreadTargetChoice = 58;
inline constexpr int filter1CombDispersionTargetChoice = 59;
inline constexpr int filter2CombDispersionTargetChoice = 60;
inline constexpr int filter1CombLoopSaturationTargetChoice = 61;
inline constexpr int filter2CombLoopSaturationTargetChoice = 62;
inline constexpr int filter1CombFeedbackLimitTargetChoice = 63;
inline constexpr int filter2CombFeedbackLimitTargetChoice = 64;
inline constexpr int filter1FormantVowelTargetChoice = 65;
inline constexpr int filter2FormantVowelTargetChoice = 66;
inline constexpr int filter1FormantShiftTargetChoice = 67;
inline constexpr int filter2FormantShiftTargetChoice = 68;
inline constexpr int filter1FormantFocusTargetChoice = 69;
inline constexpr int filter2FormantFocusTargetChoice = 70;
inline constexpr int filter1FormantOneLevelTargetChoice = 71;
inline constexpr int filter2FormantOneLevelTargetChoice = 72;
inline constexpr int filter1FormantTwoLevelTargetChoice = 73;
inline constexpr int filter2FormantTwoLevelTargetChoice = 74;
inline constexpr int filter1FormantThreeLevelTargetChoice = 75;
inline constexpr int filter2FormantThreeLevelTargetChoice = 76;
inline constexpr int filter1FormantBandwidthTargetChoice = 77;
inline constexpr int filter2FormantBandwidthTargetChoice = 78;
inline constexpr int filter1FormantSpreadTargetChoice = 79;
inline constexpr int filter2FormantSpreadTargetChoice = 80;
inline constexpr int filter1FormantTiltTargetChoice = 81;
inline constexpr int filter2FormantTiltTargetChoice = 82;
inline constexpr int filter1PhaserFrequencyTargetChoice = 83;
inline constexpr int filter2PhaserFrequencyTargetChoice = 84;
inline constexpr int filter1PhaserFeedbackTargetChoice = 85;
inline constexpr int filter2PhaserFeedbackTargetChoice = 86;
inline constexpr int filter1PhaserDepthTargetChoice = 87;
inline constexpr int filter2PhaserDepthTargetChoice = 88;
inline constexpr int filter1PhaserStagesTargetChoice = 89;
inline constexpr int filter2PhaserStagesTargetChoice = 90;
inline constexpr int filter1PhaserSpreadTargetChoice = 91;
inline constexpr int filter2PhaserSpreadTargetChoice = 92;
inline constexpr int filter1PhaserSkewTargetChoice = 93;
inline constexpr int filter2PhaserSkewTargetChoice = 94;
inline constexpr int filter1PhaserDampingTargetChoice = 95;
inline constexpr int filter2PhaserDampingTargetChoice = 96;
inline constexpr int filter1PhaserStageSaturationTargetChoice = 97;
inline constexpr int filter2PhaserStageSaturationTargetChoice = 98;
inline constexpr int filter1PhaserStereoTargetChoice = 99;
inline constexpr int filter2PhaserStereoTargetChoice = 100;
inline constexpr int filter1ModalFrequencyTargetChoice = 101;
inline constexpr int filter2ModalFrequencyTargetChoice = 102;
inline constexpr int filter1ModalDecayTargetChoice = 103;
inline constexpr int filter2ModalDecayTargetChoice = 104;
inline constexpr int filter1ModalBodyTargetChoice = 105;
inline constexpr int filter2ModalBodyTargetChoice = 106;
inline constexpr int filter1ModalModesTargetChoice = 107;
inline constexpr int filter2ModalModesTargetChoice = 108;
inline constexpr int filter1ModalRatioTargetChoice = 109;
inline constexpr int filter2ModalRatioTargetChoice = 110;
inline constexpr int filter1ModalInharmonicityTargetChoice = 111;
inline constexpr int filter2ModalInharmonicityTargetChoice = 112;
inline constexpr int filter1ModalDecayTiltTargetChoice = 113;
inline constexpr int filter2ModalDecayTiltTargetChoice = 114;
inline constexpr int filter1ModalDampingTargetChoice = 115;
inline constexpr int filter2ModalDampingTargetChoice = 116;
inline constexpr int filter1ModalExcitationTargetChoice = 117;
inline constexpr int filter2ModalExcitationTargetChoice = 118;
inline constexpr int filter1SallenKeyQCurveTargetChoice = 119;
inline constexpr int filter2SallenKeyQCurveTargetChoice = 120;
inline constexpr int filter1SallenKeyCellGainTargetChoice = 121;
inline constexpr int filter2SallenKeyCellGainTargetChoice = 122;
inline constexpr int filter1SallenKeyStageCouplingTargetChoice = 123;
inline constexpr int filter2SallenKeyStageCouplingTargetChoice = 124;
inline constexpr int filter1SallenKeyComponentVariationTargetChoice = 125;
inline constexpr int filter2SallenKeyComponentVariationTargetChoice = 126;
inline constexpr int filter1SallenKeyOpAmpSaturationTargetChoice = 127;
inline constexpr int filter2SallenKeyOpAmpSaturationTargetChoice = 128;
inline constexpr int filter1SallenKeyHighFrequencyDampingTargetChoice = 129;
inline constexpr int filter2SallenKeyHighFrequencyDampingTargetChoice = 130;
inline constexpr int filter1DiodeLadderSaturationTargetChoice = 131;
inline constexpr int filter2DiodeLadderSaturationTargetChoice = 132;
inline constexpr int filter1DiodeLadderFeedbackClipTargetChoice = 133;
inline constexpr int filter2DiodeLadderFeedbackClipTargetChoice = 134;
inline constexpr int filter1DiodeLadderBiasTargetChoice = 135;
inline constexpr int filter2DiodeLadderBiasTargetChoice = 136;
inline constexpr int filter1DiodeLadderStageTiltTargetChoice = 137;
inline constexpr int filter2DiodeLadderStageTiltTargetChoice = 138;
inline constexpr int filter1DiodeLadderResonanceLossTargetChoice = 139;
inline constexpr int filter2DiodeLadderResonanceLossTargetChoice = 140;
inline constexpr int filter1DiodeLadderResonanceCompensationTargetChoice = 141;
inline constexpr int filter2DiodeLadderResonanceCompensationTargetChoice = 142;
inline constexpr int filter1GainTargetChoice = 143;
inline constexpr int filter2GainTargetChoice = 144;
inline constexpr int filter1SteinerDiodeDriveTargetChoice = 145;
inline constexpr int filter2SteinerDiodeDriveTargetChoice = 146;
inline constexpr int filter1SteinerFeedbackClipTargetChoice = 147;
inline constexpr int filter2SteinerFeedbackClipTargetChoice = 148;
inline constexpr int filter1SteinerBiasTargetChoice = 149;
inline constexpr int filter2SteinerBiasTargetChoice = 150;
inline constexpr int filter1SteinerPoleSpreadTargetChoice = 151;
inline constexpr int filter2SteinerPoleSpreadTargetChoice = 152;
inline constexpr int filter1SteinerResonanceCurveTargetChoice = 153;
inline constexpr int filter2SteinerResonanceCurveTargetChoice = 154;
inline constexpr int filter1SteinerResonanceCompensationTargetChoice = 155;
inline constexpr int filter2SteinerResonanceCompensationTargetChoice = 156;
inline constexpr int filter1VactrolRiseTargetChoice = 157;
inline constexpr int filter2VactrolRiseTargetChoice = 158;
inline constexpr int filter1VactrolFallTargetChoice = 159;
inline constexpr int filter2VactrolFallTargetChoice = 160;
inline constexpr int filter1VactrolMemoryTargetChoice = 161;
inline constexpr int filter2VactrolMemoryTargetChoice = 162;
inline constexpr int filter1VactrolLevelCouplingTargetChoice = 163;
inline constexpr int filter2VactrolLevelCouplingTargetChoice = 164;
inline constexpr int filter1VactrolWarmthTargetChoice = 165;
inline constexpr int filter2VactrolWarmthTargetChoice = 166;
inline constexpr int filter1VactrolBleedTargetChoice = 167;
inline constexpr int filter2VactrolBleedTargetChoice = 168;
inline constexpr int filter1Korg35ChipDriveTargetChoice = 169;
inline constexpr int filter2Korg35ChipDriveTargetChoice = 170;
inline constexpr int filter1Korg35FeedbackClipTargetChoice = 171;
inline constexpr int filter2Korg35FeedbackClipTargetChoice = 172;
inline constexpr int filter1Korg35BiasTargetChoice = 173;
inline constexpr int filter2Korg35BiasTargetChoice = 174;
inline constexpr int filter1Korg35FeedbackToneTargetChoice = 175;
inline constexpr int filter2Korg35FeedbackToneTargetChoice = 176;
inline constexpr int filter1Korg35BassLossTargetChoice = 177;
inline constexpr int filter2Korg35BassLossTargetChoice = 178;
inline constexpr int filter1Korg35ResonanceCompensationTargetChoice = 179;
inline constexpr int filter2Korg35ResonanceCompensationTargetChoice = 180;
inline constexpr int filter1SpectralCentreTargetChoice = 181;
inline constexpr int filter2SpectralCentreTargetChoice = 182;
inline constexpr int filter1SpectralSpanTargetChoice = 183;
inline constexpr int filter2SpectralSpanTargetChoice = 184;
inline constexpr int filter1SpectralDepthTargetChoice = 185;
inline constexpr int filter2SpectralDepthTargetChoice = 186;
inline constexpr int filter1SpectralBandsTargetChoice = 187;
inline constexpr int filter2SpectralBandsTargetChoice = 188;
inline constexpr int filter1SpectralWidthTargetChoice = 189;
inline constexpr int filter2SpectralWidthTargetChoice = 190;
inline constexpr int filter1SpectralPatternTargetChoice = 191;
inline constexpr int filter2SpectralPatternTargetChoice = 192;
inline constexpr int filter1SpectralShiftTargetChoice = 193;
inline constexpr int filter2SpectralShiftTargetChoice = 194;
inline constexpr int filter1SpectralContrastTargetChoice = 195;
inline constexpr int filter2SpectralContrastTargetChoice = 196;
inline constexpr int filter1SpectralTiltTargetChoice = 197;
inline constexpr int filter2SpectralTiltTargetChoice = 198;

inline constexpr int sequencerGateAttackTargetChoice = 211;
inline constexpr int sequencerGateReleaseTargetChoice = 212;
inline constexpr int filter1EnabledTargetChoice = 213;
inline constexpr int filter2EnabledTargetChoice = 214;
inline constexpr int bypassTargetChoice = 215;
inline constexpr int envSensitivityTargetChoice = 216;
inline constexpr int envAttackTargetChoice = 217;
inline constexpr int envReleaseTargetChoice = 218;
inline constexpr int envHPTargetChoice = 219;
inline constexpr int envLPTargetChoice = 220;
inline constexpr int envDepthTargetChoice = 221;
inline constexpr int envEnabledTargetChoice = 222;
inline constexpr int envExternalTargetChoice = 223;
inline constexpr int envBank = 3; // UI only; never a sequencer clock.
inline constexpr bool isEnvelopeDestination(int choice) noexcept
{
    return (choice >= 1 && choice <= 8) || (choice >= 17 && choice <= 198)
        || (choice >= 213 && choice <= 215);
}
inline juce::String envTargetId(int slot) { return "envTarget" + juce::String(slot + 1); }
inline juce::String envTargetDepthId(int slot) { return envTargetId(slot) + "_depth"; }
inline juce::String envTargetEnabledId(int slot) { return envTargetId(slot) + "_enabled"; }
inline constexpr int bankControlChoice(int baseChoice, int bank) noexcept
{
    return bank == 0 ? baseChoice : 199 + (bank - 1) * 6 + baseChoice - sequencerAttackTargetChoice;
}

enum TargetPositionGroup : int
{
    noTargetPosition = 0,
    filter1Knob1Position,
    filter2Knob1Position,
    filter1Knob2Position,
    filter2Knob2Position,
    filter1Knob3Position,
    filter2Knob3Position,
    filter1Knob4Position,
    filter2Knob4Position,
    filter1DesignerKnob1Position,
    filter2DesignerKnob1Position,
    filter1DesignerKnob2Position,
    filter2DesignerKnob2Position,
    filter1DesignerKnob3Position,
    filter2DesignerKnob3Position,
    filter1DesignerKnob4Position,
    filter2DesignerKnob4Position,
    filter1DesignerKnob5Position,
    filter2DesignerKnob5Position,
    filter1DesignerKnob6Position,
    filter2DesignerKnob6Position,
    filter1DesignerKnob7Position,
    filter2DesignerKnob7Position,
    filter1DesignerKnob8Position,
    filter2DesignerKnob8Position,
    targetPositionGroupCount
};

inline constexpr int targetPositionGroup(int choice) noexcept
{
    switch (choice)
    {
        case filter1CutoffTargetChoice:
        case filter1CombFrequencyTargetChoice:
        case filter1FormantVowelTargetChoice:
        case filter1PhaserFrequencyTargetChoice:
        case filter1ModalFrequencyTargetChoice:
        case filter1SpectralCentreTargetChoice:
            return filter1Knob1Position;
        case filter2CutoffTargetChoice:
        case filter2CombFrequencyTargetChoice:
        case filter2FormantVowelTargetChoice:
        case filter2PhaserFrequencyTargetChoice:
        case filter2ModalFrequencyTargetChoice:
        case filter2SpectralCentreTargetChoice:
            return filter2Knob1Position;
        case filter1ResonanceTargetChoice:
        case filter1CombFeedbackTargetChoice:
        case filter1FormantShiftTargetChoice:
        case filter1PhaserFeedbackTargetChoice:
        case filter1ModalDecayTargetChoice:
        case filter1SpectralSpanTargetChoice:
            return filter1Knob2Position;
        case filter2ResonanceTargetChoice:
        case filter2CombFeedbackTargetChoice:
        case filter2FormantShiftTargetChoice:
        case filter2PhaserFeedbackTargetChoice:
        case filter2ModalDecayTargetChoice:
        case filter2SpectralSpanTargetChoice:
            return filter2Knob2Position;
        case filter1DriveTargetChoice:
            return filter1Knob3Position;
        case filter2DriveTargetChoice:
            return filter2Knob3Position;
        case filter1SlopeTargetChoice:
        case filter1GainTargetChoice:
        case filter1CombDampingTargetChoice:
        case filter1FormantFocusTargetChoice:
        case filter1PhaserDepthTargetChoice:
        case filter1ModalBodyTargetChoice:
        case filter1SpectralDepthTargetChoice:
            return filter1Knob4Position;
        case filter2SlopeTargetChoice:
        case filter2GainTargetChoice:
        case filter2CombDampingTargetChoice:
        case filter2FormantFocusTargetChoice:
        case filter2PhaserDepthTargetChoice:
        case filter2ModalBodyTargetChoice:
        case filter2SpectralDepthTargetChoice:
            return filter2Knob4Position;

        case filter1ResonanceShapeTargetChoice:
        case filter1LadderStageSaturationTargetChoice:
        case filter1OtaCellDriveTargetChoice:
        case filter1CombFineTuneTargetChoice:
        case filter1FormantOneLevelTargetChoice:
        case filter1PhaserStagesTargetChoice:
        case filter1ModalModesTargetChoice:
        case filter1SallenKeyQCurveTargetChoice:
        case filter1DiodeLadderSaturationTargetChoice:
        case filter1SteinerDiodeDriveTargetChoice:
        case filter1VactrolRiseTargetChoice:
        case filter1Korg35ChipDriveTargetChoice:
        case filter1SpectralBandsTargetChoice:
            return filter1DesignerKnob1Position;
        case filter2ResonanceShapeTargetChoice:
        case filter2LadderStageSaturationTargetChoice:
        case filter2OtaCellDriveTargetChoice:
        case filter2CombFineTuneTargetChoice:
        case filter2FormantOneLevelTargetChoice:
        case filter2PhaserStagesTargetChoice:
        case filter2ModalModesTargetChoice:
        case filter2SallenKeyQCurveTargetChoice:
        case filter2DiodeLadderSaturationTargetChoice:
        case filter2SteinerDiodeDriveTargetChoice:
        case filter2VactrolRiseTargetChoice:
        case filter2Korg35ChipDriveTargetChoice:
        case filter2SpectralBandsTargetChoice:
            return filter2DesignerKnob1Position;
        case filter1ResonanceLimitTargetChoice:
        case filter1LadderFeedbackSaturationTargetChoice:
        case filter1OtaFeedbackDampingTargetChoice:
        case filter1CombPolarityTargetChoice:
        case filter1FormantTwoLevelTargetChoice:
        case filter1PhaserSpreadTargetChoice:
        case filter1ModalRatioTargetChoice:
        case filter1SallenKeyCellGainTargetChoice:
        case filter1DiodeLadderFeedbackClipTargetChoice:
        case filter1SteinerFeedbackClipTargetChoice:
        case filter1VactrolFallTargetChoice:
        case filter1Korg35FeedbackClipTargetChoice:
        case filter1SpectralWidthTargetChoice:
            return filter1DesignerKnob2Position;
        case filter2ResonanceLimitTargetChoice:
        case filter2LadderFeedbackSaturationTargetChoice:
        case filter2OtaFeedbackDampingTargetChoice:
        case filter2CombPolarityTargetChoice:
        case filter2FormantTwoLevelTargetChoice:
        case filter2PhaserSpreadTargetChoice:
        case filter2ModalRatioTargetChoice:
        case filter2SallenKeyCellGainTargetChoice:
        case filter2DiodeLadderFeedbackClipTargetChoice:
        case filter2SteinerFeedbackClipTargetChoice:
        case filter2VactrolFallTargetChoice:
        case filter2Korg35FeedbackClipTargetChoice:
        case filter2SpectralWidthTargetChoice:
            return filter2DesignerKnob2Position;
        case filter1BassLossTargetChoice:
        case filter1LadderResonanceCompensationTargetChoice:
        case filter1OtaResonanceCompensationTargetChoice:
        case filter1CombStereoSpreadTargetChoice:
        case filter1FormantThreeLevelTargetChoice:
        case filter1PhaserSkewTargetChoice:
        case filter1ModalInharmonicityTargetChoice:
        case filter1SallenKeyStageCouplingTargetChoice:
        case filter1DiodeLadderBiasTargetChoice:
        case filter1SteinerBiasTargetChoice:
        case filter1VactrolMemoryTargetChoice:
        case filter1Korg35BiasTargetChoice:
        case filter1SpectralPatternTargetChoice:
            return filter1DesignerKnob3Position;
        case filter2BassLossTargetChoice:
        case filter2LadderResonanceCompensationTargetChoice:
        case filter2OtaResonanceCompensationTargetChoice:
        case filter2CombStereoSpreadTargetChoice:
        case filter2FormantThreeLevelTargetChoice:
        case filter2PhaserSkewTargetChoice:
        case filter2ModalInharmonicityTargetChoice:
        case filter2SallenKeyStageCouplingTargetChoice:
        case filter2DiodeLadderBiasTargetChoice:
        case filter2SteinerBiasTargetChoice:
        case filter2VactrolMemoryTargetChoice:
        case filter2Korg35BiasTargetChoice:
        case filter2SpectralPatternTargetChoice:
            return filter2DesignerKnob3Position;
        case filter1PoleSpreadTargetChoice:
        case filter1CombDispersionTargetChoice:
        case filter1FormantBandwidthTargetChoice:
        case filter1PhaserDampingTargetChoice:
        case filter1ModalDecayTiltTargetChoice:
        case filter1SallenKeyComponentVariationTargetChoice:
        case filter1DiodeLadderStageTiltTargetChoice:
        case filter1SteinerPoleSpreadTargetChoice:
        case filter1VactrolLevelCouplingTargetChoice:
        case filter1Korg35FeedbackToneTargetChoice:
        case filter1SpectralShiftTargetChoice:
            return filter1DesignerKnob4Position;
        case filter2PoleSpreadTargetChoice:
        case filter2CombDispersionTargetChoice:
        case filter2FormantBandwidthTargetChoice:
        case filter2PhaserDampingTargetChoice:
        case filter2ModalDecayTiltTargetChoice:
        case filter2SallenKeyComponentVariationTargetChoice:
        case filter2DiodeLadderStageTiltTargetChoice:
        case filter2SteinerPoleSpreadTargetChoice:
        case filter2VactrolLevelCouplingTargetChoice:
        case filter2Korg35FeedbackToneTargetChoice:
        case filter2SpectralShiftTargetChoice:
            return filter2DesignerKnob4Position;
        case filter1CoreSaturationTargetChoice:
        case filter1CombLoopSaturationTargetChoice:
        case filter1FormantSpreadTargetChoice:
        case filter1PhaserStageSaturationTargetChoice:
        case filter1ModalDampingTargetChoice:
        case filter1SallenKeyOpAmpSaturationTargetChoice:
        case filter1DiodeLadderResonanceLossTargetChoice:
        case filter1SteinerResonanceCurveTargetChoice:
        case filter1VactrolWarmthTargetChoice:
        case filter1Korg35BassLossTargetChoice:
        case filter1SpectralContrastTargetChoice:
            return filter1DesignerKnob5Position;
        case filter2CoreSaturationTargetChoice:
        case filter2CombLoopSaturationTargetChoice:
        case filter2FormantSpreadTargetChoice:
        case filter2PhaserStageSaturationTargetChoice:
        case filter2ModalDampingTargetChoice:
        case filter2SallenKeyOpAmpSaturationTargetChoice:
        case filter2DiodeLadderResonanceLossTargetChoice:
        case filter2SteinerResonanceCurveTargetChoice:
        case filter2VactrolWarmthTargetChoice:
        case filter2Korg35BassLossTargetChoice:
        case filter2SpectralContrastTargetChoice:
            return filter2DesignerKnob5Position;
        case filter1SaturationAsymmetryTargetChoice:
        case filter1CombFeedbackLimitTargetChoice:
        case filter1FormantTiltTargetChoice:
        case filter1PhaserStereoTargetChoice:
        case filter1ModalExcitationTargetChoice:
        case filter1SallenKeyHighFrequencyDampingTargetChoice:
        case filter1DiodeLadderResonanceCompensationTargetChoice:
        case filter1SteinerResonanceCompensationTargetChoice:
        case filter1VactrolBleedTargetChoice:
        case filter1Korg35ResonanceCompensationTargetChoice:
        case filter1SpectralTiltTargetChoice:
            return filter1DesignerKnob6Position;
        case filter2SaturationAsymmetryTargetChoice:
        case filter2CombFeedbackLimitTargetChoice:
        case filter2FormantTiltTargetChoice:
        case filter2PhaserStereoTargetChoice:
        case filter2ModalExcitationTargetChoice:
        case filter2SallenKeyHighFrequencyDampingTargetChoice:
        case filter2DiodeLadderResonanceCompensationTargetChoice:
        case filter2SteinerResonanceCompensationTargetChoice:
        case filter2VactrolBleedTargetChoice:
        case filter2Korg35ResonanceCompensationTargetChoice:
        case filter2SpectralTiltTargetChoice:
            return filter2DesignerKnob6Position;
        case filter1FeedbackTargetChoice:
            return filter1DesignerKnob7Position;
        case filter2FeedbackTargetChoice:
            return filter2DesignerKnob7Position;
        case filter1FeedbackLimitTargetChoice:
            return filter1DesignerKnob8Position;
        case filter2FeedbackLimitTargetChoice:
            return filter2DesignerKnob8Position;
        default:
            return noTargetPosition;
    }
}

inline constexpr bool targetChoicesSharePosition(int first,
                                                  int second) noexcept
{
    const int firstGroup = targetPositionGroup(first);
    return first == second
        || (firstGroup != noTargetPosition
            && firstGroup == targetPositionGroup(second));
}

inline constexpr int activeTargetChoiceForPosition(
    int storedChoice, int filter1Architecture, int filter2Architecture,
    int filter1Type, int filter2Type) noexcept
{
    const int group = targetPositionGroup(storedChoice);
    if (group == noTargetPosition)
        return storedChoice;

    const bool filter2 = (group % 2) == 0;
    const int architectureChoice = dusk::architecture::normaliseChoice(
        filter2 ? filter2Architecture : filter1Architecture);
    const int typeChoice = filter2 ? filter2Type : filter1Type;
    const auto choose = [filter2](int filter1Choice, int filter2Choice)
    {
        return filter2 ? filter2Choice : filter1Choice;
    };

    if (group <= filter2Knob4Position)
    {
        const int position = (group + 1) / 2;
        if (position == 3)
            return choose(filter1DriveTargetChoice,
                          filter2DriveTargetChoice);

        using Architecture = dusk::architecture::Id;
        switch (static_cast<Architecture>(architectureChoice))
        {
            case Architecture::comb:
                if (position == 1)
                    return choose(filter1CombFrequencyTargetChoice,
                                  filter2CombFrequencyTargetChoice);
                if (position == 2)
                    return choose(filter1CombFeedbackTargetChoice,
                                  filter2CombFeedbackTargetChoice);
                return choose(filter1CombDampingTargetChoice,
                              filter2CombDampingTargetChoice);
            case Architecture::formant:
                if (position == 1)
                    return choose(filter1FormantVowelTargetChoice,
                                  filter2FormantVowelTargetChoice);
                if (position == 2)
                    return choose(filter1FormantShiftTargetChoice,
                                  filter2FormantShiftTargetChoice);
                return choose(filter1FormantFocusTargetChoice,
                              filter2FormantFocusTargetChoice);
            case Architecture::phaser:
                if (position == 1)
                    return choose(filter1PhaserFrequencyTargetChoice,
                                  filter2PhaserFrequencyTargetChoice);
                if (position == 2)
                    return choose(filter1PhaserFeedbackTargetChoice,
                                  filter2PhaserFeedbackTargetChoice);
                return choose(filter1PhaserDepthTargetChoice,
                              filter2PhaserDepthTargetChoice);
            case Architecture::modal:
                if (position == 1)
                    return choose(filter1ModalFrequencyTargetChoice,
                                  filter2ModalFrequencyTargetChoice);
                if (position == 2)
                    return choose(filter1ModalDecayTargetChoice,
                                  filter2ModalDecayTargetChoice);
                return choose(filter1ModalBodyTargetChoice,
                              filter2ModalBodyTargetChoice);
            case Architecture::spectralBank:
                if (position == 1)
                    return choose(filter1SpectralCentreTargetChoice,
                                  filter2SpectralCentreTargetChoice);
                if (position == 2)
                    return choose(filter1SpectralSpanTargetChoice,
                                  filter2SpectralSpanTargetChoice);
                return choose(filter1SpectralDepthTargetChoice,
                              filter2SpectralDepthTargetChoice);
            default:
                if (position == 1)
                    return choose(filter1CutoffTargetChoice,
                                  filter2CutoffTargetChoice);
                if (position == 2)
                    return choose(filter1ResonanceTargetChoice,
                                  filter2ResonanceTargetChoice);
                return dusk::filtertype::usesGain(typeChoice)
                    ? choose(filter1GainTargetChoice,
                             filter2GainTargetChoice)
                    : choose(filter1SlopeTargetChoice,
                             filter2SlopeTargetChoice);
        }
    }

    const int position = (group - filter2Knob4Position + 1) / 2;
    using Architecture = dusk::architecture::Id;
    switch (static_cast<Architecture>(architectureChoice))
    {
        case Architecture::cleanSvf:
        {
            const std::array<int, 8> filter1Choices {
                filter1ResonanceShapeTargetChoice,
                filter1ResonanceLimitTargetChoice,
                filter1BassLossTargetChoice,
                filter1PoleSpreadTargetChoice,
                filter1CoreSaturationTargetChoice,
                filter1SaturationAsymmetryTargetChoice,
                filter1FeedbackTargetChoice,
                filter1FeedbackLimitTargetChoice
            };
            const std::array<int, 8> filter2Choices {
                filter2ResonanceShapeTargetChoice,
                filter2ResonanceLimitTargetChoice,
                filter2BassLossTargetChoice,
                filter2PoleSpreadTargetChoice,
                filter2CoreSaturationTargetChoice,
                filter2SaturationAsymmetryTargetChoice,
                filter2FeedbackTargetChoice,
                filter2FeedbackLimitTargetChoice
            };
            return (filter2 ? filter2Choices : filter1Choices)[
                static_cast<size_t>(position - 1)];
        }
        case Architecture::ladder:
            if (position == 1)
                return choose(filter1LadderStageSaturationTargetChoice,
                              filter2LadderStageSaturationTargetChoice);
            if (position == 2)
                return choose(filter1LadderFeedbackSaturationTargetChoice,
                              filter2LadderFeedbackSaturationTargetChoice);
            return position == 3
                ? choose(filter1LadderResonanceCompensationTargetChoice,
                         filter2LadderResonanceCompensationTargetChoice)
                : 0;
        case Architecture::ota:
            if (position == 1)
                return choose(filter1OtaCellDriveTargetChoice,
                              filter2OtaCellDriveTargetChoice);
            if (position == 2)
                return choose(filter1OtaFeedbackDampingTargetChoice,
                              filter2OtaFeedbackDampingTargetChoice);
            return position == 3
                ? choose(filter1OtaResonanceCompensationTargetChoice,
                         filter2OtaResonanceCompensationTargetChoice)
                : 0;
        case Architecture::comb:
        {
            const std::array<int, 6> filter1Choices {
                filter1CombFineTuneTargetChoice,
                filter1CombPolarityTargetChoice,
                filter1CombStereoSpreadTargetChoice,
                filter1CombDispersionTargetChoice,
                filter1CombLoopSaturationTargetChoice,
                filter1CombFeedbackLimitTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2CombFineTuneTargetChoice,
                filter2CombPolarityTargetChoice,
                filter2CombStereoSpreadTargetChoice,
                filter2CombDispersionTargetChoice,
                filter2CombLoopSaturationTargetChoice,
                filter2CombFeedbackLimitTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::formant:
        {
            const std::array<int, 6> filter1Choices {
                filter1FormantOneLevelTargetChoice,
                filter1FormantTwoLevelTargetChoice,
                filter1FormantThreeLevelTargetChoice,
                filter1FormantBandwidthTargetChoice,
                filter1FormantSpreadTargetChoice,
                filter1FormantTiltTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2FormantOneLevelTargetChoice,
                filter2FormantTwoLevelTargetChoice,
                filter2FormantThreeLevelTargetChoice,
                filter2FormantBandwidthTargetChoice,
                filter2FormantSpreadTargetChoice,
                filter2FormantTiltTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::phaser:
        {
            const std::array<int, 6> filter1Choices {
                filter1PhaserStagesTargetChoice,
                filter1PhaserSpreadTargetChoice,
                filter1PhaserSkewTargetChoice,
                filter1PhaserDampingTargetChoice,
                filter1PhaserStageSaturationTargetChoice,
                filter1PhaserStereoTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2PhaserStagesTargetChoice,
                filter2PhaserSpreadTargetChoice,
                filter2PhaserSkewTargetChoice,
                filter2PhaserDampingTargetChoice,
                filter2PhaserStageSaturationTargetChoice,
                filter2PhaserStereoTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::modal:
        {
            const std::array<int, 6> filter1Choices {
                filter1ModalModesTargetChoice,
                filter1ModalRatioTargetChoice,
                filter1ModalInharmonicityTargetChoice,
                filter1ModalDecayTiltTargetChoice,
                filter1ModalDampingTargetChoice,
                filter1ModalExcitationTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2ModalModesTargetChoice,
                filter2ModalRatioTargetChoice,
                filter2ModalInharmonicityTargetChoice,
                filter2ModalDecayTiltTargetChoice,
                filter2ModalDampingTargetChoice,
                filter2ModalExcitationTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::sallenKey:
        {
            const std::array<int, 6> filter1Choices {
                filter1SallenKeyQCurveTargetChoice,
                filter1SallenKeyCellGainTargetChoice,
                filter1SallenKeyStageCouplingTargetChoice,
                filter1SallenKeyComponentVariationTargetChoice,
                filter1SallenKeyOpAmpSaturationTargetChoice,
                filter1SallenKeyHighFrequencyDampingTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2SallenKeyQCurveTargetChoice,
                filter2SallenKeyCellGainTargetChoice,
                filter2SallenKeyStageCouplingTargetChoice,
                filter2SallenKeyComponentVariationTargetChoice,
                filter2SallenKeyOpAmpSaturationTargetChoice,
                filter2SallenKeyHighFrequencyDampingTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::diodeLadder:
        {
            const std::array<int, 6> filter1Choices {
                filter1DiodeLadderSaturationTargetChoice,
                filter1DiodeLadderFeedbackClipTargetChoice,
                filter1DiodeLadderBiasTargetChoice,
                filter1DiodeLadderStageTiltTargetChoice,
                filter1DiodeLadderResonanceLossTargetChoice,
                filter1DiodeLadderResonanceCompensationTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2DiodeLadderSaturationTargetChoice,
                filter2DiodeLadderFeedbackClipTargetChoice,
                filter2DiodeLadderBiasTargetChoice,
                filter2DiodeLadderStageTiltTargetChoice,
                filter2DiodeLadderResonanceLossTargetChoice,
                filter2DiodeLadderResonanceCompensationTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::steinerParker:
        {
            const std::array<int, 6> filter1Choices {
                filter1SteinerDiodeDriveTargetChoice,
                filter1SteinerFeedbackClipTargetChoice,
                filter1SteinerBiasTargetChoice,
                filter1SteinerPoleSpreadTargetChoice,
                filter1SteinerResonanceCurveTargetChoice,
                filter1SteinerResonanceCompensationTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2SteinerDiodeDriveTargetChoice,
                filter2SteinerFeedbackClipTargetChoice,
                filter2SteinerBiasTargetChoice,
                filter2SteinerPoleSpreadTargetChoice,
                filter2SteinerResonanceCurveTargetChoice,
                filter2SteinerResonanceCompensationTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::vactrolLpg:
        {
            const std::array<int, 6> filter1Choices {
                filter1VactrolRiseTargetChoice,
                filter1VactrolFallTargetChoice,
                filter1VactrolMemoryTargetChoice,
                filter1VactrolLevelCouplingTargetChoice,
                filter1VactrolWarmthTargetChoice,
                filter1VactrolBleedTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2VactrolRiseTargetChoice,
                filter2VactrolFallTargetChoice,
                filter2VactrolMemoryTargetChoice,
                filter2VactrolLevelCouplingTargetChoice,
                filter2VactrolWarmthTargetChoice,
                filter2VactrolBleedTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::korg35:
        {
            const std::array<int, 6> filter1Choices {
                filter1Korg35ChipDriveTargetChoice,
                filter1Korg35FeedbackClipTargetChoice,
                filter1Korg35BiasTargetChoice,
                filter1Korg35FeedbackToneTargetChoice,
                filter1Korg35BassLossTargetChoice,
                filter1Korg35ResonanceCompensationTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2Korg35ChipDriveTargetChoice,
                filter2Korg35FeedbackClipTargetChoice,
                filter2Korg35BiasTargetChoice,
                filter2Korg35FeedbackToneTargetChoice,
                filter2Korg35BassLossTargetChoice,
                filter2Korg35ResonanceCompensationTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        case Architecture::spectralBank:
        {
            const std::array<int, 6> filter1Choices {
                filter1SpectralBandsTargetChoice,
                filter1SpectralWidthTargetChoice,
                filter1SpectralPatternTargetChoice,
                filter1SpectralShiftTargetChoice,
                filter1SpectralContrastTargetChoice,
                filter1SpectralTiltTargetChoice
            };
            const std::array<int, 6> filter2Choices {
                filter2SpectralBandsTargetChoice,
                filter2SpectralWidthTargetChoice,
                filter2SpectralPatternTargetChoice,
                filter2SpectralShiftTargetChoice,
                filter2SpectralContrastTargetChoice,
                filter2SpectralTiltTargetChoice
            };
            return position <= 6
                ? (filter2 ? filter2Choices : filter1Choices)[
                    static_cast<size_t>(position - 1)] : 0;
        }
        default:
            return 0;
    }
}

inline int targetChoiceForParameter(const juce::String& parameterId)
{
    for (size_t index = 0; index < targets.size(); ++index)
        if (parameterId == targets[index].parameterId)
            return static_cast<int>(index) + 1;
    return 0;
}

inline juce::String targetName(int choice)
{
    if (choice <= 0 || choice > static_cast<int>(targets.size()))
        return {};
    switch (targetPositionGroup(choice))
    {
        case filter1Knob1Position: return "F1 Filter Knob 1";
        case filter2Knob1Position: return "F2 Filter Knob 1";
        case filter1Knob2Position: return "F1 Filter Knob 2";
        case filter2Knob2Position: return "F2 Filter Knob 2";
        case filter1Knob3Position: return "F1 Filter Knob 3";
        case filter2Knob3Position: return "F2 Filter Knob 3";
        case filter1Knob4Position: return "F1 Filter Knob 4";
        case filter2Knob4Position: return "F2 Filter Knob 4";
        case filter1DesignerKnob1Position: return "F1 Designer Knob 1";
        case filter2DesignerKnob1Position: return "F2 Designer Knob 1";
        case filter1DesignerKnob2Position: return "F1 Designer Knob 2";
        case filter2DesignerKnob2Position: return "F2 Designer Knob 2";
        case filter1DesignerKnob3Position: return "F1 Designer Knob 3";
        case filter2DesignerKnob3Position: return "F2 Designer Knob 3";
        case filter1DesignerKnob4Position: return "F1 Designer Knob 4";
        case filter2DesignerKnob4Position: return "F2 Designer Knob 4";
        case filter1DesignerKnob5Position: return "F1 Designer Knob 5";
        case filter2DesignerKnob5Position: return "F2 Designer Knob 5";
        case filter1DesignerKnob6Position: return "F1 Designer Knob 6";
        case filter2DesignerKnob6Position: return "F2 Designer Knob 6";
        case filter1DesignerKnob7Position: return "F1 Designer Knob 7";
        case filter2DesignerKnob7Position: return "F2 Designer Knob 7";
        case filter1DesignerKnob8Position: return "F1 Designer Knob 8";
        case filter2DesignerKnob8Position: return "F2 Designer Knob 8";
        default: break;
    }
    return targets[static_cast<size_t>(choice - 1)].displayName;
}

inline juce::String activeTargetName(
    int storedChoice, int filter1Architecture, int filter2Architecture,
    int filter1Type, int filter2Type)
{
    const int activeChoice = activeTargetChoiceForPosition(
        storedChoice, filter1Architecture, filter2Architecture,
        filter1Type, filter2Type);
    if (activeChoice > 0
        && activeChoice <= static_cast<int>(targets.size()))
        return targets[static_cast<size_t>(activeChoice - 1)].displayName;
    const auto genericName = targetName(storedChoice);
    return genericName.isNotEmpty() ? genericName + " (N/A)" : genericName;
}

inline juce::String stepParameterId(int step, int bank = 0)
{
    return bankId("seqStep" + juce::String(step + 1), bank);
}

inline juce::String gateStepParameterId(int step)
{
    return "sequencerGateStep" + juce::String(step + 1);
}

inline GateStepMode gateStepModeFromChoice(float choice) noexcept
{
    return static_cast<GateStepMode>(juce::jlimit(
        static_cast<int>(GateStepMode::off),
        static_cast<int>(GateStepMode::rest),
        static_cast<int>(std::lround(choice))));
}

// Two cascaded one-poles give an S-shaped step response, with a soft start
// and tail. Keep both states across interrupted pulses and routing changes.
inline double gateSmoothingCoefficient(float milliseconds, double sampleRate) noexcept
{
    // Zero is a true hard edge, not a short ramp. Avoid division by zero.
    if (milliseconds <= 0.0f) return 1.0;
    const double seconds = 0.001 * std::clamp(static_cast<double>(milliseconds), 0.0, 100.0);
    return -std::expm1(-1.0 / (seconds * (std::max)(1.0, sampleRate)));
}

class GateEnvelope
{
public:
    void reset() noexcept { stage = gain = 1.0; }
    bool open() const noexcept { return stage == 1.0 && gain == 1.0; }

    float advance(float target, double attack, double release) noexcept
    {
        const double end = static_cast<double>(target);
        if (stage == end && gain == end)
            return target;
        // Bypass both stages on an instantaneous opening/closing edge,
        // even when the previous pulse was interrupted mid-envelope.
        if ((attack >= 1.0 && (end > stage || end > gain))
            || (release >= 1.0 && (end < stage || end < gain)))
        {
            stage = gain = end;
            return target;
        }
        stage += (end - stage) * (end > stage ? attack : release);
        // Choose the second stage's time by its own direction: when the
        // target reverses, it can finish its current motion before turning.
        gain += (stage - gain) * (stage > gain ? attack : release);
        // Snap only below -140 dB of remaining gain error, avoiding tails
        // that never reach exact unity/silence and allowing idle paths to sleep.
        if (std::abs(end - stage) < 1.0e-7 && std::abs(end - gain) < 1.0e-7)
            stage = gain = end;
        return static_cast<float>(gain);
    }
private:
    double stage = 1.0, gain = 1.0;
};

// Independent envelopes at the three existing insertion points. A mode change
// returns the outgoing route to unity using GT ATT (instantaneous at 0 ms).
class GateRouteEnvelopes
{
public:
    void reset() noexcept { for (auto& envelope : routes) envelope.reset(); }
    bool open() const noexcept { return routes[0].open() && routes[1].open() && routes[2].open(); }
    std::array<float, 3> advance(int mode, float target, double attack, double release) noexcept
    {
        std::array<float, 3> gains { 1.0f, 1.0f, 1.0f };
        for (size_t route = 0; route < routes.size(); ++route)
        {
            const bool selected = mode == static_cast<int>(route);
            if (selected || !routes[route].open())
                gains[route] = routes[route].advance(selected ? target : 1.0f, attack, release);
        }
        return gains;
    }
private:
    std::array<GateEnvelope, 3> routes {};
};

inline float gateStepTarget(GateStepMode mode, float position,
                            float shortLength, float longLength) noexcept
{
    position = juce::jlimit(0.0f, 1.0f, position);
    shortLength = juce::jlimit(0.10f, 0.60f, shortLength);
    longLength = juce::jlimit(0.65f, 0.95f, longLength);

    switch (mode)
    {
        case GateStepMode::shortStep:
            return position < shortLength ? 1.0f : 0.0f;
        case GateStepMode::longStep:
            return position < longLength ? 1.0f : 0.0f;
        case GateStepMode::rest:
            return 1.0f;
        case GateStepMode::off:
        default:
            return 0.0f;
    }
}

inline juce::String targetParameterId(int slot, int bank = 0)
{
    return bankId("seqTarget" + juce::String(slot + 1), bank);
}

inline constexpr auto canonicalTargetChoices = [] {
    std::array<int, targets.size() + 1> result {};
    std::array<int, targetPositionGroupCount> representative {};
    for (int choice = 1; choice <= static_cast<int>(targets.size()); ++choice)
    {
        const int group = targetPositionGroup(choice);
        if (group != noTargetPosition && representative[static_cast<size_t>(group)] == 0)
            representative[static_cast<size_t>(group)] = choice;
        result[static_cast<size_t>(choice)] = group == noTargetPosition ? choice : representative[static_cast<size_t>(group)];
    }
    return result;
}();
inline constexpr int canonicalTargetChoice(int choice) noexcept
{
    return choice > 0 && choice <= static_cast<int>(targets.size()) ? canonicalTargetChoices[static_cast<size_t>(choice)] : choice;
}
using SharedTargetLayout = dca::targetOwnership::Layout<bankCount, targetSlotCount, targets.size()>;
struct TargetLayout : SharedTargetLayout
{
    SharedTargetLayout canonicalLayout() const noexcept
    {
        SharedTargetLayout layout { choices };
        for (auto& bank : layout.choices)
            for (auto& choice : bank) choice = canonicalTargetChoice(choice);
        return layout;
    }
    Owners owners() const noexcept
    {
        auto result = canonicalLayout().owners();
        for (size_t choice = 1; choice < result.size(); ++choice)
            result[choice] = result[static_cast<size_t>(canonicalTargetChoice(static_cast<int>(choice)))];
        return result;
    }
    bool valid() const noexcept { return canonicalLayout().valid(); }
    dca::targetOwnership::DropPlan plan(int choice, int bank) const noexcept
    { return canonicalLayout().plan(canonicalTargetChoice(choice), bank); }
    template <typename NextInt>
    std::array<int, targetSlotCount> randomBank(int bank, NextInt nextInt) const
    {
        // Same shared selection algorithm, over unique Dusk knob positions.
        std::array<int, targetSlotCount> result {};
        if (bank < 0 || bank >= bankCount || !valid()) return result;
        const auto ownership = owners();
        std::array<int, targets.size() + 1> pool {};
        int count = 1;
        for (int choice = 1; choice <= static_cast<int>(targets.size()); ++choice)
        {
            if (canonicalTargetChoice(choice) != choice) continue;
            const auto owner = ownership[static_cast<size_t>(choice)];
            if (!owner.assigned() || owner.bank == bank) pool[static_cast<size_t>(count++)] = choice;
        }
        for (auto& choice : result)
        {
            const int index = nextInt(count);
            choice = pool[static_cast<size_t>(index)];
            if (index != 0) pool[static_cast<size_t>(index)] = pool[static_cast<size_t>(--count)];
        }
        return result;
    }
};

inline bool isTargetAssignmentId(const juce::String& id)
{
    const auto base = baseId(id);
    if (base.startsWith("envTarget"))
    {
        const auto envNumber = base.substring(9);
        return envNumber.isNotEmpty() && envNumber.containsOnly("0123456789");
    }
    if (!base.startsWith("seqTarget")) return false;
    const auto number = base.substring(9);
    return number.isNotEmpty() && number.containsOnly("0123456789");
}

inline juce::String targetEnabledParameterId(int slot, int bank = 0)
{
    return bankId("seqTargetEnabled" + juce::String(slot + 1), bank);
}

inline juce::String targetDepthParameterId(int slot, int bank = 0)
{
    return bankId(targetParameterId(slot) + "_depth", bank);
}

inline juce::String targetPhaseParameterId(int slot, int bank = 0)
{
    return bankId(targetParameterId(slot) + "_phase", bank);
}

inline double phaseWithTargetOffset(double phase, int length, Direction direction,
                                    float phaseFraction) noexcept
{
    // A full turn is identical to zero. ONCE never wraps or retriggers.
    phaseFraction = juce::jlimit(0.0f, 1.0f, phaseFraction);
    if (phaseFraction <= 0.0f || phaseFraction >= 1.0f)
        return phase;
    length = juce::jmax(1, length);
    const int cycleLength = direction == Direction::bounce && length > 1
                          ? 2 * (length - 1)
                          : direction == Direction::random ? length * 8 : length;
    return phase + static_cast<double>(phaseFraction) * cycleLength;
}

inline float applyTargetDepth(float canonicalSequenceValue, bool,
                              float depth) noexcept
{
    // Both sequence displays share one canonical domain: 0.5 is
    // neutral, Unipolar uses 0.5-1.0 and Bipolar uses 0.0-1.0. Moving towards
    // that neutral point makes 0% hold the saved destination and 100% retain
    // the established modulation exactly.
    canonicalSequenceValue = juce::jlimit(
        0.0f, 1.0f, canonicalSequenceValue);
    depth = juce::jlimit(0.0f, 1.0f, depth);
    return 0.5f + (canonicalSequenceValue - 0.5f) * depth;
}

// Only the owning bank/slot may publish modulation for a destination.
struct ModulationSample
{
    float canonical = 0.5f, depth = 0.0f;
    bool assigned = false, bipolar = false, negative = false;
};
using ModulationFrame = std::array<ModulationSample, targets.size() + 1>;

// The owning active target requests hard steps only at nonzero target depth,
// with no sequencer attack/release, or when the Step mode holds exact steps.
inline bool hardStepModulation(const ModulationSample& sample, bool stepMode,
                               float attack, float release) noexcept
{
    return sample.assigned && sample.depth > 0.0f
        && (stepMode || (attack <= 0.000001f && release <= 0.000001f));
}

// Keep the normal automation ramp for every other destination. Use this on
// generic parameter ramps, not product-specific engine/transport transitions.
template <typename Smoother, typename Value>
inline void setModulatedTarget(Smoother& smoother, Value value, bool immediate) noexcept
{
    if (immediate) smoother.setCurrentAndTargetValue(value);
    else smoother.setTargetValue(value);
}
inline float modulatedNormalised(float base, const ModulationSample& sample) noexcept
{
    const float canonical = applyTargetDepth(sample.canonical, sample.bipolar, sample.depth);
    if (sample.bipolar)
        return base + (2.0f * canonical - 1.0f) * juce::jmin(base, 1.0f - base);
    const float amount = juce::jlimit(0.0f, 1.0f, 2.0f * canonical - 1.0f);
    return sample.negative ? base - amount * base : base + amount * (1.0f - base);
}
// Both unipolar polarities store magnitude in canonical [0.5, 1].
// Bipolar stores signed values in [0, 1]. Select a discrete state from
// the shaped step FIRST, then apply the individual target depth to that
// state, never to the raw step magnitude before its threshold.
inline float mirroredSelectorNormalised(float base, const ModulationSample& sample,
                                        int choiceCount) noexcept
{
    if (choiceCount < 2) return base;
    const float signedValue=2.0f*juce::jlimit(0.0f,1.0f,sample.canonical)-1.0f;
    const float magnitude=sample.bipolar?std::abs(signedValue):juce::jlimit(0.0f,1.0f,signedValue);
    const float depth=juce::jlimit(0.0f,1.0f,sample.depth);
    if (depth <= 0.0f) return base;
    // A binary switch has no partial state. Below half depth retain the
    // saved state; at half depth or greater use the visible +/-50% crossing.
    if (choiceCount == 2)
        return depth >= 0.5f ? (magnitude >= 0.5f ? 1.0f : 0.0f) : base;
    const float intervals=static_cast<float>(choiceCount-1);
    const float selected=std::round(magnitude*intervals)/intervals;
    // For a radio group, depth limits movement from its saved choice toward
    // the already selected option; snap the result to a legal choice.
    return std::round((base+(selected-base)*depth)*intervals)/intervals;
}
inline float combineModulation(float base, const std::array<ModulationFrame, bankCount>& frames,
                               int target, int selectorChoiceCount = 0) noexcept
{
    for (const auto& frame : frames)
    {
        const auto& sample = frame[static_cast<size_t>(target)];
        if (sample.assigned)
            return juce::jlimit(0.0f, 1.0f, selectorChoiceCount > 0
                ? mirroredSelectorNormalised(base, sample, selectorChoiceCount) : modulatedNormalised(base, sample));
    }
    return juce::jlimit(0.0f, 1.0f, base);
}
// The visible Power LED is the opposite of the stored Bypass parameter.
// Evaluate the shared switch threshold in Power space, then return Bypass
// space to the existing audio crossfade and animation code.
inline float combineBypassAsPower(float baseBypass,
    const std::array<ModulationFrame, bankCount>& frames) noexcept
{
    return 1.0f - combineModulation(1.0f - baseBypass, frames, bypassTargetChoice, 2);
}
inline double beatsForRate(int rateIndex) noexcept
{
    constexpr std::array<double, rateChoiceCount> beats
    {
        1.0 / 32.0, 1.0 / 24.0, 1.0 / 16.0, 1.0 / 12.0,
        1.0 / 8.0, 1.0 / 6.0, 1.0 / 4.0, 1.0 / 3.0,
        1.0 / 2.0, 2.0 / 3.0, 1.0, 4.0 / 3.0, 2.0, 4.0
    };
    return beats[static_cast<size_t>(juce::jlimit(
        0, rateChoiceCount - 1, rateIndex))];
}

inline unsigned hash(unsigned value) noexcept
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

inline int greatestCommonDivisor(int left, int right) noexcept
{
    while (right != 0)
    {
        const int remainder = left % right;
        left = right;
        right = remainder;
    }
    return left;
}

inline int randomOffset(int tick, int length) noexcept
{
    if (length <= 1)
        return 0;
    const int shuffle = tick / length;
    const int position = tick % length;
    const unsigned seed = hash(static_cast<unsigned>(length * 131
                                                     + shuffle * 977));
    int stride = 1 + static_cast<int>(seed
        % static_cast<unsigned>(length - 1));
    while (greatestCommonDivisor(stride, length) != 1)
        stride = stride % (length - 1) + 1;
    const int offset = static_cast<int>(
        hash(static_cast<unsigned>(length) ^ 0x9e3779b9U)
        % static_cast<unsigned>(length));
    return (offset + (shuffle & 1) + position * stride) % length;
}

struct Position
{
    int current = 0;
    int previous = 0;
    float fraction = 0.0f;
};

// One-shot playback has a half-open range. Never wrap the gate or modulation.
inline bool oncePhaseActive(double phase, int length) noexcept
{
    return phase >= 0.0 && phase < static_cast<double>(length);
}

inline Position positionForPhase(double phase, int length,
                                 Direction direction) noexcept
{
    length = juce::jmax(1, length);
    if (direction == Direction::once)
    {
        phase = juce::jlimit(0.0, static_cast<double>(length), phase);
        const int tick = juce::jmin(length - 1, static_cast<int>(std::floor(phase)));
        return { tick, juce::jmax(0, tick - 1),
                 static_cast<float>(phase - static_cast<double>(tick)) };
    }
    const int cycleLength = direction == Direction::bounce && length > 1
                          ? 2 * (length - 1)
                          : direction == Direction::random ? length * 8
                          : length;
    phase = std::fmod(phase, static_cast<double>(cycleLength));
    if (phase < 0.0)
        phase += static_cast<double>(cycleLength);
    const int tick = juce::jlimit(
        0, cycleLength - 1, static_cast<int>(std::floor(phase)));
    const auto offsetAt = [=](int value)
    {
        value = (value % cycleLength + cycleLength) % cycleLength;
        if (direction == Direction::reverse)
            return length - 1 - value;
        if (direction == Direction::bounce && value >= length)
            return cycleLength - value;
        if (direction == Direction::random)
            return randomOffset(value, length);
        return value;
    };
    return { offsetAt(tick), offsetAt(tick - 1),
             static_cast<float>(phase - std::floor(phase)) };
}

inline float transition(float previous, float current, float position,
                        float attack, float release) noexcept
{
    previous = juce::jlimit(0.0f, 1.0f, previous);
    current = juce::jlimit(0.0f, 1.0f, current);
    if (std::abs(current - previous) <= 0.0001f)
        return current;
    const float amount = juce::jlimit(
        0.0f, 1.0f, current >= previous ? attack : release);
    if (amount <= 0.000001f)
        return current;
    const float progress = juce::jlimit(0.0f, 1.0f, position / amount);
    const float eased = 1.0f - (1.0f - progress) * (1.0f - progress);
    return previous + eased * (current - previous);
}

inline float applyDepthOffset(float value, float minimum, float maximum,
                              float depth, float offsetAmount,
                              bool bipolar) noexcept
{
    value = juce::jlimit(0.0f, 1.0f, value);
    minimum = juce::jlimit(0.0f, 1.0f, minimum);
    maximum = juce::jlimit(minimum, 1.0f, maximum);
    depth = juce::jlimit(-1.0f, 1.0f, depth);
    offsetAmount = juce::jlimit(-1.0f, 1.0f, offsetAmount);
    const float lowerLimit = bipolar ? -1.0f : 0.0f;
    const auto toWorking = [lowerLimit](float input)
    {
        return juce::jlimit(lowerLimit, 1.0f, 2.0f * input - 1.0f);
    };
    const auto fromWorking = [](float input)
    {
        return juce::jlimit(0.0f, 1.0f, 0.5f * (input + 1.0f));
    };
    float workingValue = toWorking(value);
    float workingMinimum = toWorking(minimum);
    float workingMaximum = toWorking(maximum);
    if (depth <= 0.0f)
    {
        // Preserve the original contraction and neutral arithmetic exactly.
        const float scale = 1.0f + depth;
        workingValue *= scale;
        workingMinimum *= scale;
        workingMaximum *= scale;
    }
    else
    {
        // Positive DEPTH is the inverse of contraction: every step travels
        // linearly toward its full-scale endpoint, including silent steps.
        // Both unipolar modes share a positive magnitude; the negative mode's
        // sign is applied later. Bipolar retains the original sign (zero ties
        // go toward positive full scale). The original steps are never edited.
        const auto expand = [depth, bipolar](float input)
        {
            const float endpoint = bipolar && input < 0.0f ? -1.0f : 1.0f;
            return input * (1.0f - depth) + endpoint * depth;
        };
        workingValue = expand(workingValue);
        workingMinimum = expand(workingMinimum);
        workingMaximum = expand(workingMaximum);
    }
    const float offset = offsetAmount >= 0.0f
        ? offsetAmount * (1.0f - workingMaximum)
        : (-offsetAmount) * (lowerLimit - workingMinimum);
    return fromWorking(workingValue + offset);
}

inline float evaluate(
    const std::array<float, stepCount>& steps,
    double phase, int firstStep, int lastStep, Direction direction,
    float attack, float release, int* activeStep = nullptr) noexcept
{
    firstStep = juce::jlimit(0, stepCount - 1, firstStep);
    lastStep = juce::jlimit(firstStep, stepCount - 1, lastStep);
    const auto position = positionForPhase(
        phase, lastStep - firstStep + 1, direction);
    const int currentStep = firstStep + position.current;
    const int previousStep = firstStep + position.previous;
    if (activeStep != nullptr)
        *activeStep = currentStep;
    return transition(steps[static_cast<size_t>(previousStep)],
                      steps[static_cast<size_t>(currentStep)],
                      position.fraction, attack, release);
}

inline std::array<float, stepCount> makeWaveform(Waveform waveform,
                                                 bool bipolar) noexcept
{
    std::array<float, stepCount> result {};
    const int preset = static_cast<int>(waveform);
    const bool doubled = (preset & 1) != 0;
    const int shape = preset / 2;
    const int period = doubled ? stepCount / 2 : stepCount;
    for (int step = 0; step < stepCount; ++step)
    {
        const int local = step % period;
        const float phase = static_cast<float>(local)
                          / static_cast<float>(period);
        float value = 0.0f;
        if (shape == 0)
            value = static_cast<float>(local) / static_cast<float>(period - 1);
        else if (shape == 1)
            value = 1.0f - static_cast<float>(local)
                          / static_cast<float>(period - 1);
        else if (shape == 2)
            value = 0.5f + 0.5f * std::sin(
                juce::MathConstants<float>::twoPi * phase);
        else if (shape == 3)
            value = 1.0f - std::abs(2.0f * phase - 1.0f);
        else if (shape == 4)
            value = phase < 0.25f ? 1.0f : 0.0f;
        else if (shape == 5)
            value = phase < 0.50f ? 1.0f : 0.0f;
        else
            value = phase < 0.75f ? 1.0f : 0.0f;
        result[static_cast<size_t>(step)] = bipolar
            ? juce::jlimit(0.0f, 1.0f, value)
            : 0.5f + 0.5f * juce::jlimit(0.0f, 1.0f, value);
    }
    return result;
}
}
