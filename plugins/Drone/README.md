# Drone

Mono drone instrument for Akai MPC standalone, by Hubèrt. One oscillator, an optional sub an octave below, a low-pass filter, and a soft attack and release. MIDI notes transpose the Root: middle C leaves Root unchanged, and each semitone away from middle C moves the drone by that interval.

The waveform can stay on Wave, or step through four ordered slots (each a waveform or Skip) under a dedicated Wave LFO, LFO 1 or LFO 2. The morph keeps one oscillator phase. LFO 1 and LFO 2 modulate pitch, filter or amp. LFO 3 modulates LFO 1 rate and depth; LFO 4 does the same for LFO 2. Free-running LFO rates go down to 0.01 Hz.

The pitch sequencer steps Root by −24 to +24 semitones. Seq Mode Off uses Root only. Host follows the MPC song position while the transport plays, and holds the current pitch when stopped. Free runs its own clock at host tempo (120 BPM if the host reports none). Glide moves linearly in semitones from the pitch that is sounding now; a new step interrupts that glide. LFO pitch is added after the glide. Oscillator phase is never reset on a step.

Parameter order is frozen. Parameter 0 is Level. Sequencer controls sit after Scope Peak.

The SCOPE page is a static waveform preview. It is not a live oscilloscope. The MPC writes parameter values to the display, but it redraws those values when the page is reopened. Scope 1–8 and Scope Peak are computed from the current wave settings, not from the live audio buffer.

Runs on MPC OS 3.10.1 or later (64-bit `file64` on MPC XL). Aimed at MPC OS 3.11. It does not run on the MPC Sample. A Windows VST2 build is for Ableton Live 12.

## Parameters

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 0 | Level | -24 to +6 dB | -6 dB | Output level. The MPC nudges parameter 0 on every load. |
| 1 | Drone | Free / MIDI | Free | Free stays on. MIDI sounds while a note is held. |
| 2 | Root | C1–C5 | C2 | Drone pitch before MIDI transpose and sequencer steps. |
| 3 | Sub Level | 0–100% | 0% | Level of the oscillator one octave down. |
| 4 | Cutoff | 40–16000 Hz | 1800 Hz | Low-pass cutoff. |
| 5 | Resonance | 0–100% | 15% | Filter resonance. |
| 6 | Attack | 1–4000 ms | 80 ms | Soft start. |
| 7 | Release | 5–6000 ms | 250 ms | Soft stop in MIDI mode. |
| 8 | Wave | Sine / Triangle / Saw / Square | Sine | Manual waveform. |
| 9 | Wave Src | Manual / Wave LFO / LFO 1 / LFO 2 | Manual | What steps the four slots. |
| 10–13 | Wave 1–4 | Sine / Triangle / Saw / Square / Skip | Sine, Saw, Square, Skip | Ordered morph slots. Skip drops that step. All Skip falls back to Wave. |
| 14 | Wave Sync | Off / On | Off | Wave LFO follows a note division when On. |
| 15 | Wave Rate | 0.01–8 Hz | 0.25 Hz | Wave LFO speed when Wave Sync is Off. Logarithmic knob. |
| 16 | Wave Div | 1/64 … 2/1 | 1/1 | Wave LFO division when Wave Sync is On. |
| 17 | Wave Fade | 0–100% | 35% | Crossfade at the end of each slot. |
| 18–22 | LFO1 Shape, Dest, Rate, Div, Depth | | sine, Filter, 0.35 Hz, 1/4, 40% | First drone LFO. Rate is 0.01–20 Hz, logarithmic. |
| 23–27 | LFO2 Shape, Dest, Rate, Div, Depth | | sine, Amp, 0.18 Hz, 1/2, 25% | Second drone LFO. Rate is 0.01–20 Hz, logarithmic. |
| 28–31 | LFO3 Shape, Rate, >Rate, >Dep | | sine, 0.07 Hz | Modulates LFO 1 rate and depth. Rate is 0.01–20 Hz, logarithmic. |
| 32–35 | LFO4 Shape, Rate, >Rate, >Dep | | sine, 0.11 Hz | Modulates LFO 2 rate and depth. Rate is 0.01–20 Hz, logarithmic. |
| 36 | Mod Sync | Off / On | Off | LFO 1 and 2 follow their Div when On. |
| 37 | Scope | Off / On | Off | Turns the static preview on. Off zeros Scope 1–8 and Scope Peak. |
| 38–45 | Scope 1–8 | -1 to 1 | 0 | Display-only samples of one preview cycle. Not automatable. |
| 46 | Scope Peak | 0 to 1 | 0 | Peak of that preview cycle. Not automatable. |
| 47 | Seq Mode | Off / Host / Free | Off | Off uses Root. Host follows song position. Free uses its own clock. |
| 48 | Seq Steps | 1–8 | 4 | How many steps play before the pattern wraps. |
| 49 | Seq Div | 1/64 … 2/1 | 1/4 | Length of one sequencer step. |
| 50–57 | Step 1–8 | -24 to +24 st | 0 | Semitone offset from Root for that step. |
| 58 | Glide | 0–5000 ms | 0 ms | Linear pitch glide. 0 is instant. |

