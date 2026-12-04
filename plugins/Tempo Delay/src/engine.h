// engine.h - stereo delay with filtered feedback, tape colour and wow.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Signal flow, per channel (ping-pong crossfades the two paths):
//   read delay at the smoothed, wow-modulated time
//   -> low cut -> high cut -> tape blend -> soft clip
//   -> that signal is the wet output and the feedback
//   write dry (or the crossed ping-pong input) + wet * feedback
//   output = level * (dry + (wet - dry) * mix)
//
// Delay memory is allocated only in prepare(). process() does not allocate.

#ifndef TEMPO_DELAY_ENGINE_H
#define TEMPO_DELAY_ENGINE_H

#include "dsp/delay_line.h"
#include "dsp/lfo.h"
#include "dsp/math.h"
#include "dsp/onepole.h"
#include "dsp/smoother.h"

#include "constants.h"

namespace tempo_delay {

struct BlockTargets {
    float delaySamples = 1.0f;
    float feedback = 0.0f;    // 0..1
    float mix = 0.0f;         // 0..1
    float levelGain = 1.0f;   // linear
    float lowHz = kDefaultLowHz;
    float highHz = kDefaultHighHz;
    float tape = 0.0f;        // 0..1
    float wobble = 0.0f;      // 0..1
    float wowHz = kDefaultWowHz;
    float ping = kPingOff;    // 0 stereo, 1 ping-pong
};

class Engine {
public:
    void prepare(double sampleRate)
    {
        using namespace mpc::dsp;
        sampleRate_ = sampleRate;
        const int samples = (int)(sampleRate * (double)kMaxDelaySeconds) + 1;
        delayL_.prepare(samples);
        delayR_.prepare(samples);
        time_.setTime(kTimeSmoothMs, sampleRate);
        feedback_.setTime(kControlSmoothMs, sampleRate);
        mix_.setTime(kControlSmoothMs, sampleRate);
        level_.setTime(kControlSmoothMs, sampleRate);
        tape_.setTime(kControlSmoothMs, sampleRate);
        wobble_.setTime(kControlSmoothMs, sampleRate);
        ping_.setTime(kControlSmoothMs, sampleRate);
        lfoL_.setSampleRate(sampleRate);
        lfoR_.setSampleRate(sampleRate);
        lfoL_.setShape(LFO::Shape::Sine);
        lfoR_.setShape(LFO::Shape::Sine);
        lfoR_.setPhaseOffset(kWobblePhaseOffset);
        tapeNorm_ = 1.0f / fastTanh(kTapeDriveMax);
        lowHz_ = kUnsetHz;
        highHz_ = kUnsetHz;
        wowHz_ = kUnsetHz;
        reset();
    }

    void reset()
    {
        delayL_.reset();
        delayR_.reset();
        lowL_.reset();
        lowR_.reset();
        highL_.reset();
        highR_.reset();
        lfoL_.reset(0.0f);
        lfoR_.reset(0.0f);
        lowHz_ = kUnsetHz;
        highHz_ = kUnsetHz;
        wowHz_ = kUnsetHz;
    }

    void snap(const BlockTargets& targets)
    {
        applyBlockRates(targets);
        time_.snap(targets.delaySamples);
        feedback_.snap(targets.feedback);
        mix_.snap(targets.mix);
        level_.snap(targets.levelGain);
        tape_.snap(targets.tape);
        wobble_.snap(targets.wobble);
        ping_.snap(targets.ping);
    }

    int maxDelay() const { return delayL_.maxDelay(); }

    void process(const float* inL, const float* inR, float* outL, float* outR,
                 int numFrames, const BlockTargets& targets)
    {
        using namespace mpc::dsp;
        applyBlockRates(targets);
        time_.setTarget(targets.delaySamples);
        feedback_.setTarget(targets.feedback);
        mix_.setTarget(targets.mix);
        level_.setTarget(targets.levelGain);
        tape_.setTarget(targets.tape);
        wobble_.setTarget(targets.wobble);
        ping_.setTarget(targets.ping);

        const float maxDelay = (float)delayL_.maxDelay();
        for (int i = 0; i < numFrames; ++i) {
            const float delay = clamp(time_.process(), kMinDelaySamples, maxDelay);
            const float depth = wobble_.process() * kMaxWobbleRatio;
            const float delayL = modulatedDelay(delay, depth, lfoL_.process(), maxDelay);
            const float delayR = modulatedDelay(delay, depth, lfoR_.process(), maxDelay);
            const float feedback = feedback_.process();
            const float mix = mix_.process();
            const float level = level_.process();
            const float tape = tape_.process();
            const float ping = ping_.process();

            const float dryL = inL != nullptr ? inL[i] : 0.0f;
            const float dryR = inR != nullptr ? inR[i] : dryL;
            const float mono = kHalf * (dryL + dryR);

            float wetL = colour(delayL_.readLinear(delayL), lowL_, highL_, tape);
            float wetR = colour(delayR_.readLinear(delayR), lowR_, highR_, tape);

            const float sendL = lerp(dryL, mono, ping) + lerp(wetL, wetR, ping) * feedback;
            const float sendR = lerp(dryR, 0.0f, ping) + lerp(wetR, wetL, ping) * feedback;
            delayL_.write(flushDenormal(sendL));
            delayR_.write(flushDenormal(sendR));

            outL[i] = (dryL + (wetL - dryL) * mix) * level;
            if (outR != nullptr && outR != outL)
                outR[i] = (dryR + (wetR - dryR) * mix) * level;
        }
    }

private:
    void applyBlockRates(const BlockTargets& targets)
    {
        if (targets.lowHz != lowHz_) {
            lowHz_ = targets.lowHz;
            lowL_.setCutoff(lowHz_, sampleRate_);
            lowR_.setCutoff(lowHz_, sampleRate_);
        }
        if (targets.highHz != highHz_) {
            highHz_ = targets.highHz;
            highL_.setCutoff(highHz_, sampleRate_);
            highR_.setCutoff(highHz_, sampleRate_);
        }
        if (targets.wowHz != wowHz_) {
            wowHz_ = targets.wowHz;
            lfoL_.setFrequency(wowHz_);
            lfoR_.setFrequency(wowHz_);
        }
    }

    float colour(float wet, mpc::dsp::OnePoleHP& low, mpc::dsp::OnePoleLP& high, float tape)
    {
        using namespace mpc::dsp;
        wet = high.process(low.process(wet));
        if (tape > kTapeBypass) {
            const float saturated = fastTanh(wet * kTapeDriveMax) * tapeNorm_;
            wet = lerp(wet, saturated, tape);
        }
        return softClip(wet);
    }

    static float modulatedDelay(float base, float depth, float lfo, float maxDelay)
    {
        const float samples = base * (1.0f + depth * lfo);
        return mpc::dsp::clamp(samples, kMinDelaySamples, maxDelay);
    }

    mpc::dsp::DelayLine delayL_, delayR_;
    mpc::dsp::OnePoleHP lowL_, lowR_;
    mpc::dsp::OnePoleLP highL_, highR_;
    mpc::dsp::LFO lfoL_, lfoR_;
    mpc::dsp::Smoother time_, feedback_, mix_, level_, tape_, wobble_, ping_;
    double sampleRate_ = 44100.0;
    float tapeNorm_ = 1.0f;
    float lowHz_ = kUnsetHz;
    float highHz_ = kUnsetHz;
    float wowHz_ = kUnsetHz;
};

} // namespace tempo_delay

#endif // TEMPO_DELAY_ENGINE_H
