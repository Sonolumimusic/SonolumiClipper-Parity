# Sonolumi Clipper — pre-release QA checklist

## Automated (done on Windows)
- [x] pluginval strictness 10 — SUCCESS
- [x] Offline DSP suite — ceiling, aliasing, bypass, latency, M/S, DC, multiband, CPU
- [x] Luminosity response probe
- [x] Material probe across seven sources
- [x] Real-audio head-to-head against two commercial clippers
- [x] Input / output mute, power bypass, true bypass — silent / bit-clean

## Per-platform
- [ ] macOS VST3 + AU build (universal), AUval clean
- [ ] macOS pkg signed and notarised, tested on a clean machine
- [ ] Windows installer signed, tested on a clean machine without dev tools
- [ ] AAX build and Pro Tools validation (requires Avid SDK)

## DAW compatibility
Test at 44.1 / 48 / 96 / 192 kHz and 64 / 128 / 256 / 512 sample buffers:
- [ ] Ableton Live
- [ ] FL Studio
- [ ] Reaper
- [ ] Cubase
- [ ] Logic Pro (macOS)
- [ ] Pro Tools (AAX)

## Functional pass
- [ ] All eleven modes load and sound correct
- [ ] Four-band crossovers drag, right-click entry, double-click reset
- [ ] Per-band threshold offsets, mute, solo, GR meters
- [ ] LINK, M/S, DELTA, A/B including neutral B reference
- [ ] Oversampling 1x–32x and phase modes
- [ ] Standalone import / play / pause / stop / loop / export
- [ ] Presets load cleanly from init state
- [ ] GUI at minimum and maximum window sizes

## Store submission
- [ ] Licensing provider integrated and demo policy enabled
- [ ] Product copy, screenshots, audio demos, system requirements
- [ ] EULA, privacy policy, refund/support terms
- [ ] Version number and changelog
