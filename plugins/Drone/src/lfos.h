// lfos.h - four control-rate LFOs. LFO 3 modulates LFO 1; LFO 4 modulates LFO 2.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// LFO 3 and 4 run first. Rate is scaled in octaves so a slow LFO stays slow.
// A synced LFO whose rate is being modulated keeps its own phase: syncToPpq
// every tick would overwrite that rate change. Depth is clamped after scaling.

#ifndef DRONE_LFOS_H
#define DRONE_LFOS_H

#include <cmath>

#include "dsp/lfo.h"
#include "dsp/math.h"
#include "dsp/tempo.h"

#include "constants.h"

namespace drone {

struct LfoOut {
    float lfo1 = 0.0f;
    float lfo2 = 0.0f;
    float depth1 = 0.0f;
    float depth2 = 0.0f;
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
        lfo_[2].setFrequency(rate3);
        lfo_[3].setFrequency(rate4);
        const float m3 = lfo_[2].process();
        const float m4 = lfo_[3].process();

        const float rateScale1 = std::pow(2.0f, m3 * (l3ToRate * kPercentToUnit) * kMetaRateOctaves);
        const float rateScale2 = std::pow(2.0f, m4 * (l4ToRate * kPercentToUnit) * kMetaRateOctaves);
        depth1 = mpc::dsp::clamp(depth1 * (1.0f + m3 * l3ToDepth * kPercentToUnit), 0.0f, kLfoDepthMax);
        depth2 = mpc::dsp::clamp(depth2 * (1.0f + m4 * l4ToDepth * kPercentToUnit), 0.0f, kLfoDepthMax);

        lfo_[0].setShape(shape1);
        lfo_[1].setShape(shape2);
        applyVoiceLfo(0, sync, rate1 * rateScale1, div1, bpm, playing, ppqValid, ppqPos, l3ToRate != 0.0f);
        applyVoiceLfo(1, sync, rate2 * rateScale2, div2, bpm, playing, ppqValid, ppqPos, l4ToRate != 0.0f);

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

    mpc::dsp::LFO lfo_[4];
};

} // namespace drone

#endif // DRONE_LFOS_H
