// Drone.cpp - mono drone instrument for Akai MPC.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Signal flow: morphing oscillator plus optional sub, SVF low-pass, soft
// attack/release, then Level. MIDI notes transpose Root relative to middle C.
// Four LFOs run at control rate. The pitch sequencer steps Root in Host or Free
// mode and glides in semitones. The SCOPE page shows one static cycle of the
// current wave settings. The MPC redraws those values when the page is reopened.
//
// Parameter 0 is Level. The host nudges it on every load; nothing else happens.

#include "mpc_plugin.h"
#include "dsp/math.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>

#include "constants.h"
#include "engine.h"
#include "parameters.h"
#include "presets.h"

namespace {

void writeShort(std::string& out, const char* text)
{
    char buf[drone::kValueTextMax + 1];
    int n = 0;
    if (text != nullptr) {
        while (text[n] != '\0' && n < drone::kValueTextMax) {
            buf[n] = text[n];
            ++n;
        }
    }
    buf[n] = '\0';
    out.assign(buf, buf + n);
}

void writeNoteName(char* buf, int size, int note)
{
    static const char* names[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int clamped = note < 0 ? 0 : (note > 127 ? 127 : note);
    std::snprintf(buf, (size_t)size, "%s%d", names[clamped % 12], clamped / 12 - 1);
}

} // namespace

class Drone : public mpc::Plugin {
public:
    Drone() : mpc::Plugin(makeInfo())
    {
        drone::addParameters(*this);
        drone::addFactoryPresets(*this);
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sampleRate_ = sampleRate;
        engine_.prepare(sampleRate);
        engine_.reset(targetsFor(drone::kFallbackBpm, false, false, 0.0));
        scopeDirty_.store(true, std::memory_order_relaxed);
    }

    void reset() override
    {
        engine_.reset(targetsFor(drone::kFallbackBpm, false, false, 0.0));
        // A state load restores the saved display values, then reset() runs
        // before the next block. Leave those values in place until a relevant
        // parameter actually changes.
        scopeDirty_.store(false, std::memory_order_relaxed);
    }

