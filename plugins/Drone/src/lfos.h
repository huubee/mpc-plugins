// lfos.h - four control-rate LFOs. LFO 3 modulates LFO 1; LFO 4 modulates LFO 2.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// LFO 3 and 4 run first. Rate is scaled in octaves so a slow LFO stays slow.
// A synced LFO whose rate is being modulated keeps its own phase: syncToPpq
// every tick would overwrite that rate change. Depth is clamped after scaling.
// Phase and increment are double so a 0.01 Hz cycle does not stall or drift.

#ifndef DRONE_LFOS_H
#define DRONE_LFOS_H

#include <cmath>

#include "dsp/math.h"
#include "dsp/noise.h"
#include "dsp/tempo.h"

#include "constants.h"

namespace drone {

struct LfoOut {
    float lfo1 = 0.0f;
    float lfo2 = 0.0f;
    float depth1 = 0.0f;
    float depth2 = 0.0f;
};

class SlowLfo
{
public:
    void setSampleRate(double sr)
    {
        sr_ = sr > 1.0 ? sr : 1.0;
        setFrequency(hz_);
    }

    void setShape(int choiceIndex) { shape_ = mpc::dsp::clamp(choiceIndex, 0, 4); }

    void setFrequency(float hz)
    {
        hz_ = hz;
        double inc = (hz_ > 0.0f && sr_ > 0.0) ? ((double)hz_ / sr_) : 0.0;
        if (inc > 0.5) inc = 0.5;
        if (inc < 0.0) inc = 0.0;
        inc_ = inc;
    }

    void setTempoSync(double bpm, float beats)
    {
        setFrequency(mpc::dsp::beatsToHz(beats, bpm));
        beats_ = beats;
    }

    void syncToPpq(double ppqPos)
    {
        if (beats_ > 0.0f) phase_ = wrap01((double)mpc::dsp::ppqPhase(ppqPos, beats_) + offset_);
    }

    void reset(float phase01 = 0.0f)
    {
        phase_ = wrap01((double)phase01 + offset_);
        held_ = rng_.nextBipolar();
        last_ = 0.0f;
    }

    float process()
    {
        const float phase = (float)phase_;
        float y = 0.0f;
        switch (shape_) {
            case 0: y = mpc::dsp::fastSin01(phase); break;
            case 1: y = phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase; break;
            case 2: y = 1.0f - 2.0f * phase; break;
            case 3: y = phase < 0.5f ? 1.0f : -1.0f; break;
            case 4:
            default: y = held_; break;
        }
        phase_ += inc_;
        if (phase_ >= 1.0) {
            phase_ -= std::floor(phase_);
            held_ = rng_.nextBipolar();
        }
        last_ = y;
        return y;
    }

private:
    static double wrap01(double p)
    {
        p -= std::floor(p);
        if (p < 0.0) p += 1.0;
        if (p >= 1.0) p -= 1.0;
        return p;
    }

    int shape_ = 0;
    double sr_ = 44100.0;
    double inc_ = 1.0 / 44100.0;
    double phase_ = 0.0;
    double offset_ = 0.0;
    float hz_ = 1.0f;
    float beats_ = 0.0f;
    float held_ = 0.0f;
    float last_ = 0.0f;
    mpc::dsp::Xorshift32 rng_{0xC0FFEEu};
};

class LfoBank
{
public:
    void prepare(double sampleRate)
    {
        // One LFO step per control tick, so the stored Hz still matches the knob.
        const double ctrlSr = sampleRate / (double)kCtrlInterval;
        for (int i = 0; i < 4; ++i) lfo_[i].setSampleRate(ctrlSr);
    }

    void reset()
    {
        for (int i = 0; i < 4; ++i) lfo_[i].reset();
    }

    LfoOut tick(int shape1, int shape2, int shape3, int shape4,
                bool sync, float rate1, float rate2, float rate3, float rate4,
                int div1, int div2, float depth1, float depth2,
                float l3ToRate, float l3ToDepth, float l4ToRate, float l4ToDepth,
                double bpm, bool playing, bool ppqValid, double ppqPos)
    {
        lfo_[2].setShape(shape3);
        lfo_[3].setShape(shape4);
        lfo_[2].setFrequency(clampRateHz(rate3, kLfoRateMinHz, kLfoRateMaxHz));
        lfo_[3].setFrequency(clampRateHz(rate4, kLfoRateMinHz, kLfoRateMaxHz));
        const float m3 = lfo_[2].process();
        const float m4 = lfo_[3].process();

        const float rateScale1 = std::pow(2.0f, m3 * (l3ToRate * kPercentToUnit) * kMetaRateOctaves);
        const float rateScale2 = std::pow(2.0f, m4 * (l4ToRate * kPercentToUnit) * kMetaRateOctaves);
        depth1 = mpc::dsp::clamp(depth1 * (1.0f + m3 * l3ToDepth * kPercentToUnit), 0.0f, kLfoDepthMax);
        depth2 = mpc::dsp::clamp(depth2 * (1.0f + m4 * l4ToDepth * kPercentToUnit), 0.0f, kLfoDepthMax);

        lfo_[0].setShape(shape1);
        lfo_[1].setShape(shape2);
        applyVoiceLfo(0, sync, clampRateHz(rate1 * rateScale1, kLfoModRateMinHz, kLfoModRateMaxHz),
                      div1, bpm, playing, ppqValid, ppqPos, l3ToRate != 0.0f);
        applyVoiceLfo(1, sync, clampRateHz(rate2 * rateScale2, kLfoModRateMinHz, kLfoModRateMaxHz),
                      div2, bpm, playing, ppqValid, ppqPos, l4ToRate != 0.0f);

        LfoOut out;
        out.lfo1 = lfo_[0].process();
        out.lfo2 = lfo_[1].process();
        out.depth1 = depth1 * kPercentToUnit;
        out.depth2 = depth2 * kPercentToUnit;
        return out;
    }

private:
    void applyVoiceLfo(int index, bool sync, float hz, int div, double bpm,
                       bool playing, bool ppqValid, double ppqPos, bool rateModulated)
    {
        if (sync) {
            lfo_[index].setTempoSync(bpm, mpc::dsp::divisionBeats(div));
            if (rateModulated) lfo_[index].setFrequency(hz);
            else if (playing && ppqValid) lfo_[index].syncToPpq(ppqPos);
        } else {
            lfo_[index].setFrequency(hz);
        }
    }

    SlowLfo lfo_[4];
};

} // namespace drone

#endif // DRONE_LFOS_H
