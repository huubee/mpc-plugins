// parameters.h - parameter order for Drone.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Order is permanent once a project has saved the plugin. Append new
// parameters; do not reorder or rename ids. Parameter 0 is Level because the
// MPC nudges parameter 0 on every load.
//
// PR 2 appends the pitch-step sequencer after Scope Peak.
// PR 3 may append more scope parameters after that. Do not insert.

#ifndef DRONE_PARAMETERS_H
#define DRONE_PARAMETERS_H

#include "mpc_plugin.h"
#include "dsp/lfo.h"
#include "dsp/tempo.h"

#include "constants.h"

namespace drone {

enum Param : int {
    kLevel = 0,
    kDrone,
    kRoot,
    kSubLevel,
    kCutoff,
    kResonance,
    kAttack,
    kRelease,
    kWave,
    kWaveSrc,
    kWave1,
    kWave2,
    kWave3,
    kWave4,
    kWaveSync,
    kWaveRate,
    kWaveDiv,
    kWaveFade,
    kLfo1Shape,
    kLfo1Target,
    kLfo1Rate,
    kLfo1Div,
    kLfo1Depth,
    kLfo2Shape,
    kLfo2Target,
    kLfo2Rate,
    kLfo2Div,
    kLfo2Depth,
    kLfo3Shape,
    kLfo3Rate,
    kLfo3ToRate,
    kLfo3ToDepth,
    kLfo4Shape,
    kLfo4Rate,
    kLfo4ToRate,
    kLfo4ToDepth,
    kModSync,
    kScope,
    kScope1,
    kScope2,
    kScope3,
    kScope4,
    kScope5,
    kScope6,
    kScope7,
    kScope8,
    kScopePeak,
    kSeqMode,
    kSeqSteps,
    kSeqDiv,
    kStep1,
    kStep2,
    kStep3,
    kStep4,
    kStep5,
    kStep6,
    kStep7,
    kStep8,
    kGlide,
    kNumParams
};

inline mpc::Param displayParam(const char* id, const char* name, float min, float max, float def)
{
    mpc::Param p = mpc::floatParam(id, name, min, max, def, "", 2);
    p.automatable = false;
    return p;
}

inline void addParameters(mpc::Plugin& plugin)
{
    using namespace mpc;
    const std::vector<std::string> waves = {"Sine", "Triangle", "Saw", "Square"};
    const std::vector<std::string> slots = {"Sine", "Triangle", "Saw", "Square", "Skip"};
    const std::vector<std::string> shapes = dsp::LFO::shapeNames();

    const int level = plugin.addParam(floatParam(
        "level", "Level", kLevelMinDb, kLevelMaxDb, kDefaultLevelDb, "dB", 1));
    const int drone = plugin.addParam(choiceParam("drone", "Drone", {"Free", "MIDI"}, kDroneFree));
    const int root = plugin.addParam(intParam("root", "Root", kRootMin, kRootMax, kDefaultRoot));
    const int sub = plugin.addParam(floatParam(
        "sub", "Sub Level", 0.0f, kPercentMax, kDefaultSubLevel, "%", 0));
    const int cutoff = plugin.addParam(logParam(
        "cutoff", "Cutoff", kCutoffMinHz, kCutoffMaxHz, kDefaultCutoffHz, "Hz", 0));
    const int reso = plugin.addParam(floatParam(
        "reso", "Resonance", 0.0f, kPercentMax, kDefaultResonance, "%", 0));
    const int attack = plugin.addParam(logParam(
        "attack", "Attack", kAttackMinMs, kAttackMaxMs, kDefaultAttackMs, "ms", 0));
    const int release = plugin.addParam(logParam(
        "release", "Release", kReleaseMinMs, kReleaseMaxMs, kDefaultReleaseMs, "ms", 0));

    const int wave = plugin.addParam(choiceParam("wave", "Wave", waves, 0));
    const int waveSrc = plugin.addParam(choiceParam(
        "wavesrc", "Wave Src", {"Manual", "Wave LFO", "LFO 1", "LFO 2"}, kWaveSrcManual));
    const int wave1 = plugin.addParam(choiceParam("wave1", "Wave 1", slots, 0));
    const int wave2 = plugin.addParam(choiceParam("wave2", "Wave 2", slots, 2));
    const int wave3 = plugin.addParam(choiceParam("wave3", "Wave 3", slots, 3));
    const int wave4 = plugin.addParam(choiceParam("wave4", "Wave 4", slots, kSkipChoice));
    const int waveSync = plugin.addParam(choiceParam("wavesync", "Wave Sync", {"Off", "On"}, kSyncOff));
    const int waveRate = plugin.addParam(logParam(
        "waverate", "Wave Rate", kWaveRateMinHz, kWaveRateMaxHz, kDefaultWaveRateHz, "Hz", 2));
    const int waveDiv = plugin.addParam(choiceParam(
        "wavediv", "Wave Div", dsp::divisionNames(), dsp::kDivisionBar));
    const int waveFade = plugin.addParam(floatParam(
        "wavefade", "Wave Fade", 0.0f, kPercentMax, kDefaultWaveFade, "%", 0));

    const int l1s = plugin.addParam(choiceParam("l1shp", "LFO1 Shape", shapes, 0));
    const int l1t = plugin.addParam(choiceParam(
        "l1tgt", "LFO1 Dest", {"Pitch", "Filter", "Amp"}, kLfoTargetFilter));
    const int l1r = plugin.addParam(logParam(
        "l1rate", "LFO1 Rate", kLfoRateMinHz, kLfoRateMaxHz, kDefaultLfo1RateHz, "Hz", 2));
    const int l1d = plugin.addParam(choiceParam(
        "l1div", "LFO1 Div", dsp::divisionNames(), dsp::kDivisionQuarter));
    const int l1p = plugin.addParam(floatParam(
        "l1dep", "LFO1 Depth", 0.0f, kLfoDepthMax, kDefaultLfo1Depth, "%", 0));

    const int l2s = plugin.addParam(choiceParam("l2shp", "LFO2 Shape", shapes, 0));
    const int l2t = plugin.addParam(choiceParam(
        "l2tgt", "LFO2 Dest", {"Pitch", "Filter", "Amp"}, kLfoTargetAmp));
    const int l2r = plugin.addParam(logParam(
        "l2rate", "LFO2 Rate", kLfoRateMinHz, kLfoRateMaxHz, kDefaultLfo2RateHz, "Hz", 2));
    const int l2d = plugin.addParam(choiceParam(
        "l2div", "LFO2 Div", dsp::divisionNames(), dsp::kDivisionHalf));
    const int l2p = plugin.addParam(floatParam(
        "l2dep", "LFO2 Depth", 0.0f, kLfoDepthMax, kDefaultLfo2Depth, "%", 0));

    const int l3s = plugin.addParam(choiceParam("l3shp", "LFO3 Shape", shapes, 0));
    const int l3r = plugin.addParam(logParam(
        "l3rate", "LFO3 Rate", kLfoRateMinHz, kLfoRateMaxHz, kDefaultLfo3RateHz, "Hz", 2));
    const int l3a = plugin.addParam(floatParam(
        "l3rateamt", "LFO3>Rate", -kMetaAmountMax, kMetaAmountMax, 0.0f, "%", 0));
    const int l3b = plugin.addParam(floatParam(
        "l3depamt", "LFO3>Dep", -kMetaAmountMax, kMetaAmountMax, 0.0f, "%", 0));

    const int l4s = plugin.addParam(choiceParam("l4shp", "LFO4 Shape", shapes, 0));
    const int l4r = plugin.addParam(logParam(
        "l4rate", "LFO4 Rate", kLfoRateMinHz, kLfoRateMaxHz, kDefaultLfo4RateHz, "Hz", 2));
    const int l4a = plugin.addParam(floatParam(
        "l4rateamt", "LFO4>Rate", -kMetaAmountMax, kMetaAmountMax, 0.0f, "%", 0));
    const int l4b = plugin.addParam(floatParam(
        "l4depamt", "LFO4>Dep", -kMetaAmountMax, kMetaAmountMax, 0.0f, "%", 0));

    const int modSync = plugin.addParam(choiceParam("modsync", "Mod Sync", {"Off", "On"}, kSyncOff));
    const int scope = plugin.addParam(boolParam("scope", "Scope", false));
    const int s1 = plugin.addParam(displayParam("scope1", "Scope 1", -1.0f, 1.0f, 0.0f));
    const int s2 = plugin.addParam(displayParam("scope2", "Scope 2", -1.0f, 1.0f, 0.0f));
    const int s3 = plugin.addParam(displayParam("scope3", "Scope 3", -1.0f, 1.0f, 0.0f));
    const int s4 = plugin.addParam(displayParam("scope4", "Scope 4", -1.0f, 1.0f, 0.0f));
    const int s5 = plugin.addParam(displayParam("scope5", "Scope 5", -1.0f, 1.0f, 0.0f));
    const int s6 = plugin.addParam(displayParam("scope6", "Scope 6", -1.0f, 1.0f, 0.0f));
    const int s7 = plugin.addParam(displayParam("scope7", "Scope 7", -1.0f, 1.0f, 0.0f));
    const int s8 = plugin.addParam(displayParam("scope8", "Scope 8", -1.0f, 1.0f, 0.0f));
    const int speak = plugin.addParam(displayParam("scopepk", "Scope Peak", 0.0f, 1.0f, 0.0f));

    const int seqMode = plugin.addParam(choiceParam("seqmode", "Seq Mode", {"Off", "Host", "Free"}, kSeqOff));
    const int seqSteps = plugin.addParam(intParam("seqsteps", "Seq Steps", kSeqStepsMin, kSeqStepsMax, kDefaultSeqSteps));
    const int seqDiv = plugin.addParam(choiceParam(
        "seqdiv", "Seq Div", dsp::divisionNames(), dsp::kDivisionQuarter));
    const int step1 = plugin.addParam(intParam("step1", "Step 1", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step2 = plugin.addParam(intParam("step2", "Step 2", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step3 = plugin.addParam(intParam("step3", "Step 3", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step4 = plugin.addParam(intParam("step4", "Step 4", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step5 = plugin.addParam(intParam("step5", "Step 5", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step6 = plugin.addParam(intParam("step6", "Step 6", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step7 = plugin.addParam(intParam("step7", "Step 7", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int step8 = plugin.addParam(intParam("step8", "Step 8", kSeqSemitoneMin, kSeqSemitoneMax, kDefaultSeqStep, "st"));
    const int glide = plugin.addParam(floatParam(
        "glide", "Glide", kGlideMinMs, kGlideMaxMs, kDefaultGlideMs, "ms", 0, kGlideSkew));

    const bool order = level == kLevel && drone == kDrone && root == kRoot && sub == kSubLevel
        && cutoff == kCutoff && reso == kResonance && attack == kAttack && release == kRelease
        && wave == kWave && waveSrc == kWaveSrc && wave1 == kWave1 && wave2 == kWave2
        && wave3 == kWave3 && wave4 == kWave4 && waveSync == kWaveSync && waveRate == kWaveRate
        && waveDiv == kWaveDiv && waveFade == kWaveFade
        && l1s == kLfo1Shape && l1t == kLfo1Target && l1r == kLfo1Rate && l1d == kLfo1Div && l1p == kLfo1Depth
        && l2s == kLfo2Shape && l2t == kLfo2Target && l2r == kLfo2Rate && l2d == kLfo2Div && l2p == kLfo2Depth
        && l3s == kLfo3Shape && l3r == kLfo3Rate && l3a == kLfo3ToRate && l3b == kLfo3ToDepth
        && l4s == kLfo4Shape && l4r == kLfo4Rate && l4a == kLfo4ToRate && l4b == kLfo4ToDepth
        && modSync == kModSync && scope == kScope
        && s1 == kScope1 && s2 == kScope2 && s3 == kScope3 && s4 == kScope4
        && s5 == kScope5 && s6 == kScope6 && s7 == kScope7 && s8 == kScope8
        && speak == kScopePeak && seqMode == kSeqMode && seqSteps == kSeqSteps && seqDiv == kSeqDiv
        && step1 == kStep1 && step2 == kStep2 && step3 == kStep3 && step4 == kStep4
        && step5 == kStep5 && step6 == kStep6 && step7 == kStep7 && step8 == kStep8
        && glide == kGlide && plugin.numParams() == kNumParams;
    if (!order) mpc::log("Drone: parameter order does not match Param");
}

} // namespace drone

#endif // DRONE_PARAMETERS_H
