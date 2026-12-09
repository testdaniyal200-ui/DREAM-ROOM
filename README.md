# DREAM ROOM — D.A PRODUCTION
Native audio effect source package, v1.0.0 development candidate.

## Build
Extract the archive into the root of a GitHub repository, including `.github`. Enable Actions, select **DREAM ROOM native builds**, and click **Run workflow**. The Windows job builds x64 VST3, and the macOS job builds a Universal AU (arm64 + x86_64). Successful jobs provide separate downloadable artifacts. Internet access is required to fetch JUCE 8.0.8, or set `-DDREAMROOM_JUCE_DIR=/path/to/JUCE` for a local checkout. Check JUCE licensing before distribution: commercial distribution may require a suitable JUCE license. This package does not contain JUCE or compiled plugin binaries.

Local DSP-only build (no JUCE/network):
```
cmake -S . -B build-dsp -DDREAMROOM_DSP_ONLY=ON
cmake --build build-dsp --config Release
ctest --test-dir build-dsp -C Release --output-on-failure
```

Windows native build: `cmake -S . -B build -A x64` then `cmake --build build --config Release`.
macOS native build: `cmake -S . -B build -G Xcode '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'` then `cmake --build build --config Release`.

## Signal flow
Stereo dry path → blend/output; wet path → pre-delay → dual modulated fractional-delay chorus/drift → eight-line orthogonal feedback-delay network with damping → stereo width → low/high cut and tilt EQ → dry/wet blend and output trim. DREAM scales effective reverb decay and modulation intensity. DEPTH scales modulation. Bypass ramps to dry. Mono is supported by summing the internally stereo processed result. No FFT, allocation, locks or UI drawing in the audio processing loop (the spectrum uses a UI-side FFT reading a relaxed atomic sample ring).

## Artwork and UI
The room image was independently generated without controls. No part of the selected reference was cropped or used as a control surface. Panels, title/labels, logo, knob faces and trim were created independently. Knob pointers, illumination arcs, visualizers and header controls are native JUCE graphics/controls. The layout uses a 1408 × 1056 virtual coordinate system; default editor size 1056 × 792; 4:3 resizing. The static assets are stored at nominal 2x editor resolution (the generated background was upsampled). `Artwork/Assembled-Preview.png` is a static mock assembly of the production assets, not an actual host screenshot; dynamic control rendering differs slightly. `Tools/create_art.py` recreates the procedural assets with Pillow, NumPy and locally installed fonts. Fonts are not distributed. The runtime embeds PNG artwork; Python is not needed to build.

50 factory presets are embedded in C++ and separately provided in JSON, grouped into five categories. Arrows navigate factory presets and the preset button opens the grouped browser. Save/load user state uses a `.dreamroom` file. Copy copies parameter-state XML to the clipboard. Undo/redo is parameter editing via JUCE UndoManager; host program changes and loaded user states are not guaranteed to be undoable. The preset name is the current factory slot; edited or loaded settings may show an asterisk. Session state includes parameters and slot index.

## Verification status
Standalone DSP tests passed locally at 44.1, 48, 96, 192 kHz. Native JUCE compilation, VST3 scanning, AU validation, host automation, session recall, UI appearance in actual DAWs, preset listening tests and CPU profiling are not yet verified. CI is configured to compile and run DSP tests and AU validation, but was not executed in this environment. No claim of release readiness. The visual design is an independent reconstruction, not pixel-identical to the approved concept. The generated background and original reference differ in lighting/geometry; the main knob has procedural cloud texture. Mac artifacts are ad-hoc signed in CI, not Developer ID signed/notarized. See Documentation for details.
