// scope.h - static waveform preview for the SCOPE page.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// The MPC does not poll plugin parameters while a page is open, so a live
// oscilloscope cannot refresh. Scope 1-8 and Scope Peak are one representative
// cycle computed from the current wave, sub, Root, Level and filter settings.
// The audio thread only recomputes when a relevant parameter changed. Nothing
// is allocated after prepare().

#ifndef DRONE_SCOPE_H
#define DRONE_SCOPE_H

#include "dsp/math.h"
#include "dsp/svf.h"

#include "constants.h"
#include "morph_osc.h"
#include "parameters.h"

namespace drone {

inline int previewWave(int waveSrc, int manualWave, const int slots[kWaveSlotCount])
{
    if (waveSrc == kWaveSrcManual) return mpc::dsp::clamp(manualWave, 0, kWaveChoiceCount - 1);
    for (int i = 0; i < kWaveSlotCount; ++i) {
        if (slots[i] != kSkipChoice) return mpc::dsp::clamp(slots[i], 0, kWaveChoiceCount - 1);
    }
    return mpc::dsp::clamp(manualWave, 0, kWaveChoiceCount - 1);
}

inline bool scopePreviewParam(int index)
{
    switch (static_cast<Param>(index)) {
        case kLevel:
        case kRoot:
        case kSubLevel:
        case kCutoff:
        case kResonance:
        case kWave:
        case kWaveSrc:
        case kWave1:
        case kWave2:
        case kWave3:
        case kWave4:
        case kScope:
            return true;
        default:
            return false;
    }
}

class ScopePreview
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate > 1.0 ? sampleRate : (double)kMpcSampleRate;
        osc_.setSampleRate(sr_);
        sub_.setSampleRate(sr_);
        filter_.setSampleRate(sr_);
        reset();
    }

    void reset()
    {
        osc_.resetPhase();
        sub_.resetPhase();
        filter_.reset();
        for (int i = 0; i < kScopePointCount; ++i) points_[i] = 0.0f;
        peak_ = 0.0f;
    }

    void compute(bool scopeOn, int root, float subLevel, float cutoff, float reso, float levelGain,
                 int waveSrc, int wave, const int slots[kWaveSlotCount])
    {
        if (!scopeOn) {
            for (int i = 0; i < kScopePointCount; ++i) points_[i] = 0.0f;
            peak_ = 0.0f;
            return;
        }

        const int shape = previewWave(waveSrc, wave, slots);
        const float hz = mpc::dsp::midiToHz((float)mpc::dsp::clamp(root, kRootMin, kRootMax));
        osc_.setFrequency(hz);
        sub_.setFrequency(hz * 0.5f);
        osc_.resetPhase(0.0f);
        sub_.resetPhase(0.0f);
        filter_.reset();
        const float nyquist = (float)(sr_ * kMaxCutoffRatio);
        float cut = cutoff;
        if (cut > nyquist) cut = nyquist;
        filter_.set(cut, mpc::dsp::clamp(reso, 0.0f, 1.0f));

        int period = (int)(sr_ / mpc::dsp::clamp(hz, 20.0f, 2000.0f) + 0.5f);
        if (period < kScopePointCount) period = kScopePointCount;
        if (period > kScopePreviewMaxPeriod) period = kScopePreviewMaxPeriod;

        const int settle = period * kScopePreviewSettleCycles;
        for (int i = 0; i < settle; ++i) render(shape, subLevel, levelGain);

        peak_ = 0.0f;
        int next = 0;
        for (int i = 0; i < period; ++i) {
            const float y = render(shape, subLevel, levelGain);
            if (next < kScopePointCount && i == (next * period) / kScopePointCount) {
                points_[next] = mpc::dsp::clamp(y, -1.0f, 1.0f);
                ++next;
            }
            const float a = y < 0.0f ? -y : y;
            if (a > peak_) peak_ = a;
        }
        while (next < kScopePointCount) {
            points_[next] = points_[next - 1];
            ++next;
        }
        if (peak_ > 1.0f) peak_ = 1.0f;
    }

    void writeParams(mpc::Plugin& plugin) const
    {
        plugin.set(kScope1, points_[0]);
        plugin.set(kScope2, points_[1]);
        plugin.set(kScope3, points_[2]);
        plugin.set(kScope4, points_[3]);
        plugin.set(kScope5, points_[4]);
        plugin.set(kScope6, points_[5]);
        plugin.set(kScope7, points_[6]);
        plugin.set(kScope8, points_[7]);
        plugin.set(kScopePeak, peak_);
    }

    float point(int i) const { return points_[i]; }
    float peak() const { return peak_; }

private:
    float render(int shape, float subLevel, float levelGain)
    {
        float sample = osc_.process(shape, shape, 0.0f);
        sample += sub_.process(shape, shape, 0.0f) * subLevel;
        sample = filter_.process(sample, mpc::dsp::SVF::Mode::Lowpass);
        sample *= levelGain;
        return mpc::dsp::softClip(sample);
    }

    MorphOsc osc_;
    MorphOsc sub_;
    mpc::dsp::SVF filter_;
    float points_[kScopePointCount];
    float peak_ = 0.0f;
    double sr_ = kMpcSampleRate;
};

} // namespace drone

#endif // DRONE_SCOPE_H
