# Validation checklist

## Automated (CI)

- **DSP tests (JUCE-free, Ubuntu):** 50 factory presets and range checks; dry unity at 0% mix; bypass unity; impulse response bounded and finite at 44.1/48/96/192 kHz; reverb tail decay; 100% wet level within −12…+3 dB of dry input for all 50 presets; default preset mix level close to unity; extreme-setting stability at 8/44.1/192/384 kHz; NaN/Inf input and parameter sanitising; DC blocking; modulation bounds; fractional-delay wrap/NaN regression.
- **Sanitizers (Ubuntu):** the DSP tests are also compiled with `-fsanitize=address,undefined` and run with leak detection; this is what found the delay read overflow.
- **Windows x64 VST3:** MSVC Release build, PE machine check (`0x8664`), `pluginval --strictness-level 10 --skip-gui-tests`, and a CTest editor smoke test that creates the real editor, resizes it to its minimum/default/maximum size and renders it offscreen. The smoke test was added after the editor owned its sliders incorrectly, which crashed FL Studio while it restored state.
- **macOS Universal AU:** Xcode Release build, `lipo -verify_arch arm64 x86_64`, ad-hoc `codesign --force --deep --sign -`, `codesign --verify --deep --strict`, copy to `~/Library/Audio/Plug-Ins/Components`, `killall -9 AudioComponentRegistrar`, `auval -v aufx DrRm DaPr` (with registrar retries).
- **Release job** (manual dispatch only) packages both artifacts and publishes them to the `v1.0.0` GitHub release.

Local DSP results and the historical notes below were produced before the current fixes; the CI run is the authoritative automated result.

## Not yet performed

- Opening the Windows VST3 in Cubase/FL Studio/Studio One/Reaper and the AU in Logic Pro on Apple Silicon and Intel.
- Listening tests on all 50 presets across vocals, keys, guitar, synths and drums; gain staging in a real mix.
- Host automation, session recall, undo/redo interactions with host program lists, user preset round-trips in every DAW, block sizes 32–2048.
- High-DPI appearance, typography, actual CPU/memory profiling, and pixel comparison against the approved design.
- Developer ID signing and notarisation for macOS (CI uses an ad-hoc signature).

## Design notes

DSP is a creative modulated FDN, not a physical room simulation. Decay is a nominal loop target; damping and DREAM change measured RT60. Drift is time-varying fractional delay, not independent pitch shifting. Tone is a simple two-band tilt. Mix is an equal-power crossfade and the wet path has a fixed make-up gain so 100% wet is roughly unity with the dry input. Wet output width beyond 100% can reduce mono compatibility. Dry and wet are linearly summed after the crossfade. The input and output are sanitised and bounded; no automatic limiter beyond the hard safety clamp. Loud presets require auditioning and gain staging.
