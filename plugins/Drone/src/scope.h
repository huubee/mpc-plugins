// scope.h - experimental capture of a few output samples for the SCOPE page.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts
//
// The MPC has no drawing API. This writes non-automatable parameters from the
// audio thread so Hubèrt can see whether the hardware refreshes those values.
// Capture stays off unless Scope is On, so host_sim state round-trips keep
// the saved display values.

#ifndef DRONE_SCOPE_H
#define DRONE_SCOPE_H

#include "dsp/math.h"

#include "constants.h"
#include "parameters.h"

namespace drone {

class ScopeCapture
{
public:
    void prepare(double sampleRate)
    {
        sr_ = (float)sampleRate;
        publishEvery_ = (int)(sr_ / kScopePublishHz);
        if (publishEvery_ < 1) publishEvery_ = 1;
        reset();
    }

    void reset()
    {
        write_ = 0;
        filled_ = 0;
        sincePublish_ = 0;
        for (int i = 0; i < kScopeRingSize; ++i) ring_[i] = 0.0f;
        for (int i = 0; i < kScopePointCount; ++i) points_[i] = 0.0f;
        peak_ = 0.0f;
    }

    void push(float sample)
    {
        ring_[write_] = sample;
        write_ = (write_ + 1) % kScopeRingSize;
        if (filled_ < kScopeRingSize) ++filled_;
        ++sincePublish_;
    }

    bool due() const { return sincePublish_ >= publishEvery_; }

    void capture(float hz)
    {
        sincePublish_ = 0;
        int period = (int)(sr_ / mpc::dsp::clamp(hz, 20.0f, 2000.0f));
        if (period < kScopePointCount) period = kScopePointCount;
        if (period > filled_ - 1) period = filled_ > 1 ? filled_ - 1 : 1;

        int start = 0;
        const int search = period < filled_ ? period : filled_;
        for (int i = 1; i < search; ++i) {
            const float prev = at(-period + i - 1);
            const float cur = at(-period + i);
            if (prev < kScopeZeroCross && cur >= kScopeZeroCross) {
                start = i;
                break;
            }
        }

        peak_ = 0.0f;
        for (int i = 0; i < kScopePointCount; ++i) {
            const int offset = start + (i * period) / kScopePointCount;
            const float y = at(-period + offset);
            points_[i] = mpc::dsp::clamp(y, -1.0f, 1.0f);
            const float a = y < 0.0f ? -y : y;
            if (a > peak_) peak_ = a;
        }
        if (peak_ > 1.0f) peak_ = 1.0f;
    }

    float point(int i) const { return points_[i]; }
    float peak() const { return peak_; }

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

private:
    float at(int relativeFromEnd) const
    {
        int index = write_ + relativeFromEnd;
        while (index < 0) index += kScopeRingSize;
        return ring_[index % kScopeRingSize];
    }

    float ring_[kScopeRingSize];
    float points_[kScopePointCount];
    float peak_ = 0.0f;
    float sr_ = kMpcSampleRate;
    int write_ = 0;
    int filled_ = 0;
    int sincePublish_ = 0;
    int publishEvery_ = 2205;
};

} // namespace drone

#endif // DRONE_SCOPE_H