    void parameterChanged(int index, float /*plainValue*/) override
    {
        if (drone::scopePreviewParam(index))
            scopeDirty_.store(true, std::memory_order_relaxed);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        if (ctx.outputs == nullptr || ctx.outputs[0] == nullptr || ctx.numFrames <= 0) return;
        const double bpm = ctx.transport.bpm > 1.0 ? ctx.transport.bpm : drone::kFallbackBpm;
        engine_.beginBlock(targetsFor(bpm, ctx.transport.playing, ctx.transport.ppqValid, ctx.transport.ppqPos),
                           bpm, ctx.transport.playing, ctx.transport.ppqValid, ctx.transport.ppqPos);

        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        int frame = 0;
        int midiIndex = 0;
        while (frame < ctx.numFrames) {
            while (midiIndex < ctx.numMidiEvents && ctx.midi[midiIndex].sampleOffset <= frame) {
                engine_.handleMidi(ctx.midi[midiIndex], engine_.droneMode());
                ++midiIndex;
            }
            int segmentEnd = ctx.numFrames;
            if (midiIndex < ctx.numMidiEvents)
                segmentEnd = mpc::clamp(ctx.midi[midiIndex].sampleOffset, frame + 1, ctx.numFrames);
            for (int i = frame; i < segmentEnd; ++i) {
                const float sample = engine_.processSample();
                outL[i] = sample;
                if (outR) outR[i] = sample;
            }
            frame = segmentEnd;
        }

        if (scopeDirty_.exchange(false, std::memory_order_relaxed))
            engine_.publishScope(*this);
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        char buf[drone::kFormatScratch] = {};
        switch (static_cast<drone::Param>(index)) {
            case drone::kLevel:
                if (std::fabs(plain) < drone::kLevelDisplayZero) plain = 0.0f;
                std::snprintf(buf, sizeof(buf), "%.1f", (double)plain);
                break;
            case drone::kRoot:
                writeNoteName(buf, (int)sizeof(buf), (int)std::lround(plain));
                break;
            case drone::kStep1:
            case drone::kStep2:
            case drone::kStep3:
            case drone::kStep4:
            case drone::kStep5:
            case drone::kStep6:
            case drone::kStep7:
            case drone::kStep8:
                std::snprintf(buf, sizeof(buf), "%+d", (int)std::lround(plain));
                break;
            case drone::kGlide:
                // The skin already shows the ms unit, so the value text stays numeric.
                std::snprintf(buf, sizeof(buf), "%.0f", (double)plain);
                break;
            case drone::kWaveRate:
            case drone::kLfo1Rate:
            case drone::kLfo2Rate:
            case drone::kLfo3Rate:
            case drone::kLfo4Rate:
                std::snprintf(buf, sizeof(buf), "%.2f", (double)plain);
                break;
            case drone::kScope:
                std::snprintf(buf, sizeof(buf), "%s", plain >= drone::kHalf ? "On" : "Off");
                break;
            case drone::kNumParams:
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
        info.name = "Drone";
        info.vendor = "Hubèrt";
        info.uniqueId = MPC_FOURCC('H', 't', 'H', 'u');
        info.version = drone::kUidVersion;
        info.isInstrument = true;
        info.numInputs = 0;
        info.numOutputs = 2;
        info.tailSamples = 0;
        return info;
    }

    drone::EngineTargets targetsFor(double bpm, bool playing, bool ppqValid, double ppqPos) const
    {
        using namespace drone;
        (void)bpm;
        (void)playing;
        (void)ppqValid;
        (void)ppqPos;
        EngineTargets t;
        t.droneMode = getInt(kDrone);
        t.root = getInt(kRoot);
        t.sub = get(kSubLevel) * kPercentToUnit;
        t.cutoff = get(kCutoff);
        t.reso = get(kResonance) * kPercentToUnit;
        t.attackMs = get(kAttack);
        t.releaseMs = get(kRelease);
        t.levelGain = mpc::dsp::dbToGain(get(kLevel));
        t.wave = getInt(kWave);
        t.waveSrc = getInt(kWaveSrc);
        t.slots[0] = getInt(kWave1);
        t.slots[1] = getInt(kWave2);
        t.slots[2] = getInt(kWave3);
        t.slots[3] = getInt(kWave4);
        t.waveSync = getInt(kWaveSync) == kSyncOn;
        t.waveRate = get(kWaveRate);
        t.waveDiv = getInt(kWaveDiv);
        t.waveFade = get(kWaveFade);
        t.lfoShape[0] = getInt(kLfo1Shape);
        t.lfoShape[1] = getInt(kLfo2Shape);
        t.lfoShape[2] = getInt(kLfo3Shape);
        t.lfoShape[3] = getInt(kLfo4Shape);
        t.lfoTarget[0] = getInt(kLfo1Target);
        t.lfoTarget[1] = getInt(kLfo2Target);
        t.lfoRate[0] = get(kLfo1Rate);
        t.lfoRate[1] = get(kLfo2Rate);
        t.lfoRate[2] = get(kLfo3Rate);
        t.lfoRate[3] = get(kLfo4Rate);
        t.lfoDiv[0] = getInt(kLfo1Div);
        t.lfoDiv[1] = getInt(kLfo2Div);
        t.lfoDepth[0] = get(kLfo1Depth);
        t.lfoDepth[1] = get(kLfo2Depth);
        t.metaRate[0] = get(kLfo3ToRate);
        t.metaDepth[0] = get(kLfo3ToDepth);
        t.metaRate[1] = get(kLfo4ToRate);
        t.metaDepth[1] = get(kLfo4ToDepth);
        t.modSync = getInt(kModSync) == kSyncOn;
        t.scopeOn = getBool(kScope);
        t.seqMode = getInt(kSeqMode);
        t.seqSteps = getInt(kSeqSteps);
        t.seqDiv = getInt(kSeqDiv);
        t.seqStep[0] = getInt(kStep1);
        t.seqStep[1] = getInt(kStep2);
        t.seqStep[2] = getInt(kStep3);
        t.seqStep[3] = getInt(kStep4);
        t.seqStep[4] = getInt(kStep5);
        t.seqStep[5] = getInt(kStep6);
        t.seqStep[6] = getInt(kStep7);
        t.seqStep[7] = getInt(kStep8);
        t.glideMs = get(kGlide);
        return t;
    }

    drone::Engine engine_;
    std::atomic<bool> scopeDirty_ {true};
    double sampleRate_ = 44100.0;
};

MPC_PLUGIN_ENTRY(Drone)
