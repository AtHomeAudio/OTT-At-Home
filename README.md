# OTT At Home

A free 3-band upward/downward compressor in the style of the classic OTT, with all the extra controls and a STACK switch that puts up to 10 of them in a row. Built with JUCE: VST3 and Standalone on Windows, macOS and Linux, plus AU on macOS. From **At Home Audio**.

Free and open source under the GNU AGPLv3 (see [License](#license)). Made by At Home Audio, with the code written by Claude, an AI. See [Credits](#credits).

Not affiliated with Ableton or Xfer Records. "OTT" started out as a Multiband Dynamics preset in Ableton Live; this is an independent take on the idea, written from scratch.

## Download and install

Get the latest version from the [Releases page](https://github.com/AtHomeAudio/OTT-At-Home/releases). Pick the file for your system; **INSTALL.txt** inside has the details.

- **Windows:** copy `VST3\OTT At Home.vst3` into `C:\Program Files\Common Files\VST3`, then rescan in your DAW. `Standalone\OTT At Home.exe` runs without installing.
- **macOS** (Apple Silicon + Intel, macOS 11+): copy the VST3 to `~/Library/Audio/Plug-Ins/VST3` and the AU to `~/Library/Audio/Plug-Ins/Components`. The builds aren't notarized by Apple, so you need to run the one-time `xattr` command from INSTALL.txt, or macOS will call the plugin "damaged".
- **Linux:** copy the VST3 to `~/.vst3`.

## What's in it

The signal is split into low, mid and high bands (Linkwitz-Riley crossovers, phase-matched so the bands add back up flat). In every band, anything louder than the **DOWN** threshold gets pushed down hard, and anything quieter than the **UP** threshold gets pulled up. Then each band gets its make-up gain and they're mixed back together.

- **DEPTH:** how much of that you hear (the usual move is 20-40%).
- **TIME:** scales every attack and release. Lower is faster and crunchier.
- **UPWARD / DOWNWARD:** how much of each half of the compression you get.
- **IN GAIN / OUT GAIN**, and a gain knob per band.
- **The meters:** each band shows its level going in (thin grey bar) and coming out (coloured bar). Drag the pink (DOWN) and accent (UP) lines to move the thresholds; double-click one to reset it.
- **S / B** on each band: solo, or bypass (the band goes through untouched).
- **Bells & whistles:** both crossover frequencies, and the down and up ratios.
- **STACK:** 1 to 10 OTTs in a row, all with the same settings. Each one has a soft ceiling at +6 dBFS so ten of them can't run away to infinity.
- **SAFETY:** a soft ceiling just under 0 dBFS on the output. It lights up when it's catching peaks. Leave it on if you're stacking.

The default thresholds, ratios and times follow the classic preset's published settings. No latency. 12 factory presets (including "10 OTTs (why)"), your own presets, undo/redo, themes shared with the other At Home Audio plugins, window sizes from 75% to 200%.

## Build from source

You need CMake 3.22+ and a C++20 compiler: Visual Studio 2022+ on Windows, Xcode on macOS, GCC or Clang on Linux. If JUCE isn't at `C:\JUCE`, CMake downloads JUCE 9.0.1 for you (or pass `-DJUCE_DIR=/path/to/JUCE`).

```powershell
cmake -S . -B build
cmake --build build --config Release
```

- **macOS:** add `-G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` to the first line for a build that runs on both Apple Silicon and Intel.
- **Linux:** add `-DCMAKE_BUILD_TYPE=Release`, and install the packages listed in `.github/workflows/build.yml` first.

Built files land in `build/OttAtHome_artefacts/Release/` (VST3, AU, Standalone). `python tools/package.py` turns them into the same zip that goes on the Releases page, in `dist/`.

`build\Release\OttTest.exe <dir>` is the offline test tool. It checks every preset and stack size, that DEPTH 0 is flat, that silence stays silent, solo, state and undo, and screenshots the UI. Turn it off with `-DAHA_BUILD_TESTS=OFF`.

## Making a release

1. Bump `VERSION` in `CMakeLists.txt` and add a section for it to `CHANGELOG.md`.
2. Commit, then tag and push: `git tag v1.2.3` and `git push origin main v1.2.3`.
3. GitHub Actions builds Windows, macOS and Linux and creates a **draft** release with the three downloads, using the CHANGELOG section as release notes. Check it on the Releases page, then publish.

## Credits

- **At Home Audio**: the idea, feature design and direction, and testing in a real DAW.
- **Code**: written by Claude (Anthropic's AI assistant), directed and tested by At Home Audio. The full source is here, along with the test tool (`tools/RenderTest.cpp`).
- Built with [JUCE](https://juce.com). VST is a registered trademark of Steinberg Media Technologies GmbH.

## License

Copyright (C) 2026 At Home Audio

OTT At Home is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.

The full licence text is in [LICENSE](LICENSE). In short: you can use, change and share it, but anything you release that's built on it has to be open source under the same licence.

Third-party code: [JUCE](https://github.com/juce-framework/JUCE) (AGPLv3) and the Steinberg VST3 SDK (MIT, included with JUCE).
