// morph_osc.h - one shared-phase oscillator that crossfades two waveforms.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Phase is never reset when the waveform changes, so a morph stays continuous.
// Each wave keeps its own triangle integrator; mixing the integrators would
// invent a third shape. PolyBLEP math follows framework/dsp/oscillator.h.
// Sine uses the SDK wavetable so the inner loop does not call std::sin.

#ifndef DRONE_MORPH_OSC_H
#define DRONE_MORPH_OSC_H

#include "dsp/math.h"
#include "dsp/oscillator.h"

#include "constants.h"

namespace drone {

class MorphOsc
{
public:
    void setSampleRate(double sr)
    {
        sr_ = (float)sr;
        setFrequency(hz_);
    }

    void setFrequency(float hz)
    {
        hz_ = hz;
        inc_ = hz / sr_;
        if (inc_ > 0.49f) inc_ = 0.49f;
        if (inc_ < 0.0f) inc_ = 0.0f;
    }

    void resetPhase(float phase01 = 0.0f)
    {
        phase_ = mpc::dsp::wrapPhase(phase01);
        triA_ = triangleAt(phase_);
        triB_ = triA_;
    }

    float phase() const { return phase_; }

    float process(int waveA, int waveB, float mix)
    {
        mix = mpc::dsp::clamp(mix, 0.0f, 1.0f);
        const float a = render(waveA, triA_);
        const float b = (waveA == waveB || mix <= 0.0f) ? a : render(waveB, triB_);
        phase_ += inc_;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        return mpc::dsp::lerp(a, b, mix);
    }

private:
    static float polyBlep(float t, float dt)
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    float squareBlep(float t) const
    {
        float y = t < 0.5f ? 1.0f : -1.0f;
        y += polyBlep(t, inc_);
        y -= polyBlep(mpc::dsp::wrapPhase(t + 0.5f), inc_);
        return y;
    }

    static float triangleAt(float phase)
    {
        return phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase;
    }

    float render(int wave, float& tri)
    {
        const float t = phase_;
        switch (wave) {
            case 0:
                return mpc::dsp::WavetableSine::lookup(t);
            case 2: {
                float y = 2.0f * t - 1.0f;
                y -= polyBlep(t, inc_);
                return y;
            }
            case 3:
                return squareBlep(t);
            case 1:
            default: {
                const float sq = squareBlep(t);
                tri = tri * (1.0f - inc_ * 0.5f) + sq * 4.0f * inc_;
                return tri;
            }
        }
    }

    float sr_ = kMpcSampleRate;
    float hz_ = 65.406f; // C2, overwritten in prepare
    float inc_ = 65.406f / kMpcSampleRate;
    float phase_ = 0.0f;
    float triA_ = 0.0f;
    float triB_ = 0.0f;
};

} // namespace drone

#endif // DRONE_MORPH_OSC_H
