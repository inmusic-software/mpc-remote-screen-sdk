# Version history

## 2.0.0 (2026)

A new major version. **Not source- or binary-compatible with 1.x.**

- New C API (`remote_screen.h`) with a stable ABI, usable from any language with a C FFI, and a
  header-only C++17 wrapper (`remote_screen.hpp`). The 1.x `Akai::RemoteScreen` C++ API has been
  retired.
- Shipped as a shared library (macOS universal dylib; Windows x64 DLL with a static C runtime), so
  applications no longer have to match the SDK's compiler, runtime library or build configuration.
  Only the C API is exported.
- No threading integration is required: the library owns its threads, and delivers device,
  connection, touch and power-button events through a queue you poll or wait on. Every function is
  thread-safe. (Replaces `TaskRunner`, `UIThreadTaskRunner` and `BackgroundThreadTaskRunner`.)
- One context discovers every supported product (1.x needed one `Discovery` per device type).
- Supported products: MPC X / X SE, MPC XL, MPC Live, Live II, Live III, MPC One, One+, One (Gen 2),
  MPC Key 61, Key 37, Key 37 (Gen 2), Force. Denon DJ and Numark products are no longer
  supported.
- Corrected: the 1.x `AkaiMpcXL` type actually discovered the MPC X SE.
- Frames are sent from your own pixel buffer, in RGB24, BGR24, RGBA32 or BGRA32, with dirty
  rectangles. The library re-sends your last frame automatically after a reconnection.
- New: screen brightness and screensaver control.
- New: device details: USB serial number, USB port path, and the device's firmware and control
  protocol versions (`IRS_EVENT_DEVICE_INFO_CHANGED`), which also help to find the device's own
  MIDI and audio ports.
- New: `irs_device_present_frame()`: pass whole frames at any rate; the library sends only the tiles that
  changed and never waits, keeping just the newest frame while the device is busy.
- New: gesture recognition in the library (`irs_device_set_gestures()`, `IRS_EVENT_GESTURE`): tap,
  double tap, long press, drag, two-finger scroll and pinch, from the device's ordinary touches.
- New: diagnostics: a log callback (`irs_set_log_callback()`, or `IRS_LOG=debug`) and per-device
  statistics (`irs_device_get_stats()`).
- Removed: the DjDisplay library-browser renderer, jog-wheel displays and the waveform overlay.
  Applications draw their own interface.
- Device discovery polls the bus once a second on every platform, replacing libusb hotplug, which
  was the source of most 1.x hotplug problems.
- New: the wire protocol specification (`docs/protocol/protocol.md`).
- Licensed under the MIT licence.
- macOS: universal (Apple silicon and Intel), macOS 12 or later. Windows: x64, Windows 10 or later.
  32-bit Windows is no longer supported.

## 1.0 – 1.45 (2016 – 2024)

The 1.x SDK was a C++ static library supplied under NDA, with an `Akai::RemoteScreen` API, a
DjDisplay library-browser renderer and jog-wheel display support. It is superseded by 2.0.
