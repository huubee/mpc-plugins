// TempoDelay.cpp - tempo-synced stereo delay for Akai MPC.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// An effect: 2 in / 2 out, no MIDI. Tempo comes from ctx.transport (the MPC
// does not send MIDI to effects). Sync chooses a note division, including
// dotted and triplet values from the SDK division table; Sync off uses Time
// in milliseconds. Feedback runs through low cut, high cut, an optional tape
// saturator and a soft clip. Wobble is a slow free-running wow on the delay
// time. Delay time, mix, feedback and level are smoothed so moves do not click.
//
// Parameter 0 is Level. The host nudges it on every load; nothing else happens.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/tempo.h"

#include <cstdio>
#include <string>

#include "constants.h"
#include "engine.h"
#include "parameters.h"
#include "presets.h"

namespace {

constexpr int kUidVersion = 1000;   // 1.0.0.0, matches plugin.json "1.0.0"
constexpr int kFormatScratch = 16;   // snprintf scratch; value text is then clipped to kValueTextMax

void writeShort(std::string& out, const char* text)
{
    char buf[tempo_delay::kValueTextMax + 1];
    int n = 0;
    if (text != nullptr) {
        while (text[n] != '\0' && n < tempo_delay::kValueTextMax) {
            buf[n] = text[n];
            ++n;
        }
    }
    buf[n] = '\0';
    out.assign(buf, buf + n);
}

} // namespace

class TempoDelay : public mpc::Plugin {
public:
    TempoDelay() : mpc::Plugin(makeInfo())
    {
        tempo_delay::addParameters(*this);
        tempo_delay::addFactoryPresets(*this);
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sampleRate_ = sampleRate;
        engine_.prepare(sampleRate);
        engine_.snap(targetsFor(tempo_delay::kFallbackBpm));
    }

    void reset() override
    {
        engine_.reset();
        engine_.snap(targetsFor(tempo_delay::kFallbackBpm));
    }

    void process(mpc::ProcessContext& ctx) override
    {
        if (ctx.outputs == nullptr || ctx.outputs[0] == nullptr || ctx.numFrames <= 0) return;
        const float* inL = (ctx.inputs != nullptr && ctx.numInputs > 0) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs != nullptr && ctx.numInputs > 1) ? ctx.inputs[1] : inL;
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        engine_.process(inL, inR, outL, outR, ctx.numFrames, targetsFor(ctx.transport.bpm));
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        char buf[kFormatScratch] = {};
        switch (static_cast<tempo_delay::Param>(index)) {
            case tempo_delay::kLevel:
                if (std::fabs(plain) < tempo_delay::kLevelDisplayZero) plain = 0.0f;
                std::snprintf(buf, sizeof(buf), "%.1f", (double)plain);
                break;
            case tempo_delay::kSync:
            case tempo_delay::kPingPong:
                std::snprintf(buf, sizeof(buf), "%s", plain >= tempo_delay::kHalf ? "On" : "Off");
                break;
            case tempo_delay::kDivision:
                std::snprintf(buf, sizeof(buf), "%s", mpc::dsp::divisionName((int)std::lround(plain)));
                break;
            case tempo_delay::kTime:
            case tempo_delay::kFeedback:
            case tempo_delay::kLowCut:
            case tempo_delay::kHighCut:
            case tempo_delay::kMix:
            case tempo_delay::kTape:
            case tempo_delay::kWobble:
                std::snprintf(buf, sizeof(buf), "%.0f", (double)plain);
                break;
            case tempo_delay::kWowRate:
                std::snprintf(buf, sizeof(buf), "%.2f", (double)plain);
                break;
            case tempo_delay::kNumParams:
                return false;
            default:
                return false;
        }
        writeShort(out, buf);
        return true;
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "Tempo Delay";
        info.vendor = "Hubèrt";
        info.uniqueId = MPC_FOURCC('H', '3', '4', 'J');
        info.version = kUidVersion;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.tailSamples = 0;   // depends on feedback
        return info;
    }

    tempo_delay::BlockTargets targetsFor(double bpm) const
    {
        using namespace tempo_delay;
        using namespace mpc::dsp;
        BlockTargets targets;
        const float ms = getInt(kSync) == kSyncOn
            ? beatsToSeconds(divisionBeats(getInt(kDivision)), bpm) * 1000.0f
            : get(kTime);
        const float maxDelay = (float)engine_.maxDelay();
        const float limit = maxDelay > kMinDelaySamples ? maxDelay : kMinDelaySamples;
        targets.delaySamples = clamp(msToSamples(ms, sampleRate_), kMinDelaySamples, limit);
        targets.feedback = get(kFeedback) * kPercentToUnit;
        targets.mix = get(kMix) * kPercentToUnit;
        targets.levelGain = dbToGain(get(kLevel));
        targets.lowHz = clamp(get(kLowCut), kLowCutMinHz, kLowCutMaxHz);
        targets.highHz = clamp(get(kHighCut), kHighCutMinHz, kHighCutMaxHz);
        const float nyquist = (float)(sampleRate_ * kMaxCutoffRatio);
        if (targets.highHz > nyquist) targets.highHz = nyquist;
        targets.tape = get(kTape) * kPercentToUnit;
        targets.wobble = get(kWobble) * kPercentToUnit;
        targets.wowHz = clamp(get(kWowRate), kWowMinHz, kWowMaxHz);
        targets.ping = getBool(kPingPong) ? kPingOn : kPingOff;
        return targets;
    }

    tempo_delay::Engine engine_;
    double sampleRate_ = 44100.0;
};

MPC_PLUGIN_ENTRY(TempoDelay)
