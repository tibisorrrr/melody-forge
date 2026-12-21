# Melody Forge

A Windows x64 VST3 melody generator for use in FL Studio and other hosts that support VST3 MIDI output. It generates a repeating, tempo-synced monophonic melody and exports standard MIDI files. It produces silent stereo audio so the host can load it as an instrument. Route its MIDI output to a synth to hear it.

## Features

- Twelve keys and six scales, including major, natural minor, pentatonic, Dorian and harmonic minor
- One, two, four or eight bars in 4/4
- Balanced, leaping and flowing pitch contours
- Octave, density, variation, swing and seed controls
- Deterministic generation, a piano-roll preview and MIDI export
- Host-tempo playback, looping and saved plugin settings

## Download and install on Windows

1. Open the repository's **Releases** page and download `Melody-Forge-Windows-x64.zip` from a published release. If there is no release yet, open **Actions**, select **Windows VST3 build**, and download the artifact from a successful run. GitHub may require sign-in for artifacts.
2. Extract the ZIP. Copy the entire `Melody Forge.vst3` bundle into `C:\Program Files\Common Files\VST3\`. Windows may ask for administrator permission. Keep the bundle's internal files together.
3. In FL Studio, open **Options > Manage plugins**. Enable **Verify plugins** if available and select **Find installed plugins**. Search for **Melody Forge** in the Plugin Database or plugin picker and add it as a generator.
4. Open Melody Forge, select settings, and click **Generate**. Start FL Studio's transport. For sound, route its MIDI output to a compatible instrument using Patcher's event connections or matching MIDI ports in the plugin wrappers where supported. The exact routing depends on the target instrument and FL Studio version. If routing is unavailable, click **Export MIDI** and import the `.mid` file into your instrument's Piano Roll.

The plugin has no built-in synthesizer. Playback requires the host to provide transport position and tempo. Settings take effect when you click Generate. New seed generates immediately. The preview shows the last generated pattern.

## Put this project on GitHub

Upload the contents of this folder to the repository root, including `.github/workflows/windows.yml`. The CMakeLists.txt file must be at the root. A source ZIP downloaded from GitHub does not contain a compiled plugin.

Push to `main` or run **Actions > Windows VST3 build > Run workflow** to build and test. To publish a downloadable release, create and push a tag such as `v1.0.0`. The workflow builds the plugin and attaches the ZIP to the release. GitHub Actions must be enabled for the repository. Review the build log if a run fails.

## Build locally

Install Visual Studio 2022 with the Desktop development with C++ workload, the Windows SDK, CMake 3.22 or later, and Git. From a developer terminal in the project folder run

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The bundle is in `build/MelodyForge_artefacts/Release/VST3/`. CMake downloads JUCE 8.0.6 during configuration. The generator tests cover determinism, scale membership, note ranges and timing. They do not verify FL Studio integration. Test scanning, playback, routing, stop/seek behavior and MIDI import in FL Studio before distributing a release.

## Licensing

This project is intended for distribution under GNU AGPL version 3 or later. JUCE is separately available under its applicable open-source or commercial license. Review [JUCE licensing](https://juce.com/legal/juce-8-licence/) before distributing binaries. If you choose a commercial JUCE license, confirm the applicable terms for your distribution.
