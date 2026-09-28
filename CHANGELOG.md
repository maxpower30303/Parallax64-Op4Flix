# Changelog

## 0.3.95
- Headless regression test (`Tests/P64Test.cpp`, target `P64Test`): loads every factory preset, renders notes,
  checks NaN/Inf, hangs, clicks, level spread, live edits, idle skip, sample rates and state save/load.
- Level trims (`Source/PresetLevels.h`, generated with `P64Test --trims`): the whole bank now sits within about
  +-6 dB of the same loudness; the presets that hit 0 dBFS (Acid Square, Dirty EP, Screamer AT, ...) are quieter.
- The last four presets from 0.3.91 got their category names.

## 0.3.94
- Gain staging: master gain before the safety stage, linear up to 70 %, equal-power pan, voice output 0.6.
- LIMITER LED shows real gain reduction of the master limiter.

## 0.3.93
- Preset categories (KY BL PL BS LD BR OG PD AR FX PC), 79 new presets, previous/next preset buttons.

## 0.3.92
- Legato glide, band-limited saw/square/triangle tables, further DSP and GUI optimisations.

## 0.3.91
- Pitch-bend range, new presets using the new features.

## 0.3.90 -> changes on top of the original
- Performance: no allocations on the audio thread, sparse matrix, control-rate filter, idle skip, cheaper FX.
- POLY/MONO, GLIDE, six operator waveforms, WIDTH, performance mod slots, steal fix.
