# Parallax64 // Op4Flix

4-operator FM synthesizer (VST3 + Standalone) built with [JUCE](https://juce.com), C++20.

- Free 4x4 FM modulation matrix with feedback, "solar system" performance view
- 6 operator waveforms, per-voice filter (LP12/LP24/BP/HP/Notch), 2 LFOs with envelopes
- POLY / MONO, glide (optionally legato only), per-voice stereo WIDTH
- 4 performance mod slots (velocity, modwheel, aftertouch, key), adjustable pitch-bend range
- 8-step arpeggiator, FX rack (dist, crush, phaser, chorus, EQ, delay, reverb), tube stage, master limiter
- 140+ factory presets in categories (KY BL PL BS LD BR OG PD AR FX PC), MIDI learn

## Build

Requirements: CMake 3.24+, a C++20 compiler (MSVC 2022+ on Windows), and a JUCE checkout.

```bash
git clone https://github.com/juce-framework/JUCE.git
git clone https://github.com/maxpower30303/Parallax64-Op4Flix.git
cd Parallax64-Op4Flix
cmake -S . -B build -DP64_JUCE_DIR=../JUCE
cmake --build build --config Release --target Parallax64Op4Flix_Standalone Parallax64Op4Flix_VST3
```

Results are in `build/Parallax64Op4Flix_artefacts/Release/` (`Standalone/` and `VST3/`).
The VST3 is not copied anywhere automatically; copy it to your VST3 folder.

Options:

| CMake option | Meaning |
|---|---|
| `-DP64_JUCE_DIR=<path>` | JUCE source tree (default `D:/AUDIO/JUCE`) |
| `-DP64_ASIO_SDK_DIR=<path>` | Steinberg ASIO SDK, Windows only. If it is not found the build simply has no ASIO. The SDK is not included and has its own licence. |

## Tests

A headless regression test loads every factory preset, renders notes and checks for NaN/Inf, hanging
notes, level spread, live parameter edits, idle skip, other sample rates and state save/load:

```bash
cmake --build build --config Release --target P64Test
build/P64Test_artefacts/Release/P64Test.exe          # add --trims to print per-preset level trims
```

## Licence

The source code of this repository is MIT licensed, see [LICENSE](LICENSE). Because the plugin is built
with JUCE, **binaries are distributed under the AGPLv3** (the same situation as other open-source JUCE synths).
Details, third-party components, the IBM Plex Mono font licence (OFL) and the ASIO notes:
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
