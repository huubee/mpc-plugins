// waves.h - four ordered waveform slots, optionally stepped by an LFO.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Skip removes a slot. If every slot is Skip, the manual Wave is used.
// The dedicated Wave LFO uses a rising 0..1 phase. The SDK saw LFO falls
// from +1 to -1, so it is not used as the slot clock. Driving from LFO 1
// or 2 maps that bipolar output onto the active slots. The Wave parameter
// itself is never overwritten.

#ifndef DRONE_WAVES_H
#define DRONE_WAVES_H

#include <cmath>

#include "dsp/math.h"
#include "dsp/tempo.h"

#include "constants.h"

namespace drone {

struct WaveScan {
    int waveA = 0;
    int waveB = 0;
    float mix = 0.0f;
};

class WaveMorph
{
public:
    void setSampleRate(double sr) { sr_ = sr > 1.0 ? sr : 1.0; }

    void reset()
    {
        phase_ = 0.0;
    }

    void setRate(bool sync, float hz, int division, double bpm)
    {
        // The morph clock is stepped once per control tick, and the increment
        // is still computed from the audio sample rate. That keeps existing
        // presets at their current heard speed. Phase is double so a 0.01 Hz
        // knob setting does not stall.
        const float rate = sync
            ? mpc::dsp::beatsToHz(mpc::dsp::divisionBeats(division), bpm)
            : clampRateHz(hz, kWaveRateMinHz, kWaveRateMaxHz);
        double inc = (rate > 0.0f && sr_ > 0.0) ? ((double)rate / sr_) : 0.0;
        if (inc > 0.5) inc = 0.5;
        if (inc < 0.0) inc = 0.0;
        inc_ = inc;
        beats_ = sync ? mpc::dsp::divisionBeats(division) : 0.0f;
    }

    void syncToPpq(double ppqPos)
    {
        if (beats_ > 0.0f) phase_ = (double)mpc::dsp::ppqPhase(ppqPos, beats_);
    }

    WaveScan scan(int source, int manualWave, const int slots[kWaveSlotCount],
                  float fadePercent, float lfo1, float lfo2)
    {
        int active[kWaveSlotCount];
        int count = 0;
        for (int i = 0; i < kWaveSlotCount; ++i) {
            if (slots[i] != kSkipChoice) active[count++] = mpc::dsp::clamp(slots[i], 0, kWaveChoiceCount - 1);
        }

        WaveScan out;
        if (source == kWaveSrcManual || count == 0) {
            out.waveA = mpc::dsp::clamp(manualWave, 0, kWaveChoiceCount - 1);
            out.waveB = out.waveA;
            out.mix = 0.0f;
            advanceOwnClock(source);
            return out;
        }

        float pos = 0.0f;
        if (source == kWaveSrcWaveLfo) {
            pos = (float)phase_;
            advancePhase();
        } else if (source == kWaveSrcLfo1) {
            pos = mpc::dsp::clamp(0.5f * (lfo1 + 1.0f), 0.0f, 0.999f);
        } else {
            pos = mpc::dsp::clamp(0.5f * (lfo2 + 1.0f), 0.0f, 0.999f);
        }

        const float scaled = pos * (float)count;
        int index = (int)scaled;
        if (index >= count) index = count - 1;
        const float frac = scaled - (float)index;
        const int next = (index + 1) % count;
        float fade = fadePercent * kPercentToUnit;
        if (fade < kMinWaveFade) fade = kMinWaveFade;
        const float start = 1.0f - fade;
        float mix = 0.0f;
        if (frac > start) mix = (frac - start) / fade;

        out.waveA = active[index];
        out.waveB = active[next];
        out.mix = mix;
        return out;
    }

private:
    void advanceOwnClock(int source)
    {
        if (source != kWaveSrcWaveLfo) return;
        advancePhase();
    }

    void advancePhase()
    {
        phase_ += inc_;
        if (phase_ >= 1.0) phase_ -= std::floor(phase_);
    }

    double sr_ = kMpcSampleRate;
    double phase_ = 0.0;
    double inc_ = 0.0;
    float beats_ = 0.0f;
};

} // namespace drone

#endif // DRONE_WAVES_H
