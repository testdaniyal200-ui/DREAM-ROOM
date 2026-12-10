# DREAM ROOM — D.A PRODUCTION

Native audio effect source package, v1.0.0.

## Build

The GitHub Actions workflow **DREAM ROOM native builds** produces:

- **Windows x64 VST3** — MSVC build, architecture-checked and validated with `pluginval --strictness-level 10`.
- **macOS Universal AU (AUv2)** — `arm64` + `x86_64`, ad-hoc signed and validated with Apple `auval`.

Run the workflow manually (**Actions → DREAM ROOM native builds → Run workflow**) to rebuild both plug-ins and publish/update the `v1.0.0` GitHub release. Normal pushes and pull requests build and validate the same targets without publishing a release. JUCE 8.0.8 is fetched automatically (and cached between runs), or set `-DDREAMROOM_JUCE_DIR=/path/to/JUCE` for a local checkout.

Local DSP-only build (no JUCE/network needed):

```
cmake -S . -B build-dsp -DDREAMROOM_DSP_ONLY=ON
cmake --build build-dsp --config Release
ctest --test-dir build-dsp -C Release --output-on-failure
```

Windows native build: `cmake -S . -B build -A x64` then `cmake --build build --config Release`.
macOS native build: `cmake -S . -B build -G Xcode '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'` then `cmake --build build --config Release`.

Install: copy `DREAM ROOM.vst3` to `C:\Program Files\Common Files\VST3\` on Windows, or `DREAM ROOM.component` to `~/Library/Audio/Plug-Ins/Components/` on macOS. The macOS build is ad-hoc signed, not Developer ID signed or notarized. Check JUCE licensing before distribution: commercial distribution may require a suitable JUCE license. This package does not contain JUCE or compiled plugin binaries.

## Signal flow

Stereo dry path → equal-power dry/wet blend; wet path → pre-delay → dual modulated fractional-delay chorus/drift → eight-line orthogonal feedback-delay network with damping → stereo width → low/high cut and tilt EQ → output trim. The wet path has a fixed make-up gain so that a 100% wet signal is roughly as loud as the dry input. DREAM scales effective reverb decay and modulation intensity. DEPTH scales modulation. Bypass ramps to dry. Mono is supported by summing the internally stereo processed result. No FFT, allocation, locks or UI drawing in the audio processing loop (the spectrum uses a UI-side FFT reading a relaxed atomic sample ring).

## Artwork and UI

The room image was independently generated without controls. No part of the selected reference was cropped or used as a control surface. Panels, title/labels, logo, knob faces and trim were created independently. Knob pointers, illumination arcs, visualizers and header controls are native JUCE graphics/controls. The layout uses a 1408 × 1056 virtual coordinate system; default editor size 1056 × 792; 4:3 resizing. The static assets are stored at nominal 2x editor resolution (the generated background was upsampled). `Artwork/Assembled-Preview.png` is a static mock assembly of the production assets, not an actual host screenshot; dynamic control rendering differs slightly. `Tools/create_art.py` recreates the procedural assets with Pillow, NumPy and locally installed fonts. Fonts are not distributed. The runtime embeds PNG artwork; Python is not needed to build. The static artwork is composited once into a cached background image (instead of redrawing dozens of large PNGs every frame), and the visualiser only repaints its own regions.

50 factory presets are embedded in C++ and separately provided in JSON, grouped into five categories. Arrows navigate factory presets and the preset button opens the grouped browser. Save/load user state uses a `.dreamroom` file. Copy copies parameter-state XML to the clipboard (including the current factory slot). Undo/redo is parameter editing via JUCE UndoManager (Ctrl/Cmd+Z, Ctrl/Cmd+Shift+Z or Ctrl+Y); host program changes and loaded user states are not guaranteed to be undoable. The preset name is the current factory slot; edited or loaded settings may show an asterisk. Session state includes parameters, the slot index and a state version.

## Verification status

- DSP tests pass at 8, 44.1, 48, 96, 192 and 384 kHz: dry unity, bypass unity, bounded impulse response, decaying tail, 100% wet level within −12…+3 dB of the dry input, equal-power mix level, DC blocking, NaN/Inf sanitising, parameter clamping, extreme-setting stability and modulation bounds.
- Windows x64 VST3 builds in CI and is checked for the correct PE architecture, then validated with pluginval (strictness 10, GUI tests skipped).
- macOS Universal AU builds in CI, is verified to contain both `arm64` and `x86_64`, ad-hoc signed, and validated with `auval`.
- Not yet verified: listening tests and host automation/session-recall checks in every DAW, CPU/memory profiling on target machines, and pixel comparisons against the approved design. The macOS build is not notarised. No claim of release readiness beyond the automated checks above.

## Fixes in this build

- **Wet level / mix law:** the wet path was 10–20 dB quieter than the dry signal at 100% mix. A fixed make-up gain plus an equal-power dry/wet crossfade restores a usable level and keeps the perceived loudness stable while adjusting Mix.
- **GUI performance:** the static artwork is pre-composited and cached; resizing caches a scaled copy; the 30 Hz timer repaints only the motion/spectrum regions and changed value labels instead of the whole editor.
- **GUI feedback:** tooltips now actually appear (a `TooltipWindow` is installed), bypassed state is indicated at the power button, unavailable undo/redo buttons are dimmed, and button text scales with the editor.
- **Keyboard:** Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z / Ctrl+Y undo and redo.
- **Copy preset:** the clipboard XML now includes the factory slot and state version, matching saved `.dreamroom` files.
- **State safety:** loaded state is size-limited and tag-checked, the slot index is clamped, and the host display is refreshed on program/state changes.
- **Host behaviour:** `processBlock` no longer clears the incoming MIDI buffer; frequency knobs use a logarithmic range; the DSP guards against un-prepared delay lines and still sanitises non-finite values.
- **Editor crash on creation:** each knob slider was created but never transferred into the editor's control list, so it was deleted at the end of `add()` and `resized()` dereferenced a null pointer. FL Studio creates the editor while restoring state, so this appeared as "The Fruity Wrapper – DREAM ROOM plugin crashed while loading its settings". The slider is now owned by the control, and a Windows CI editor smoke test renders the real editor to catch regressions.
- **Delay read out-of-bounds:** the fractional-delay reader could wrap to exactly the buffer length when a delay time was a hair larger than the write position, reading one float past the end (caught with AddressSanitizer, and a likely cause of intermittent Windows test failures). The wrap is now guarded and a regression test covers the boundary. ASan/UBSan runs in CI.
- **CI:** adds a fast JUCE-free DSP job, JUCE caching, binary architecture checks, pluginval for VST3, AU validation with registrar retries, and a manual-dispatch release job.
