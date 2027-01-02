# mpc-plugins

Hubèrt's plugins for Akai Professional MPC standalone hardware, built with the [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) by inMusic Brands, Inc. (MIT).

**Tempo Delay** is a stereo delay whose time follows the MPC tempo (straight, dotted and triplet divisions) or a free millisecond time, with feedback, mix, ping-pong, low cut and high cut in the feedback path, and optional tape saturation and wow. **Drone** is a mono instrument: one oscillator, optional sub, filter, waveform morphing, four LFOs down to 0.01 Hz, and a pitch step sequencer with glide. Both target **MPC XL** (64-bit, `file64` / arm64) on **MPC OS 3.11**. A Windows VST2 build is for trying the sound in **Ableton Live 12 Suite**.

Plugin support on the MPC is a **beta** feature. A plugin runs inside the MPC application. A crash in the plugin can freeze or restart the machine. **Run the host-sim test below before you copy anything onto the MPC.** inMusic does not test or support third-party plugins.

## What's in this repo

| Path | What it is |
|---|---|
| `plugins/Tempo Delay/` | Tempo Delay source, touch UI and factory presets. |
| `plugins/Drone/` | Drone instrument source, touch UI and factory presets. |
| `plugins/*/build/` | Created by the build. The MPC folder and the desktop VST2 land here. Not committed. |
| `framework/`, `tools/`, `templates/`, `ui-kit/`, `schemas/` | The inMusic SDK. |
| `examples/` | The SDK's own example plugins. |
| `docs/` | SDK documentation (devices, DSP, UI, install, legal). |
| `AGENTS.md`, `CLAUDE.md`, `.agents/skills/`, `.claude/skills/` | Instructions and skills for making the next plugin the same way. |
| `VERSION` | SDK version this tree was merged from (`1.2`). |

The SDK is the whole tree, not a subfolder. `python tools/build.py`, `AGENTS.md` and the skills all assume that layout. A git subtree under `sdk/` would move those paths and the next plugin would not be built the way the SDK describes.

## Tempo Delay

Project: `plugins/Tempo Delay`. Details, the parameter list and the eight presets are in [plugins/Tempo Delay/README.md](plugins/Tempo%20Delay/README.md).

Output folder after a build:

`plugins\Tempo Delay\build\Hubèrt - VST - Tempo Delay\`

That folder contains `plugin.json`, `version.xml`, `VST\tempo-delay-arm32.so`, `VST\tempo-delay-arm64.so` and `Plugin Skins`. MPC XL loads the arm64 file. Older 32-bit MPCs load the arm32 file from the same folder.

## Drone

Project: `plugins/Drone`. Details, the parameter list and the SCOPE preview are in [plugins/Drone/README.md](plugins/Drone/README.md). Drone is an instrument: it does not run on the MPC Sample. The SCOPE page shows one static cycle of the current wave; reopen the page to refresh it.

Output folder after a build:

`plugins\Drone\build\Hubèrt - VST - Drone\`

That folder contains `plugin.json`, `version.xml`, `VST\drone-arm32.so`, `VST\drone-arm64.so` and `Plugin Skins`. MPC XL loads the arm64 file.

## Windows: install Python, build, and test

PowerShell. The first build downloads the Zig compiler into `.sdk-tools` (needs a network). Python 3.9 or newer is enough; 3.12 matches what this was built with.

```powershell
winget install -e --id Python.Python.3.12
```

Close that window, open a new PowerShell, and check:

```powershell
python --version
```

If `python` is not found, use `py -3` in the commands below instead of `python`.

```powershell
git clone https://github.com/huubee/mpc-plugins.git
cd mpc-plugins
python tools/build.py "plugins/Tempo Delay"
.\.sdk-tools\host_sim.exe "plugins/Tempo Delay/build/native/tempo-delay.dll" test --seconds 3 --wav "plugins/Tempo Delay/build/test.wav"
python tools/validate.py "plugins/Tempo Delay"

