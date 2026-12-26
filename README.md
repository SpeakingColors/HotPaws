<p align="center"><img src="packaging/icon/hotpaws-256.png" width="120" alt="Hot Paws logo"></p>

# Hot Paws Saturator

A multiband saturator: up to six ranges, each with its own style of heat. Free and open source, by Studio 87. For Linux, Windows and macOS. No AI.

<p align="center"><img src="docs/screenshot.png" width="900" alt="Hot Paws Saturator window"><br><sub>The playable mockup, with the real sound engine inside.</sub></p>

## Status
Design approved, the plugin is being built from it. The mockup in `docs/mockup/index.html` runs the real engine in your browser: download the repo, open that file, press Play and drag.

## What it does
- Up to six ranges with movable borders that add up exactly when nothing is driven.
- Ten styles: Tape, Tube, Hot Tube, Iron, Crunch, Fuzz, Fold, Mirror, Octave and Crush.
- Per range: Drive, Mix, Level, Tone, Dynamics, Width, and Feedback tuned to a tone.
- Movement: the beat or the level of the sound pushes the drive.
- Same level keeps every range as loud as it was, so you judge the colour and not the volume.
- Flames show how much is really happening in each range.

## Test
`node src_mock/test.js` measures the engine: the split, unwanted tones, loudness, feedback and wild settings.

## Privacy and licence
No telemetry, no network, no data collected. AGPL-3.0-or-later; the logo is not included, see LOGO.txt. Fonts: Barlow Condensed and JetBrains Mono (OFL).

This repository does not take issues or pull requests. You are welcome to fork it. Support: https://ko-fi.com/studio87
