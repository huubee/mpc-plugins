// engine.h - mono drone voice: morphing osc, sub, SVF, envelope, MIDI transpose.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// MIDI notes transpose Root relative to middle C. Oscillator phase is never
// reset on a note or step change. The sequencer glides per sample; LFOs and
// the filter still update at control rate. No allocation happens after prepare().

#ifndef DRONE_ENGINE_H
#define DRONE_ENGINE_H

#include <cmath>

#include "dsp/adsr.h"
#include "dsp/math.h"
#include "dsp/smoother.h"
#include "dsp/svf.h"
#include "dsp/tempo.h"

#include "constants.h"
#include "lfos.h"
#include "morph_osc.h"
#include "parameters.h"
#include "scope.h"
#include "seq.h"
#include "waves.h"

namespace drone {

struct EngineTargets {
    int droneMode = kDroneFree;
    int root = kDefaultRoot;
    float sub = 0.0f;
    float cutoff = kDefaultCutoffHz;
    float reso = 0.0f;
    float attackMs = kDefaultAttackMs;
    float releaseMs = kDefaultReleaseMs;
    float levelGain = 1.0f;
    int wave = 0;
    int waveSrc = kWaveSrcManual;
    int slots[kWaveSlotCount] = {0, 2, 3, kSkipChoice};
    bool waveSync = false;
    float waveRate = kDefaultWaveRateHz;
    int waveDiv = 0;
    float waveFade = kDefaultWaveFade;
    int lfoShape[4] = {0, 0, 0, 0};
    int lfoTarget[2] = {kLfoTargetFilter, kLfoTargetAmp};
    float lfoRate[4] = {kDefaultLfo1RateHz, kDefaultLfo2RateHz, kDefaultLfo3RateHz, kDefaultLfo4RateHz};
    int lfoDiv[2] = {0, 0};
    float lfoDepth[2] = {kDefaultLfo1Depth, kDefaultLfo2Depth};
    float metaRate[2] = {0.0f, 0.0f};
    float metaDepth[2] = {0.0f, 0.0f};
    bool modSync = false;
    bool scopeOn = false;
    int seqMode = kSeqOff;
    int seqSteps = kDefaultSeqSteps;
    int seqDiv = 0;
    int seqStep[kSeqStepCount] = {};
    float glideMs = kDefaultGlideMs;
};

class Engine
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate;
        osc_.setSampleRate(sampleRate);
        sub_.setSampleRate(sampleRate);
        filter_.setSampleRate(sampleRate);
        env_.setSampleRate(sampleRate);
        lfos_.prepare(sampleRate);
        waves_.setSampleRate(sampleRate);
        scope_.prepare(sampleRate);
        seq_.prepare(sampleRate);
        gain_.setTime(kGainSmoothMs, sampleRate);
        pitch_.setTime(kPitchSmoothMs, sampleRate);
        cutoff_.setTime(kCutoffSmoothMs, sampleRate);
    }

    void reset(const EngineTargets& targets)
    {
        osc_.resetPhase();
        sub_.resetPhase();
        filter_.reset();
        env_.reset();
        lfos_.reset();
        waves_.reset();
        scope_.reset();
        heldNote_ = -1;
        transpose_ = 0;
        ctrl_ = 0;
        lfoPitch_ = 0.0f;
        applyTargets(targets, 120.0, false, false, 0.0);
        gain_.snap(targets.levelGain);
        pitch_.snap(soundingNote());
        seq_.reset((float)targets.root);
        cutoff_.snap(targets.cutoff);
        if (targets.droneMode == kDroneFree) env_.noteOn();
    }

    void handleMidi(const mpc::MidiEvent& e, int droneMode)
    {
        if (e.isNoteOn()) {
            heldNote_ = e.note();
            transpose_ = e.note() - kMidiTransposeRef;
            if (droneMode == kDroneMidi) env_.noteOn();
        } else if (e.isNoteOff()) {
            if (e.note() == heldNote_) {
                heldNote_ = -1;
                transpose_ = 0;
                if (droneMode == kDroneMidi) env_.noteOff();
            }
        } else if (e.isAllNotesOff()) {
            heldNote_ = -1;
            transpose_ = 0;
            if (droneMode == kDroneMidi) env_.noteOff();
        }
    }

    void setMode(int previous, int next)
    {
        if (previous == next) return;
        if (next == kDroneFree) env_.noteOn();
        else if (heldNote_ < 0) env_.noteOff();
        else env_.noteOn();
    }

    float processSample()
    {
        if (ctrl_ <= 0) {
            updateControl();
            ctrl_ = kCtrlInterval;
        }
        --ctrl_;

        // Sequencer glide is per sample so a new step can interrupt mid-ramp.
        // LFO pitch is added after that ramp. Seq Off keeps the short pitch smoother.
        float note;
        if (seq_.active()) {
            note = seq_.process(targets_.root) + (float)transpose_ + lfoPitch_;
        } else {
            seq_.process(targets_.root);
            note = pitch_.process();
        }
        note = mpc::dsp::clamp(note, (float)kMidiNoteMin, (float)kMidiNoteMax);
        const float hz = mpc::dsp::midiToHz(note);
        osc_.setFrequency(hz);
        sub_.setFrequency(hz * 0.5f);

        float sample = osc_.process(scan_.waveA, scan_.waveB, scan_.mix);
        sample += sub_.process(scan_.waveA, scan_.waveB, scan_.mix) * targets_.sub;
        sample = filter_.process(sample, mpc::dsp::SVF::Mode::Lowpass);
        sample *= env_.process() * ampMod_ * gain_.process();
        sample = mpc::dsp::softClip(sample);
        return sample;
    }

    void beginBlock(const EngineTargets& targets, double bpm, bool playing, bool ppqValid, double ppqPos)
    {
        applyTargets(targets, bpm, playing, ppqValid, ppqPos);
    }

    void publishScope(mpc::Plugin& plugin)
    {
        scope_.compute(targets_.scopeOn, targets_.root, targets_.sub, targets_.cutoff, targets_.reso,
                       targets_.levelGain, targets_.waveSrc, targets_.wave, targets_.slots);
        scope_.writeParams(plugin);
    }

    int droneMode() const { return targets_.droneMode; }

