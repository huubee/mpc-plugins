# Tempo Delay

Stereo delay for Akai MPC standalone, by Hubèrt. Delay time follows the host tempo, or a free millisecond time. Effects receive no MIDI on the MPC, so tempo is read from `ctx.transport`.

The wet path is: delay, low cut, high cut, optional tape saturation, soft clip, then feedback. A slow wow can move the delay time. Time, mix, feedback, level, tape, wobble and the ping-pong crossfade are smoothed so changes do not click.

Runs on MPC OS 3.10.1 or later (64-bit `file64` on MPC XL, 32-bit `file32` on older MPCs) and on the MPC Sample as Knob FX. This repo is aimed at MPC OS 3.11 on MPC XL. It is also built as a UI-less Windows VST2 for a desktop host such as Ableton Live 12 (`python tools/build.py "plugins/Tempo Delay" --desktop --desktop-platforms windows-intel64`).

## Parameters

Parameter 0 is Level. The MPC nudges parameter 0 on every load; it is only an output trim.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 0 | Level | -24 to +6 dB | 0 dB | Output level. |
| 1 | Sync | Off / On | On | On: time follows Division and the host tempo. Off: time is the Time knob. |
| 2 | Division | 1/64 … 2/1, including dotted (D) and triplet (T) | 1/8 | Note length when Sync is On. |
| 3 | Time | 1–2000 ms | 375 ms | Delay time when Sync is Off. |
| 4 | Feedback | 0–100% | 40% | Level of the filtered repeats. 100% holds, limited by the soft clip. |
| 5 | Low Cut | 20–2000 Hz | 120 Hz | High-pass in the feedback path. |
| 6 | High Cut | 500–18000 Hz | 6000 Hz | Low-pass in the feedback path. |
| 7 | Ping Pong | Off / On | On | On: the input feeds the left tap and the repeats bounce left/right. |
| 8 | Mix | 0–100% | 35% | Dry/wet mix. |
| 9 | Tape | 0–100% | 0% | Blend of a fixed tape-style saturator on the repeats. 0% bypasses it. |
| 10 | Wobble | 0–100% | 0% | Wow depth, up to ±1% of the delay time. |
| 11 | Wow Rate | 0.15–4 Hz | 0.45 Hz | Free-running wow speed. Not tempo-synced. |

Screen names are at most 12 characters. Value text is at most 8 characters. The touch page is `DELAY` (cyan UI kit). Hardware knobs are grouped in columns:

- Time: Division, Time, Sync
- Echo: Mix, Feedback, Level, Ping Pong
- Tone: Low Cut, High Cut
- Tape: Tape, Wobble, Wow Rate

### MPC Sample Knob FX

`shortName` is `Tempo Delay`.

| | Knob 1 | Knob 2 | Knob 3 |
|---|---|---|---|
| Normal | Feedback | Mix | Division |
| SHIFT | Time | Sync | Tape |

Anything not on a knob stays at the Init program. Turn Sync off before Time does anything.

## Presets

Init, Slapback, Dotted 8th, Triplet, Quarter, Dub Echo, Tape Wow, Long Throw.

Init is a synced eighth-note ping-pong with tape and wobble off. Slapback is a short free-time delay. The others are straight, dotted or triplet patterns, a darker dub, a wobbly tape echo, and a long half-note throw.

## Limits

- The delay buffer is 4 seconds. A synced time longer than that (a whole note below 60 bpm, or 2/1 below 120 bpm) is clamped. Free time stops at 2000 ms, which fits.
- One instance is a pair of delay lines, two one-pole filters and a cheap wow. Tape saturation runs only while Tape is above zero. Expect a few percent of one core on a 32-bit MPC at 128 frames, and well under that on MPC XL. Confirm on the device meter.
- Desktop VST2 has no touch skin. The host lists the parameters itself.

## Build

From the repository root:

```
python tools/build.py "plugins/Tempo Delay"
python tools/validate.py "plugins/Tempo Delay"
```

The folder to copy to the MPC is `plugins/Tempo Delay/build/Hubèrt - VST - Tempo Delay/`. Run the host-sim test before installing. A bad plugin can crash the MPC. See the repository README for Windows, install, and Ableton steps.