python tools/build.py "plugins/Drone"
.\.sdk-tools\host_sim.exe "plugins/Drone/build/native/drone.dll" test --seconds 3 --wav "plugins/Drone/build/test.wav"
python tools/validate.py "plugins/Drone"
```

`test` must not print `FAIL`. Listen to the WAV if you want to hear the run. `validate.py` checks the arm32 and arm64 binaries. Warnings are printed as `WARN`; read them. Do not install on the MPC while a `FAIL` is still there. Drone in Free mode keeps sounding after the test notes end; that is expected.

The output folder name is `Hubèrt - VST - Drone` (UTF-8). A Windows console that is not using UTF-8 can print that name as `Hub�rt`; the folder on disk is still `Hubèrt`. `build.py` and `validate.py` ask the console for UTF-8 so the printed name matches.

This tree has a local patch on the SDK's `tools/host-sim/host_sim.cpp`: the `state` command reads stdin with `std::getline` instead of POSIX `getline`. Zig builds `host_sim.exe` for `x86_64-windows-gnu`, and that target has no POSIX `getline`. Without the patch, host_sim does not compile on Windows, `params.json` is not written, Plugin Skins are skipped, and the MPC shows only the generic parameter UI. If the parameter dump fails and there is no previous `params.json`, `build.py` now stops with an error instead of writing a skinless plugin folder. Keep this patch when you merge a later SDK.

The desktop VST2 for Ableton is a separate build (next section). It does not replace the MPC build.

## Install on the MPC

The MPC must be on **MPC OS 3.10.1 or later**. Check **Preferences → Info** and update first if it is older. This repo is aimed at **MPC OS 3.11** on MPC XL.

1. On the MPC: **Preferences → Enhancements**. Turn on **Enable Enhancements** and **External Plugin Support**. Read the warning. The plugin stays hidden until both are on.
2. Copy the whole plugin folder (`Hubèrt - VST - Tempo Delay` or `Hubèrt - VST - Drone`) into a folder named exactly `VST2 Plugins` at the top of a USB drive or SD card. Create `VST2 Plugins` if it is not there.
3. Plug the drive into the MPC. Tempo Delay is an insert effect under **External Plugins**. Drone is loaded as a plugin program on an instrument track.

### Over the network

`tools/mpc_remote.py` copies into a drive's `VST2 Plugins` folder. It needs the switches above, plus developer mode so the MPC's SSH server is on: **Preferences → Info**, tap the version value 3 times, the serial number 2 times, and the firmware version once. Turn developer mode off again when you are done on a network you do not control.

```powershell
python tools/mpc_remote.py 192.168.1.50 doctor
python tools/mpc_remote.py 192.168.1.50 add "plugins/Tempo Delay"
```

Use the MPC's IP address. `doctor` reports anything still missing. This only writes inside `VST2 Plugins`. SDK 1.2 can also find the MPC with `python tools/mpc_discover.py`.

On an **MPC Sample** (firmware 1.4.0 or later) the same effect loads as Knob FX, from the microSD card in SD Card Access mode, not over the network. Enable **Dev Enhancements (Beta)** and **Custom Plug-In Support** under **MIDI Config**. Steps: `docs/knob-fx.md`.

## Ableton Live 12 Suite (Windows)

This build has no MPC skin. Live shows its own parameter list. Live 12 still loads VST2 from a custom folder.

SDK 1.2 replaced `--target desktop` with `--desktop`. That flag adds desktop libraries into the same MPC plugin folder. Standalone MPCs ignore those extra files.

```powershell
python tools/build.py "plugins/Tempo Delay" --desktop --desktop-platforms windows-intel64
python tools/build.py "plugins/Drone" --desktop --desktop-platforms windows-intel64
```

The Windows DLL to copy is:

`plugins\Tempo Delay\build\Hubèrt - VST - Tempo Delay\VST\windows-intel64\tempo-delay.dll`

or, for the instrument:

`plugins\Drone\build\Hubèrt - VST - Drone\VST\windows-intel64\drone.dll`

Copy that DLL into a VST2 directory you choose, for example `C:\VST2`. Do not put it in a VST3 folder.

In Live 12:

1. **Options → Settings** (`Ctrl+,`) → **Plug-Ins** → **Plug-In Sources**.
2. Set **Use VST Plug-In Custom Folder** to **On**.
3. **Browse** to the folder that contains `tempo-delay.dll`.
4. Click **Rescan**. If it does not appear, hold **Alt** and click **Rescan**.
5. In the browser, open **Plug-Ins**. Load **Tempo Delay** on an audio track, or **Drone** on a MIDI track.

Tempo Delay still follows the host when Sync is On. There is no touch UI. MIDI notes on Drone transpose Root relative to middle C.

## Updating the SDK

`upstream` is https://github.com/inmusic-software/mpc-plugin-builder-sdk. This tree includes upstream `main` at `0e1866d` (SDK 1.2), merged into our history so a later update is a normal merge. That keeps `tools/`, `AGENTS.md` and the skills at the repository root.

```powershell
git remote add upstream https://github.com/inmusic-software/mpc-plugin-builder-sdk.git
git fetch upstream
git merge upstream/main
```

If `git remote add` says the remote already exists, skip that line. After the merge:

- Keep this README, and keep both copyright lines in `LICENSE` (inMusic Brands, Inc. and Hubert Huijbregts).
- Keep the short "This repository" note at the top of `AGENTS.md`.
- Keep the local Windows host_sim patch in `tools/host-sim/host_sim.cpp` (`std::getline` instead of POSIX `getline`) and the `build.py` error when the parameter dump cannot produce Plugin Skins. See the changelog.
- If the merge puts `.github/workflows/build-examples.yml` back, delete it again.

That workflow is the SDK's example build. It runs on GitHub-hosted Ubuntu, macOS and Windows runners for every push and pull request, which spends Actions minutes. This repo does not use paid GitHub Actions minutes and does not use required checks, so the workflow is not kept and no new workflows are added. Build on your PC with `tools/build.py`.

Do not commit `.sdk-tools/`, `build/` or `dist/`.

## Licence

MIT. See `LICENSE`. The fonts in `tools/fonts/` (Titillium Web and Roboto, used only by the preview tool) are under the SIL Open Font License 1.1 (see `tools/fonts/README.md`).

The SDK (framework, tools, docs, examples, UI kit) is copyright inMusic Brands, Inc. Plugins written in this repo are copyright Hubert Huijbregts. Both notices stay in `LICENSE`.

"VST" is a trademark of Steinberg Media Technologies GmbH. "MPC" and "Akai Professional" are trademarks of inMusic Brands, Inc. The SDK contains no code from Steinberg's VST SDK.
