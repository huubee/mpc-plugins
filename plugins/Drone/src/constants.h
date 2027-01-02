// constants.h - named ranges and DSP limits for Drone.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts

#ifndef DRONE_CONSTANTS_H
#define DRONE_CONSTANTS_H

namespace drone {

constexpr float kFallbackBpm = 120.0f;
constexpr float kMpcSampleRate = 44100.0f;

constexpr float kLevelMinDb = -24.0f;
constexpr float kLevelMaxDb = 6.0f;
constexpr float kDefaultLevelDb = -6.0f;
constexpr float kLevelDisplayZero = 0.05f;

constexpr int kRootMin = 24;     // C1
constexpr int kRootMax = 72;     // C5
constexpr int kDefaultRoot = 36; // C2
constexpr int kMidiTransposeRef = 60; // middle C leaves Root unchanged
constexpr int kMidiNoteMin = 0;
constexpr int kMidiNoteMax = 127;
constexpr int kSubOctaveSemitones = -12;

constexpr float kPercentMax = 100.0f;
constexpr float kPercentToUnit = 0.01f;
constexpr float kDefaultSubLevel = 0.0f;
constexpr float kDefaultResonance = 15.0f;

constexpr float kCutoffMinHz = 40.0f;
constexpr float kCutoffMaxHz = 16000.0f;
constexpr float kDefaultCutoffHz = 1800.0f;
constexpr float kMaxCutoffRatio = 0.45f;
constexpr float kFilterModOctaves = 3.0f;

constexpr float kAttackMinMs = 1.0f;
constexpr float kAttackMaxMs = 4000.0f;
constexpr float kDefaultAttackMs = 80.0f;
constexpr float kReleaseMinMs = 5.0f;
constexpr float kReleaseMaxMs = 6000.0f;
constexpr float kDefaultReleaseMs = 250.0f;
constexpr float kEnvSustain = 1.0f;
constexpr float kEnvDecayMs = 1.0f;

constexpr float kGainSmoothMs = 20.0f;
constexpr float kPitchSmoothMs = 12.0f;
constexpr float kCutoffSmoothMs = 18.0f;

constexpr int kCtrlInterval = 16;

constexpr int kWaveSlotCount = 4;
constexpr int kWaveChoiceCount = 4;
constexpr int kSlotChoiceCount = 5; // four waves plus Skip
constexpr int kSkipChoice = 4;

constexpr float kWaveRateMinHz = 0.01f;
constexpr float kWaveRateMaxHz = 8.0f;
constexpr float kDefaultWaveRateHz = 0.25f;
constexpr float kDefaultWaveFade = 35.0f;
constexpr float kMinWaveFade = 0.02f; // even 0% keeps a short fade so a hard switch does not click

constexpr float kLfoRateMinHz = 0.01f;
constexpr float kLfoRateMaxHz = 20.0f;
constexpr float kLfoModRateMinHz = 0.001f; // >Rate may go below the knob floor, never to 0
constexpr float kLfoModRateMaxHz = kLfoRateMaxHz * 4.0f; // +/- 2 octaves from the knob top

inline float clampRateHz(float hz, float minHz, float maxHz)
{
    if (!(hz > 0.0f) || hz != hz) return minHz;
    if (hz < minHz) return minHz;
    if (hz > maxHz) return maxHz;
    return hz;
}
constexpr float kDefaultLfo1RateHz = 0.35f;
constexpr float kDefaultLfo2RateHz = 0.18f;
constexpr float kDefaultLfo3RateHz = 0.07f;
constexpr float kDefaultLfo4RateHz = 0.11f;
constexpr float kLfoDepthMax = 100.0f;
constexpr float kDefaultLfo1Depth = 40.0f;
constexpr float kDefaultLfo2Depth = 25.0f;
constexpr float kPitchModSemitones = 12.0f;
constexpr float kMetaRateOctaves = 2.0f;
constexpr float kMetaAmountMax = 100.0f;

constexpr int kScopePointCount = 8;
constexpr int kScopePreviewSettleCycles = 3;
constexpr int kScopePreviewMaxPeriod = 4096;

constexpr float kOutputCeiling = 0.98f;
constexpr float kHalf = 0.5f;
constexpr int kValueTextMax = 8;
constexpr int kUidVersion = 1201;
constexpr int kFormatScratch = 16;

constexpr int kDroneFree = 0;
constexpr int kDroneMidi = 1;
constexpr int kSyncOff = 0;
constexpr int kSyncOn = 1;
constexpr int kWaveSrcManual = 0;
constexpr int kWaveSrcWaveLfo = 1;
constexpr int kWaveSrcLfo1 = 2;
constexpr int kWaveSrcLfo2 = 3;
constexpr int kLfoTargetPitch = 0;
constexpr int kLfoTargetFilter = 1;
constexpr int kLfoTargetAmp = 2;

constexpr int kSeqStepCount = 8;
constexpr int kSeqStepsMin = 1;
constexpr int kSeqStepsMax = 8;
constexpr int kDefaultSeqSteps = 4;
constexpr int kSeqSemitoneMin = -24;
constexpr int kSeqSemitoneMax = 24;
constexpr int kDefaultSeqStep = 0;
constexpr float kGlideMinMs = 0.0f;
constexpr float kGlideMaxMs = 5000.0f;
constexpr float kDefaultGlideMs = 0.0f;
constexpr float kGlideSkew = 0.45f; // more fader travel on short glides; 0 stays instant
constexpr float kMsPerSecond = 1000.0f;

constexpr int kSeqOff = 0;
constexpr int kSeqHost = 1;
constexpr int kSeqFree = 2;

} // namespace drone

#endif // DRONE_CONSTANTS_H
