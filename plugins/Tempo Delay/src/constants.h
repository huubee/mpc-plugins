// constants.h - named ranges and DSP limits for Tempo Delay.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Hubert Huijbregts

#ifndef TEMPO_DELAY_CONSTANTS_H
#define TEMPO_DELAY_CONSTANTS_H

namespace tempo_delay {

// Longest delay the buffer holds. Covers a whole note at 60 bpm and 2/1 at
// 120 bpm. Longer synced times (for example 2/1 below 60 bpm) clamp to this.
constexpr float kMaxDelaySeconds = 4.0f;
constexpr float kMinDelaySamples = 1.0f;

// One-pole glide. Time reaches ~63% of a step in this many milliseconds,
// so a division or tempo change pitches briefly instead of clicking.
constexpr float kTimeSmoothMs = 80.0f;
constexpr float kControlSmoothMs = 20.0f;

constexpr float kFallbackBpm = 120.0f;

constexpr float kLevelMinDb = -24.0f;
constexpr float kLevelMaxDb = 6.0f;
constexpr float kDefaultLevelDb = 0.0f;

constexpr float kTimeMinMs = 1.0f;
constexpr float kTimeMaxMs = 2000.0f;
constexpr float kDefaultTimeMs = 375.0f;   // dotted 1/8 at 120 bpm

constexpr float kPercentMax = 100.0f;
constexpr float kPercentToUnit = 0.01f;
constexpr float kDefaultFeedback = 40.0f;
constexpr float kDefaultMix = 35.0f;

constexpr float kLowCutMinHz = 20.0f;
constexpr float kLowCutMaxHz = 2000.0f;
constexpr float kDefaultLowHz = 120.0f;
constexpr float kHighCutMinHz = 500.0f;
constexpr float kHighCutMaxHz = 18000.0f;
constexpr float kDefaultHighHz = 6000.0f;

// Tape colour is a fixed-drive tanh blended in by the Tape knob.
// 0% is a true bypass of that stage. The drive stays off the audio rate.
constexpr float kTapeDriveMax = 2.5f;
constexpr float kTapeBypass = 0.001f;

// Wow depth at Wobble = 100%, as a fraction of the current delay time.
constexpr float kMaxWobbleRatio = 0.01f;
constexpr float kWowMinHz = 0.15f;
constexpr float kWowMaxHz = 4.0f;
constexpr float kDefaultWowHz = 0.45f;
constexpr float kWobblePhaseOffset = 0.27f;   // right channel, in cycles

constexpr float kHalf = 0.5f;
// Filters stay below Nyquist. 0.45 matches the SDK cookbook clamp.
constexpr float kMaxCutoffRatio = 0.45f;
constexpr float kUnsetHz = -1.0f;
// Half a displayed 0.1 dB step, so "-0.0" never appears.
constexpr float kLevelDisplayZero = 0.05f;
constexpr int kSyncOff = 0;
constexpr int kSyncOn = 1;
constexpr float kPingOff = 0.0f;
constexpr float kPingOn = 1.0f;

// Value text is the VST display field. Keep every formatted string in this budget.
constexpr int kValueTextMax = 8;

// Indices into mpc::dsp::kDivisions. Checked by name when presets are registered.
constexpr int kDivEighthTriplet = 5;    // "1/8T"
constexpr int kDivEighthDotted = 9;     // "1/8D"
constexpr int kDivQuarterDotted = 12;   // "1/4D"

} // namespace tempo_delay

#endif // TEMPO_DELAY_CONSTANTS_H
