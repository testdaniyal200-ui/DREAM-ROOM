# Validation checklist

Local: standalone DSP impulse, decay, dry unity, bypass unity and bounded extreme-settings sine response at four sample rates; factory preset table count and ranges (see DSP test output). No native build toolchain with JUCE available; GitHub network lookup failed.

Required before release: successful CI builds; inspect Windows VST3 with pluginval and scan in Cubase/FL Studio/Studio One; AU validation in CI then open in Logic Pro on Apple Silicon and Intel; test mono/stereo; audio automation, state roundtrip, block sizes 32–2048, bypass ramp, presets, undo/redo, and user preset persistence; listen to all presets on vocals, keys, guitar, synths, drums; check high-DPI scaling, typography, button glyphs, actual CPU/memory, and compare actual GUI against selected design. No host checks have been performed here.

DSP is a creative modulated FDN, not a physical room simulation. Decay is a nominal loop target; damping and DREAM change measured RT60. Drift is time-varying fractional delay, not independent pitch shifting. Tone is a simple two-band tilt. Wet output width beyond 100% can reduce mono compatibility. Dry and wet are linearly mixed. The input and output are sanitized and bounded; no automatic limiter beyond the hard safety clamp. Loud presets require auditioning and gain staging.
