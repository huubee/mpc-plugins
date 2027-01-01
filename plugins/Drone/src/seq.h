// seq.h - pitch step clock and interruptible linear glide.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// Host mode reads ppqPos while the MPC plays, and holds the current step when
// stopped. Free mode keeps its own beat clock at host tempo. A new target
// starts a linear ramp from the pitch that is sounding now, so a step can
// interrupt a glide that is still moving. Oscillator phase is not touched here.

#ifndef DRONE_SEQ_H
#define DRONE_SEQ_H

#include <cmath>

#include "dsp/math.h"
#include "dsp/smoother.h"
#include "dsp/tempo.h"

#include "constants.h"

namespace drone {

class PitchSeq
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate;
        reset((float)kDefaultRoot);
    }

    void reset(float startNote)
    {
        freeBeats_ = 0.0;
        sampleInBlock_ = 0;
        step_ = 0;
        lastTarget_ = startNote;
        ramp_.snap(startNote);
        glideMs_ = kDefaultGlideMs;
    }

    void set(int mode, int stepCount, int division, float glideMs, const int semis[kSeqStepCount])
    {
        mode_ = mode;
        stepCount_ = mpc::dsp::clamp(stepCount, kSeqStepsMin, kSeqStepsMax);
        stepBeats_ = mpc::dsp::divisionBeats(division);
        glideMs_ = glideMs;
        for (int i = 0; i < kSeqStepCount; ++i)
            semis_[i] = mpc::dsp::clamp(semis[i], kSeqSemitoneMin, kSeqSemitoneMax);
    }

    void beginBlock(double bpm, bool playing, bool ppqValid, double ppqPos)
    {
        bpm_ = mpc::dsp::safeBpm(bpm);
        playing_ = playing;
        ppqValid_ = ppqValid;
        ppqPos_ = ppqPos;
        sampleInBlock_ = 0;
    }

    void snap(float note)
    {
        lastTarget_ = note;
        ramp_.snap(note);
    }

    float value() const { return ramp_.value(); }
    int step() const { return step_; }
    bool active() const { return mode_ != kSeqOff; }

    // One sample of the sequenced base note (Root plus the current step).
    float process(int root)
    {
        updateStep();
        const float target = (float)root + (mode_ == kSeqOff ? 0.0f : (float)semis_[step_]);
        if (target != lastTarget_ || glideMs_ != lastGlideMs_) startGlide(target);
        const float note = ramp_.next();
        advanceClock();
        return note;
    }

private:
    void updateStep()
    {
        if (mode_ == kSeqHost) {
            if (playing_ && ppqValid_ && stepBeats_ > 0.0f) {
                const double ppq = ppqPos_ + (double)sampleInBlock_ * (double)bpm_ / 60.0 / sr_;
                step_ = wrapStep(std::floor(ppq / (double)stepBeats_));
            }
            return;
        }
        if (mode_ == kSeqFree && stepBeats_ > 0.0f)
            step_ = wrapStep(std::floor(freeBeats_ / (double)stepBeats_));
    }

    int wrapStep(double raw) const
    {
        long long step = (long long)raw;
        if (step < 0) step = 0;
        return (int)(step % (long long)stepCount_);
    }

    void startGlide(float target)
    {
        lastTarget_ = target;
        lastGlideMs_ = glideMs_;
        const int frames = (int)std::lround((double)glideMs_ / (double)kMsPerSecond * sr_);
        if (frames <= 0) ramp_.snap(target);
        else ramp_.setTarget(target, frames);
    }

    void advanceClock()
    {
        ++sampleInBlock_;
        if (mode_ == kSeqFree) freeBeats_ += (double)bpm_ / 60.0 / sr_;
    }

    mpc::dsp::LinearRamp ramp_;
    int semis_[kSeqStepCount] = {};
    double sr_ = kMpcSampleRate;
    double bpm_ = kFallbackBpm;
    double ppqPos_ = 0.0;
    double freeBeats_ = 0.0;
    float stepBeats_ = 1.0f;
    float glideMs_ = kDefaultGlideMs;
    float lastGlideMs_ = -1.0f;
    float lastTarget_ = (float)kDefaultRoot;
    bool playing_ = false;
    bool ppqValid_ = false;
    int mode_ = kSeqOff;
    int stepCount_ = kDefaultSeqSteps;
    int step_ = 0;
    int sampleInBlock_ = 0;
};

} // namespace drone

#endif // DRONE_SEQ_H