Do not insert or reorder parameters.

Screen names are at most 12 characters. Value text is at most 8 characters.

Every sound parameter declares the default in the table above. A host reset or a new instance starts from those values. Scope 1–8 and Scope Peak are display-only; their stored defaults are 0.

LFO 1–4 Rate and Wave Rate use a logarithmic knob from 0.01 Hz. The screen shows two decimals, so 0.01 Hz, 0.25 Hz and 2.50 Hz are readable. An LFO at 0.01 Hz completes one cycle every 100 seconds. LFO 3 `>Rate` and LFO 4 `>Rate` scale the target rate in octaves; the result is clamped above 0 and below a safe top, so modulation cannot stall or blow up the LFO. Factory presets keep the same plain Hz values. A saved project restores those plain values when the old knob position no longer matches the new range.

Double-tap on a knob opens the MPC's large editor overlay. SDK 1.2 skins have no double-tap reset-to-default action.

## Pages

Amber UI kit, Q-Link groups in columns.

- `DRONE`: Cutoff, Resonance, Root, Sub Level, Attack, Release, Level, Drone.
- `WAVES`: Wave, Wave Src, the four slots, Wave Fade, Wave Sync, Wave Rate and Wave Div. Both rate and division stay on the page so the Q-Link columns stay intact.
- `SEQ`: Seq Mode, Seq Steps, Seq Div, Step 1–8 as bipolar faders, Glide as a fader.
- `LFO`: LFO 1 and LFO 2, plus Mod Sync.
- `MOD`: LFO 3 and LFO 4.
- `SCOPE`: Scope On/Off, Scope Peak, and eight bars for Scope 1–8. The label **Reopen page** means the preview updates when this page is opened again.

## Presets

Init, Soft Sine, Wave Cycle, Filter Swim, Amp Pulse, Sub Drone, Step Fifths, Free Glide.

Step Fifths uses Host mode, four quarter-note steps and a short glide. Free Glide uses Free mode and eight eighth-note steps.

## SCOPE preview

The hardware test on MPC XL / MPC 3.11.0.12 showed that Scope 1–8 and Scope Peak do reach the display, and that the values refresh when the tab is redrawn. They do not update live while the drone plays.

On the MPC XL:

1. Load Drone and open the SCOPE page.
2. Turn Scope On, then leave the page and open SCOPE again. The eight bars should show one cycle of the current wave.
3. Change Wave, Wave Src, Wave 1–4, Root, Sub Level, Cutoff or Resonance. Open SCOPE again. The bars should match the new shape.
4. Turn Scope Off, reopen SCOPE, and the bars sit at zero.

Manual Wave Src uses Wave. Any other Wave Src uses the first slot that is not Skip, or Wave if every slot is Skip. The preview uses Root, not MIDI transpose or the sequencer. It runs the same sub, low-pass and Level as the voice, for one representative cycle.

`python3 plugins/Drone/art.py` redraws `assets/scope_bar.png` (needs Pillow). The PNG is committed.

## Limits

- Free drone mode keeps sounding after all-notes-off, which is the point of a drone.
- Host sequencer mode needs the MPC transport playing and a valid song position. Stopped, it holds the current step.
- One instance is two morphing oscillators, one SVF, four control-rate LFOs and the sequencer. Confirm CPU on the device meter.
- Desktop VST2 has no touch skin. The host lists the parameters itself.
- SCOPE is a static preview. Reopen the page to see new values.

## Build

From the repository root:

```
python tools/build.py "plugins/Drone"
python tools/validate.py "plugins/Drone"
```

The folder to copy to the MPC is `plugins/Drone/build/Hubèrt - VST - Drone/`. Run the host-sim test before installing. A bad plugin can crash the MPC. See the repository README for Windows, install, and Ableton steps.
