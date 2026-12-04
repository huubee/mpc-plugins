// parameters.h - parameter order for Tempo Delay.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Order is permanent once a project has saved the plugin. Append new
// parameters; do not reorder or rename ids. Parameter 0 is Level because the
// MPC nudges parameter 0 on every load and that nudge must stay harmless.

#ifndef TEMPO_DELAY_PARAMETERS_H
#define TEMPO_DELAY_PARAMETERS_H

#include "mpc_plugin.h"
#include "dsp/tempo.h"

#include "constants.h"

namespace tempo_delay {

enum Param : int {
    kLevel = 0,
    kSync,
    kDivision,
    kTime,
    kFeedback,
    kLowCut,
    kHighCut,
    kPingPong,
    kMix,
    kTape,
    kWobble,
    kWowRate,
    kNumParams
};

inline void addParameters(mpc::Plugin& plugin)
{
    using namespace mpc;
    const int level = plugin.addParam(floatParam(
        "level", "Level", kLevelMinDb, kLevelMaxDb, kDefaultLevelDb, "dB", 1));
    const int sync = plugin.addParam(choiceParam(
        "sync", "Sync", {"Off", "On"}, kSyncOn));
    const int division = plugin.addParam(choiceParam(
        "div", "Division", dsp::divisionNames(), dsp::kDivisionEighth));
    const int time = plugin.addParam(logParam(
        "time", "Time", kTimeMinMs, kTimeMaxMs, kDefaultTimeMs, "ms", 0));
    const int feedback = plugin.addParam(floatParam(
        "fb", "Feedback", 0.0f, kPercentMax, kDefaultFeedback, "%", 0));
    const int lowCut = plugin.addParam(logParam(
        "lowcut", "Low Cut", kLowCutMinHz, kLowCutMaxHz, kDefaultLowHz, "Hz", 0));
    const int highCut = plugin.addParam(logParam(
        "highcut", "High Cut", kHighCutMinHz, kHighCutMaxHz, kDefaultHighHz, "Hz", 0));
    const int ping = plugin.addParam(boolParam("pingpong", "Ping Pong", true));
    const int mix = plugin.addParam(floatParam(
        "mix", "Mix", 0.0f, kPercentMax, kDefaultMix, "%", 0));
    const int tape = plugin.addParam(floatParam(
        "tape", "Tape", 0.0f, kPercentMax, 0.0f, "%", 0));
    const int wobble = plugin.addParam(floatParam(
        "wobble", "Wobble", 0.0f, kPercentMax, 0.0f, "%", 0));
    const int wow = plugin.addParam(logParam(
        "wow", "Wow Rate", kWowMinHz, kWowMaxHz, kDefaultWowHz, "Hz", 2));

    const bool order = level == kLevel && sync == kSync && division == kDivision
        && time == kTime && feedback == kFeedback && lowCut == kLowCut
        && highCut == kHighCut && ping == kPingPong && mix == kMix
        && tape == kTape && wobble == kWobble && wow == kWowRate
        && plugin.numParams() == kNumParams;
    if (!order) mpc::log("Tempo Delay: parameter order does not match Param");
}

} // namespace tempo_delay

#endif // TEMPO_DELAY_PARAMETERS_H
