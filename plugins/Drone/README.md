# Drone

Mono drone instrument for Akai MPC standalone, by Hubèrt. One oscillator, an optional sub an octave below, a low-pass filter, and a soft attack and release. MIDI notes transpose the Root: middle C leaves Root unchanged, and each semitone away from middle C moves the drone by that interval.

The waveform can stay on Wave, or step through four ordered slots (each a waveform or Skip) under a dedicated Wave LFO, LFO 1 or LFO 2. The morph keeps one oscillator phase. LFO 1 and LFO 2 modulate pitch, filter or amp. LFO 3 modulates LFO 1 rate and depth; LFO 4 does the same for LFO 2.

This is PR 1 of 3. The pitch-step sequencer with glide is not in this build. Parameter order is frozen so those controls can be appended later. Parameter 0 is Level.

The SCOPE page is experimental. It is a hardware refresh test, not a finished oscilloscope.

Runs on MPC OS 3.10.1 or later (64-bit `file64` on MPC XL). Aimed at MPC OS 3.11. It does not run on the MPC Sample. A Windows VST2 build is for Ableton Live 12.

## Parameters

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 0 | Level | -24 to +6 dB | -6 dB | Output level. The MPC nudges parameter 0 on every load. |
| 1 | Drone | Free / MIDI | Free | Free stays on. MIDI sounds while a note is held. |
| 2 | Root | C1–C5 | C2 | Drone pitch before MIDI transpose. |
| 3 | Sub Level | 0–100% | 0% | Level of the oscillator one octave down. |
| 4 | Cutoff | 40–16000 Hz | 1800 Hz | Low-pass cutoff. |
| 5 | Resonance | 0–100% | 15% | Filter resonance. |
| 6 | Attack | 1–4000 ms | 80 ms | Soft start. |
| 7 | Release | 5–6000 ms | 250 ms | Soft stop in MIDI mode. |
| 8 | Wave | Sine / Triangle / Saw / Square | Sine | Manual waveform. |
| 9 | Wave Src | Manual / Wave LFO / LFO 1 / LFO 2 | Manual | What steps the four slots. |
| 10–13 | Wave 1–4 | Sine / Triangle / Saw / Square / Skip | Sine, Saw, Square, Skip | Ordered morph slots. Skip drops that step. All Skip falls back to Wave. |
| 14 | Wave Sync | Off / On | Off | Wave LFO follows a note division when On. |
| 15 | Wave Rate | 0.02–8 Hz | 0.25 Hz | Wave LFO speed when Wave Sync is Off. |
| 16 | Wave Div | 1/64 … 2/1 | 1/1 | Wave LFO division when Wave Sync is On. |
| 17 | Wave Fade | 0–100% | 35% | Crossfade at the end of each slot. |
| 18–22 | LFO1 Shape, Dest, Rate, Div, Depth | | sine, Filter, 0.35 Hz, 1/4, 40% | First drone LFO. |
| 23–27 | LFO2 Shape, Dest, Rate, Div, Depth | | sine, Amp, 0.18 Hz, 1/2, 25% | Second drone LFO. |
| 28–31 | LFO3 Shape, Rate, >Rate, >Dep | | | Modulates LFO 1 rate and depth. |
| 32–35 | LFO4 Shape, Rate, >Rate, >Dep | | | Modulates LFO 2 rate and depth. |
| 36 | Mod Sync | Off / On | Off | LFO 1 and 2 follow their Div when On. |
| 37 | Scope | Off / On | Off | Turns on the experimental capture. |
| 38–45 | Scope 1–8 | -1 to 1 | 0 | Display-only samples of one output cycle. Not automatable. |
| 46 | Scope Peak | 0 to 1 | 0 | Peak of that captured cycle. Not automatable. |

PR 2 will append sequencer parameters after Scope Peak. Do not insert or reorder.

Screen names are at most 12 characters. Value text is at most 8 characters.

## Pages

Amber UI kit, Q-Link groups in columns.

- `DRONE`: Cutoff, Resonance, Root, Sub Level, Attack, Release, Level, Drone.
- `WAVES`: Wave, Wave Src, the four slots, Wave Fade, Wave Sync, Wave Rate and Wave Div. Both rate and division stay on the page so the Q-Link columns stay intact.
- `LFO`: LFO 1 and LFO 2, plus Mod Sync.
- `MOD`: LFO 3 and LFO 4.
- `SCOPE`: experimental. Turn Scope On and watch whether Scope 1–8 and Scope Peak move.

## Presets

Init, Soft Sine, Wave Cycle, Filter Swim, Amp Pulse, Sub Drone.

## SCOPE hardware test

Leave Scope Off for ordinary playing. On the MPC XL:

1. Load Drone, open the SCOPE page, turn Scope On.
2. Watch Scope 1–8. If the MPC polls plugin parameters, the knobs should twitch as the drone runs. A still picture means the host is not refreshing those values.
3. Change Wave or Root. The captured shape should follow if refresh works.
4. Turn Scope Off. The last captured values can stay on screen.

A later PR will replace this page with whatever the hardware test shows is possible. Display parameters are saved in the project chunk; they are not meant as sound settings.

## Limits

- Sequencer and glide are not in this build.
- Free mode keeps sounding after all-notes-off, which is the point of a drone.
- One instance is two morphing oscillators, one SVF and four control-rate LFOs. Confirm CPU on the device meter.
- Desktop VST2 has no touch skin. The host lists the parameters itself.

## Build

From the repository root:

```
python tools/build.py "plugins/Drone"
python tools/validate.py "plugins/Drone"
```

The folder to copy to the MPC is `plugins/Drone/build/Hubèrt - VST - Drone/`. Run the host-sim test before installing. A bad plugin can crash the MPC. See the repository README for Windows, install, and Ableton steps.
