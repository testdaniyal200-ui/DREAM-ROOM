DREAM ROOM 1.0.0 — D.A PRODUCTION

Contents
- `DREAM-ROOM-1.0.0-Windows-x64-VST3.zip` — 64-bit Windows VST3 bundle.
- `DREAM-ROOM-1.0.0-macOS-Universal-AU.zip` — Universal (Apple Silicon + Intel) AUv2 component.

Installation
- Windows: copy `DREAM ROOM.vst3` to `C:\Program Files\Common Files\VST3\`.
- macOS: copy `DREAM ROOM.component` to `~/Library/Audio/Plug-Ins/Components/`, then restart the host (or run `killall -9 AudioComponentRegistrar`).

Validation
- Windows VST3 built with MSVC x64 and checked with pluginval at strictness 10.
- macOS AU is universal (`arm64` + `x86_64`), ad-hoc signed and validated with Apple `auval`.
- The macOS build is ad-hoc signed, not Developer ID signed or notarized. Gatekeeper may ask for confirmation.
- See the repository README and Documentation/Validation.md for the full verification status.