private:
    float soundingNote() const
    {
        float note = (float)targets_.root + (float)transpose_;
        return mpc::dsp::clamp(note, (float)kMidiNoteMin, (float)kMidiNoteMax);
    }

    void applyTargets(const EngineTargets& targets, double bpm, bool playing, bool ppqValid, double ppqPos)
    {
        const int previous = targets_.droneMode;
        targets_ = targets;
        bpm_ = bpm;
        playing_ = playing;
        ppqValid_ = ppqValid;
        ppqPos_ = ppqPos;
        env_.set(targets_.attackMs, kEnvDecayMs, kEnvSustain, targets_.releaseMs);
        gain_.setTarget(targets_.levelGain);
        waves_.setRate(targets_.waveSync, targets_.waveRate, targets_.waveDiv, bpm_);
        if (targets_.waveSync && playing_ && ppqValid_) waves_.syncToPpq(ppqPos_);
        seq_.set(targets_.seqMode, targets_.seqSteps, targets_.seqDiv, targets_.glideMs, targets_.seqStep);
        seq_.beginBlock(bpm_, playing_, ppqValid_, ppqPos_);
        if (previousSeq_ != targets_.seqMode) {
            if (targets_.seqMode != kSeqOff) seq_.snap((float)targets_.root + (float)transpose_);
            else pitch_.snap(seq_.value() + (float)transpose_ + lfoPitch_);
            previousSeq_ = targets_.seqMode;
        }
        setMode(previous, targets_.droneMode);
        ctrl_ = 0;
    }

    void updateControl()
    {
        const LfoOut mod = lfos_.tick(
            targets_.lfoShape[0], targets_.lfoShape[1], targets_.lfoShape[2], targets_.lfoShape[3],
            targets_.modSync, targets_.lfoRate[0], targets_.lfoRate[1], targets_.lfoRate[2], targets_.lfoRate[3],
            targets_.lfoDiv[0], targets_.lfoDiv[1], targets_.lfoDepth[0], targets_.lfoDepth[1],
            targets_.metaRate[0], targets_.metaDepth[0], targets_.metaRate[1], targets_.metaDepth[1],
            bpm_, playing_, ppqValid_, ppqPos_);

        scan_ = waves_.scan(targets_.waveSrc, targets_.wave, targets_.slots, targets_.waveFade,
                            mod.lfo1, mod.lfo2);

        float note = soundingNote();
        float cutoff = targets_.cutoff;
        ampMod_ = 1.0f;
        lfoPitch_ = 0.0f;
        applyTarget(targets_.lfoTarget[0], mod.lfo1, mod.depth1, note, cutoff);
        applyTarget(targets_.lfoTarget[1], mod.lfo2, mod.depth2, note, cutoff);
        lfoPitch_ = note - soundingNote();
        if (!seq_.active()) pitch_.setTarget(note);
        cutoff_.setTarget(cutoff);

        const float nyquist = (float)(sr_ * kMaxCutoffRatio);
        float hz = cutoff_.process();
        if (hz > nyquist) hz = nyquist;
        filter_.set(hz, targets_.reso);
    }

    void applyTarget(int target, float lfo, float depth, float& note, float& cutoff)
    {
        if (target == kLfoTargetPitch) note += lfo * depth * kPitchModSemitones;
        else if (target == kLfoTargetFilter)
            cutoff *= std::pow(2.0f, lfo * depth * kFilterModOctaves);
        else ampMod_ *= mpc::dsp::clamp(1.0f + lfo * depth, 0.0f, 1.0f);
    }

    MorphOsc osc_;
    MorphOsc sub_;
    mpc::dsp::SVF filter_;
    mpc::dsp::ADSR env_;
    mpc::dsp::Smoother gain_;
    mpc::dsp::Smoother pitch_;
    mpc::dsp::Smoother cutoff_;
    LfoBank lfos_;
    WaveMorph waves_;
    ScopePreview scope_;
    PitchSeq seq_;
    EngineTargets targets_;
    WaveScan scan_;
    double sr_ = 44100.0;
    double bpm_ = 120.0;
    double ppqPos_ = 0.0;
    bool playing_ = false;
    bool ppqValid_ = false;
    int heldNote_ = -1;
    int transpose_ = 0;
    int ctrl_ = 0;
    int previousSeq_ = kSeqOff;
    float ampMod_ = 1.0f;
    float lfoPitch_ = 0.0f;
};

} // namespace drone

#endif // DRONE_ENGINE_H
