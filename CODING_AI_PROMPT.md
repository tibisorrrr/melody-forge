# Prompt for a coding AI

Build a complete, GitHub-ready melody generator plugin called Melody Forge. I want to upload the repository to GitHub, download a compiled Windows VST3 release, install it, and find it in FL Studio's Plugin Manager. Deliver real source files and a working build pipeline. Do not stop at a design or pseudocode.

## Platform and deliverables

- Target Windows 10/11 x64 and the 64-bit desktop edition of FL Studio.
- Use C++17 or newer, JUCE 8 and CMake. Pin the JUCE version and document its license and the project's license. Use stable plugin identifiers that remain unchanged across releases.
- Build a VST3 instrument with MIDI output and silent stereo audio so FL Studio can scan it as a generator. Verify the actual host behavior. Document how to route its MIDI to another instrument using supported FL Studio routing. Include standard MIDI export as a reliable alternative when live routing is unavailable.
- Include CMakeLists.txt, source files, tests, README, license information, .gitignore and a GitHub Actions Windows build workflow. Produce a ZIP containing the complete .vst3 bundle. Publish that ZIP on tagged GitHub releases and make it available as a workflow artifact for ordinary builds.
- Never claim a build or FL Studio test passed unless you actually ran it. If host testing is unavailable, state the remaining checks clearly.

## Musical behavior

- Generate monophonic melodies in any of the twelve pitch classes. Support major, natural minor, major and minor pentatonic, Dorian and harmonic minor scales.
- Offer 1, 2, 4 and 8 bar patterns in 4/4. Provide octave, density, variation, swing, contour and random seed controls. Use a motif with repetition and controlled variation. Offer balanced, leaping and flowing contours.
- Keep notes in the selected scale and MIDI pitch range. Generate valid velocities, varied durations, rests and tasteful accents. Swing offbeats without placing notes outside the pattern or creating unintended overlaps.
- The same settings and seed must produce the same pattern. Generate and New Seed buttons should have clear behavior. Avoid generating fresh random notes on every audio callback.
- Synchronize playback to the host's tempo and musical position. Handle looping, stopping, seeking, pattern changes and playback restarts without stuck notes. Send note-offs for active notes when playback stops or jumps. Use sample offsets for MIDI events within each audio block.
- Export a standard .mid file with valid note-on and note-off pairs and the intended pattern length. The exported notes must match the preview and live generation.

## Interface and state

- Make a readable, polished interface with a dark background, clear labels and a piano-roll preview. Display key, scale, length and contour selections along with the performance controls.
- Include Generate, New Seed and Export MIDI actions. Make it clear when edits take effect. Use native file dialogs for export and report errors visibly.
- Save and restore settings with the FL Studio project. Keep the editor and processor consistent when the host restores state.
- Keep the audio callback responsive. Avoid blocking waits, disk access, UI work and unnecessary allocations in the callback. Share generated patterns safely between the UI and audio threads.

## Build and verification

- Provide exact local build commands for Visual Studio 2022 and CMake. Configure GitHub Actions to build x64 Release, run tests, package the complete VST3 bundle and attach the ZIP to releases for version tags.
- Test deterministic generation, every key and scale, boundary settings, MIDI pitch and velocity ranges, timing, note pairing and exported MIDI length. Add tests for scheduling across block boundaries, transport jumps and stopping where feasible.
- Provide installation steps for `C:\Program Files\Common Files\VST3\` and FL Studio's Options > Manage plugins > Find installed plugins. Explain that downloading the source ZIP does not install a compiled plugin.
- Provide a manual FL Studio checklist for scanning, loading, routing MIDI to a synth, changing tempo, stopping and seeking, saving and reopening a project, and importing an exported MIDI file.
- Return the complete repository and report exactly which checks you ran, their results and any remaining limitations.
