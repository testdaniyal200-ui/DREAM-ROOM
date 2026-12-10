# DREAM ROOM 1.0.0 — build and verification report

- **Date:** 2026-12-10 (rebuilt after the FL Studio editor crash fix)
- **Source:** branch `arena/8de52165-dream-room` at commit `2db3ceb63fcf2e92417c1b7c30d70cee569dcc6a`
- **CI run:** <https://github.com/testdaniyal200-ui/DREAM-ROOM/actions/runs/48452382466>
- **Release:** <https://github.com/testdaniyal200-ui/DREAM-ROOM/releases/tag/v1.0.0>

## Deliverables

| File | Size | SHA-256 |
| --- | --- | --- |
| `DREAM-ROOM-1.0.0-Windows-x64-VST3.zip` | 5,749,665 bytes | `04cccad18d43295008445c4942ca9440361ca0ff51908749f9136202bae6c89e` |
| `DREAM-ROOM-1.0.0-macOS-Universal-AU.zip` | 9,638,063 bytes | `e8a362ee7cb6905eba2e1e6352933b4de47d7c8f4148bc68c9d4e67d333e09e3` |

Both archives contain only the plugin bundle (no object files or linker by-products).

### Windows VST3

- Archive root: `DREAM ROOM.vst3/`
- Binary: `DREAM ROOM.vst3/Contents/x86_64-win/DREAM ROOM.vst3`, 9,457,664 bytes
- PE header: `MZ`, machine `0x8664` (x86-64), version 1.0.0
- Built with MSVC (Visual Studio 2022, x64) in Release configuration

### macOS AU

- Archive root: `DREAM ROOM.component/`
- Binary: `DREAM ROOM.component/Contents/MacOS/DREAM ROOM`, 14,966,704 bytes
- Universal Mach-O (fat, 2 slices):
  - `x86_64` — 7,634,656 bytes
  - `arm64` — 7,315,376 bytes
- `Info.plist`: type `aufx`, subtype `DrRm`, manufacturer `DaPr`, version 1.0.0 (0x10000),
  bundle id `com.daproduction.dreamroom`, minimum macOS 11.0, ad-hoc code signature
- Built with Xcode 16.4 (`-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64`, deployment target 11.0)

## Automated validation in this run

| Job | What ran | Result |
| --- | --- | --- |
| `dsp-tests` (Ubuntu 22.04) | JUCE-free CMake build, `ctest`, then the same tests under `-fsanitize=address,undefined` with leak detection | pass |
| `windows-vst3` | MSVC x64 Release build, `ctest` (DSP tests **plus an editor smoke test that creates, resizes and offscreen-renders the real editor**), PE machine assert (`0x8664`), `pluginval --strictness-level 10 --skip-gui-tests` | pass |
| `macos-au` | Xcode universal Release build, `ctest`, `lipo` architecture check, `codesign --force --deep --sign -`, `codesign --verify --deep --strict`, install into `~/Library/Audio/Plug-Ins/Components`, `auval -v aufx DrRm DaPr` | pass |
| `release` | packaged both bundles and uploaded them to the `v1.0.0` release | pass |

The address/undefined-behaviour sanitizer run is part of CI; it is what found the
fractional-delay read overflow that was also fixed in this build (see below).

## Installation

- **Windows:** copy `DREAM ROOM.vst3` to `C:\Program Files\Common Files\VST3\`.
  Restart the DAW and rescan if it does not appear.
- **macOS:** copy `DREAM ROOM.component` to `~/Library/Audio/Plug-Ins/Components/`
  (create the folder if needed), then run `killall -9 AudioComponentRegistrar` or
  restart the host.

## Notes and limitations

- The macOS bundle is **ad-hoc signed**, not Developer ID signed or notarised.
  If Gatekeeper quarantines the downloaded zip, clear the attribute:
  `xattr -dr com.apple.quarantine "DREAM ROOM.component"`.
- The Windows binary is not Authenticode-signed.
- Validation was performed automatically on GitHub-hosted runners. It has not been
  opened in a specific DAW (Cubase, FL Studio, Studio One, Reaper, Logic) or
  auditioned in a real mix — see `Documentation/Validation.md` for the remaining
  manual checks.
- The macOS AU is a **v2** Audio Unit (`.component`), not AUv3.

## Fixes included in 1.0.0

- **Wet level:** 100 % wet was 10–20 dB below the dry input; fixed wet make-up gain
  and an equal-power dry/wet crossfade, with per-preset level tests.
- **Fractional-delay read overflow:** a delay time a hair larger than the write
  position wrapped, in float, to exactly the buffer length and read one float past
  the delay line. The wrap is guarded, non-finite delay times are handled, and a
  regression test covers the boundary; ASan/UBSan now runs in CI.
- **FL Studio editor crash:** knob sliders were created as local `unique_ptr`s but never moved into the editor's control list, so they were deleted at the end of `add()` and `resized()` dereferenced a null pointer. FL Studio creates the editor while restoring state, which produced *"The Fruity Wrapper – DREAM ROOM plugin crashed while loading its settings"*. Ownership is fixed and the Windows editor smoke test now covers this path.
- **GUI:** cached pre-composited artwork and a scaled copy, partial repaints,
  working tooltips, bypass indicator, dimmed undo/redo, scalable button font,
  Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z, safe preset-load errors.
- **State/presets:** clipboard XML includes the factory slot and version, loaded
  state is size- and tag-validated, the slot index is clamped, and the host display
  is refreshed after program and state changes.
- **Processor:** the incoming MIDI buffer is no longer cleared, frequency knobs use
  a logarithmic range, and the DSP guards un-prepared delay lines and non-finite
  values.
- **CI:** a JUCE-free DSP job with sanitizers, JUCE caching, architecture assertions,
  pluginval for VST3, AU validation with registrar retries and full diagnostics,
  and a manual release job that also publishes a fetchable binaries tag.
