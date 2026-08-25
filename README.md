# Bass Amp Prototype

Private macOS VST3 bass-amplifier prototype with five amp profiles, four cabinet responses,
tracking/mix quality modes, seven style presets, and a dark-vintage interface.

![Bass Amp Prototype interface](docs/bass-amp-prototype.jpg)

## Build and test

Requirements: macOS 13+, Xcode, CMake, and network access for the pinned JUCE dependency.

```sh
./scripts/run-local-tests.sh
./scripts/validate-plugin.sh 5
./scripts/validate-plugin.sh 10
```

The test suite checks the DSP across sample rates and block sizes, state restoration, bypass,
quality switching, mono/stereo behavior, bounded output, and writes one offline WAV per preset to
`build/test-renders`.

## Preview and install

- Standalone preview: `build/BassAmpPrototype_artefacts/Release/Standalone/Bass Amp Prototype.app`
- VST3: `build/BassAmpPrototype_artefacts/Release/VST3/Bass Amp Prototype.vst3`

After validation, copy the VST3 bundle to `~/Library/Audio/Plug-Ins/VST3/`, then rescan plugins in
Ableton Live 12.
