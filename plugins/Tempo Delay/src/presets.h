// presets.h - factory programs for Tempo Delay.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Values are plain (dB, choice index, ms, percent, Hz), in Param order.
// Program 0 is the load default, including on an MPC Sample for any
// parameter that is not on a Knob FX knob.

#ifndef TEMPO_DELAY_PRESETS_H
#define TEMPO_DELAY_PRESETS_H

#include "mpc_plugin.h"
#include "dsp/tempo.h"

#include <cstring>
#include <vector>

#include "constants.h"
#include "parameters.h"

namespace tempo_delay {

struct PresetValues {
    float levelDb;
    float sync;
    float division;
    float timeMs;
    float feedback;
    float lowHz;
    float highHz;
    float ping;
    float mix;
    float tape;
    float wobble;
    float wowHz;
};

static_assert(sizeof(PresetValues) / sizeof(float) == kNumParams,
              "PresetValues must have one float per parameter");

inline std::vector<float> toPlain(const PresetValues& preset)
{
    std::vector<float> values(kNumParams, 0.0f);
    values[kLevel] = preset.levelDb;
    values[kSync] = preset.sync;
    values[kDivision] = preset.division;
    values[kTime] = preset.timeMs;
    values[kFeedback] = preset.feedback;
    values[kLowCut] = preset.lowHz;
    values[kHighCut] = preset.highHz;
    values[kPingPong] = preset.ping;
    values[kMix] = preset.mix;
    values[kTape] = preset.tape;
    values[kWobble] = preset.wobble;
    values[kWowRate] = preset.wowHz;
    return values;
}

inline void addFactoryPresets(mpc::Plugin& plugin)
{
    using mpc::dsp::kDivisionEighth;
    using mpc::dsp::kDivisionHalf;
    using mpc::dsp::kDivisionQuarter;

    if (std::strcmp(mpc::dsp::divisionName(kDivEighthTriplet), "1/8T") != 0
        || std::strcmp(mpc::dsp::divisionName(kDivEighthDotted), "1/8D") != 0
        || std::strcmp(mpc::dsp::divisionName(kDivQuarterDotted), "1/4D") != 0)
        mpc::log("Tempo Delay: note-division table changed; update preset indices");

    const float on = (float)kSyncOn;
    const float off = (float)kSyncOff;

    // Synced 1/8, moderate feedback, ping-pong, tape and wobble off.
    plugin.addProgram("Init", toPlain({
        kDefaultLevelDb, on, (float)kDivisionEighth, kDefaultTimeMs,
        kDefaultFeedback, kDefaultLowHz, kDefaultHighHz, kPingOn,
        kDefaultMix, 0.0f, 0.0f, kDefaultWowHz}));

    // Free 110 ms, short feedback, no ping-pong, a little tape.
    plugin.addProgram("Slapback", toPlain({
        kDefaultLevelDb, off, (float)kDivisionEighth, 110.0f,
        15.0f, 80.0f, 8000.0f, kPingOff,
        30.0f, 25.0f, 8.0f, kDefaultWowHz}));

    // Dotted 1/8, the usual rhythmic echo.
    plugin.addProgram("Dotted 8th", toPlain({
        kDefaultLevelDb, on, (float)kDivEighthDotted, kDefaultTimeMs,
        42.0f, kDefaultLowHz, kDefaultHighHz, kPingOn,
        34.0f, 0.0f, 0.0f, kDefaultWowHz}));

    // 1/8 triplet, straight ping-pong.
    plugin.addProgram("Triplet", toPlain({
        kDefaultLevelDb, on, (float)kDivEighthTriplet, kDefaultTimeMs,
        36.0f, 100.0f, 7000.0f, kPingOn,
        32.0f, 0.0f, 0.0f, kDefaultWowHz}));

    // Quarter-note ping-pong, slightly darker.
    plugin.addProgram("Quarter", toPlain({
        kDefaultLevelDb, on, (float)kDivisionQuarter, kDefaultTimeMs,
        48.0f, 140.0f, 5000.0f, kPingOn,
        38.0f, 10.0f, 0.0f, kDefaultWowHz}));

    // Dotted quarter, high feedback, narrow band, some tape.
    plugin.addProgram("Dub Echo", toPlain({
        kDefaultLevelDb, on, (float)kDivQuarterDotted, kDefaultTimeMs,
        68.0f, 180.0f, 2200.0f, kPingOn,
        40.0f, 40.0f, 12.0f, 0.35f}));

    // Eighth note with obvious tape drive and wow.
    plugin.addProgram("Tape Wow", toPlain({
        kDefaultLevelDb, on, (float)kDivisionEighth, kDefaultTimeMs,
        45.0f, 90.0f, 4500.0f, kPingOn,
        36.0f, 55.0f, 60.0f, 0.35f}));

    // Half note, long repeats, light tape and wobble.
    plugin.addProgram("Long Throw", toPlain({
        kDefaultLevelDb, on, (float)kDivisionHalf, kDefaultTimeMs,
        62.0f, 90.0f, 7000.0f, kPingOn,
        42.0f, 15.0f, 10.0f, 0.30f}));
}

} // namespace tempo_delay

#endif // TEMPO_DELAY_PRESETS_H
