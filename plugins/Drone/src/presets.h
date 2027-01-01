// presets.h - factory programs for Drone.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Program 0 is the load default. Values start from the parameter defaults so
// a later appended parameter does not have to rewrite every list by hand.

#ifndef DRONE_PRESETS_H
#define DRONE_PRESETS_H

#include "mpc_plugin.h"
#include "dsp/tempo.h"

#include <utility>
#include <vector>

#include "constants.h"
#include "parameters.h"

namespace drone {

inline std::vector<float> defaultsOf(mpc::Plugin& plugin)
{
    std::vector<float> values((size_t)plugin.numParams(), 0.0f);
    for (int i = 0; i < plugin.numParams(); ++i) values[(size_t)i] = plugin.param(i).def;
    return values;
}

inline void apply(std::vector<float>& values, std::initializer_list<std::pair<int, float>> overrides)
{
    for (const auto& item : overrides) values[(size_t)item.first] = item.second;
}

inline void addFactoryPresets(mpc::Plugin& plugin)
{
    auto program = [&](const char* name, std::initializer_list<std::pair<int, float>> overrides) {
        std::vector<float> values = defaultsOf(plugin);
        apply(values, overrides);
        plugin.addProgram(name, std::move(values));
    };

    program("Init", {});
    program("Soft Sine", {{kCutoff, 900.0f}, {kAttack, 400.0f}, {kRelease, 800.0f}, {kLfo1Depth, 20.0f}});
    program("Wave Cycle", {
        {kWaveSrc, (float)kWaveSrcWaveLfo}, {kWave1, 0.0f}, {kWave2, 2.0f},
        {kWave3, 3.0f}, {kWave4, 1.0f}, {kWaveRate, 0.4f}, {kWaveFade, 50.0f}});
    program("Filter Swim", {
        {kWave, 2.0f}, {kCutoff, 700.0f}, {kLfo1Target, (float)kLfoTargetFilter},
        {kLfo1Depth, 70.0f}, {kLfo1Rate, 0.22f}, {kLfo3ToRate, 40.0f}});
    program("Amp Pulse", {
        {kLfo2Target, (float)kLfoTargetAmp}, {kLfo2Depth, 80.0f}, {kLfo2Rate, 2.0f},
        {kLfo4ToDepth, 50.0f}});
    program("Sub Drone", {{kSubLevel, 70.0f}, {kRoot, 28.0f}, {kCutoff, 600.0f}, {kWave, 0.0f}});
    program("Step Fifths", {
        {kSeqMode, (float)kSeqHost}, {kSeqSteps, 4.0f}, {kSeqDiv, (float)mpc::dsp::kDivisionQuarter},
        {kStep1, 0.0f}, {kStep2, 7.0f}, {kStep3, 5.0f}, {kStep4, 0.0f}, {kGlide, 80.0f}});
    program("Free Glide", {
        {kSeqMode, (float)kSeqFree}, {kSeqSteps, 8.0f}, {kSeqDiv, (float)mpc::dsp::kDivisionEighth},
        {kStep1, 0.0f}, {kStep2, 3.0f}, {kStep3, 7.0f}, {kStep4, 10.0f},
        {kStep5, 7.0f}, {kStep6, 3.0f}, {kStep7, 0.0f}, {kStep8, -5.0f},
        {kGlide, 180.0f}, {kWave, 1.0f}, {kCutoff, 1200.0f}});
}

} // namespace drone

#endif // DRONE_PRESETS_H
