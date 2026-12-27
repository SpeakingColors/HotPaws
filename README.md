<p align="center"><img src="packaging/icon/hotpaws-256.png" width="120" alt="Hot Paws logo"></p>

# Hot Paws Saturator

A multiband saturator: up to twelve bands, each with its own style of heat. Free and open source, by Studio 87. For Linux, Windows and macOS (VST3 and standalone app). No AI.

<p align="center"><img src="docs/screenshot.png" width="900" alt="Hot Paws Saturator window"><br><sub>The real plugin window.</sub></p>

**[Download the latest release](https://github.com/SpeakingColors/HotPaws/releases)**. [Manual (PDF)](docs/HotPaws-manual.pdf)

## What it does
- 1 to 12 bands with movable borders that add up exactly when nothing is driven. Right click a band for bypass, solo, mute, split, join, copy and paste.
- 48 styles in 12 types: clean, analog and digital saturation, tape, tubes, transistors, analog and digital clippers, distortion, fuzz, folders and lo-fi.
- Per band: Drive, Mix, Level, Tone, Dynamics, Feedback tuned to a tone, Width, and Turbo for extra wide stereo.
- Movement: the beat or the level of the sound pushes the drive. Surge adds a burst of level each time the drive moves.
- Auto gain keeps every band as loud as it was, so you judge the colour and not the volume.
- Flames show how much is really happening in each band, in fire or in blue and purple.

## Install
One zip for all systems. Linux: open the `linux` folder and double click `HotPaws-Setup`. Windows: run the `.exe`. macOS: open the `.pkg`. Details, removing and the "unknown publisher" warning: `INSTALL.txt`. Works offline.

## Build
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build` (JUCE is fetched by CMake). Playable mockup with the same engine: `docs/mockup/index.html`. `engine_test` measures the split, unwanted tones, clicks and wild settings, and checks that the plugin and the mockup sound the same.

## Privacy and licence
No telemetry, no network, no data collected. AGPL-3.0-or-later; the logo is not included, see LOGO.txt. Fonts: Barlow Condensed and JetBrains Mono (OFL).

This repository does not take issues or pull requests. You are welcome to fork it. Support: https://ko-fi.com/studio87
