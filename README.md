# inMusic Remote Screen SDK

Draw on the touchscreen of an attached Akai Professional MPC or Force, and receive its touches,
from your own computer application over USB.

Supported products: Akai Professional MPC and Force. The full list is in `docs/protocol/protocol.md`, section 17, and is available at run
time from `irs_get_product()`.

Copyright 2026 inMusic Brands. Released under the MIT licence (`LICENSE.txt`), with no warranty.
Third-party components are listed, with their own licences, in `THIRD_PARTY_NOTICES.txt`.

## What is in the SDK

| Path | Contents |
| --- | --- |
| `include/inmusic/remote_screen.h` | The C API. Stable ABI; callable from any language with a C FFI. |
| `include/inmusic/remote_screen.hpp` | Header-only C++17 wrapper (RAII, exceptions). |
| `lib/macos/` | `libinmusic_remote_screen.dylib` and `libusb-1.0.dylib`, universal (Apple silicon and Intel), macOS 12 or later. |
| `lib/windows-x64/` | `inmusic_remote_screen.dll` / `.lib` and `libusb-1.0.dll`, 64-bit Windows 10 or later. |
| `docs/html/index.html` | API reference. |
| `docs/protocol/protocol.md` | The wire protocol specification, for implementing the protocol yourself. |
| `examples/` | C, C++ and Python examples, with a CMake project. |
| `CHANGES.md` | Version history. |
| `THIRD_PARTY_NOTICES.txt` | Licences of the open-source components shipped with the SDK. |

## Before you start

* Connect the product to the computer by USB and switch it to **controller mode** (sometimes
  called computer mode; see the product's user guide). In standalone mode the remote screen
  interface is not on the bus.
* Only one application at a time can open a device. Quit the MPC or Force desktop software
  first.
* **Windows:** no driver installation is needed. The device asks Windows to bind its generic
  WinUSB driver automatically.
* **macOS:** no driver or entitlement is needed for a normal (non-sandboxed) application. A
  sandboxed application needs the `com.apple.security.device.usb` entitlement.

## Quick start (C)

```c
#include <inmusic/remote_screen.h>

irs_context *ctx;
irs_context_create(&ctx);

irs_device *device = NULL;
irs_event e;
while (irs_context_wait_event(ctx, &e, -1)) {
    if (e.type == IRS_EVENT_DEVICE_ATTACHED && !device)
        irs_device_open(ctx, e.device_id, &device);

    if (e.type == IRS_EVENT_DEVICE_CONNECTED)
        irs_device_present_frame(device, pixels, 1280 * 4, IRS_PIXEL_FORMAT_BGRA32);

    if (e.type == IRS_EVENT_TOUCH)
        printf("touch %d at %d,%d\n", e.touch.index, e.touch.x, e.touch.y);
}
```

The library runs discovery and USB on its own threads and never calls your code from them:
everything arrives as an event from `irs_context_poll_event()` / `irs_context_wait_event()`. All
functions are thread-safe.

## Device details, MIDI and audio

`irs_context_get_device_info()` gives each device's product, USB serial number and USB port path
as soon as it is attached. Its firmware version and control protocol version follow shortly after
the session connects, announced by `IRS_EVENT_DEVICE_INFO_CHANGED`.

On MPC and Force products, controller mode makes the device one USB device that also presents
class-compliant MIDI (its pads, knobs and buttons) and a USB audio interface. The operating system drives
those, so use your usual MIDI and audio APIs. To pick out the ports of a particular device: their
names start with the device's USB product string (`usb_product_string`); the MIDI interface is
named "*product string* MIDI" and the audio interface "*product string* Audio". With several
identical devices attached, match on the USB serial number or port path through your platform's
API (for example CoreMIDI's `kMIDIPropertyUSBLocationID` on macOS).

## Gestures

Turn on gesture recognition for a device with `irs_device_set_gestures()` and the library reports
`IRS_EVENT_GESTURE` events, worked out from the touches the device already sends (no device or
firmware support is involved): tap, double tap, long press, one-finger drag (began, moved,
ended), two-finger scroll and pinch. Choose the ones you want with `IRS_GESTURE_BIT()`, or
`IRS_GESTURES_ALL`. Raw `IRS_EVENT_TOUCH` events keep arriving too, so you can use both.

```c
irs_device_set_gestures(device, IRS_GESTURE_BIT(IRS_GESTURE_TAP) | IRS_GESTURE_BIT(IRS_GESTURE_SCROLL));
...
if (e.type == IRS_EVENT_GESTURE && e.gesture.type == IRS_GESTURE_TAP)
    click(e.gesture.x, e.gesture.y);
```

A tap is reported when the finger lifts. A double tap reports both taps and then the double tap,
so that a single tap never has to wait to see whether a second follows.

## Diagnostics

* `irs_set_log_callback()` sends the library's log messages (device arrivals, connection changes,
  failures to claim a device, and at the debug level libusb's own messages) to your code. It is
  the one callback the library makes on its own threads. Without a callback, set the environment
  variable `IRS_LOG=debug` (or `info`, `warning`, `error`) to print them to stderr.
* `irs_device_get_stats()` returns counters for an open device: connections, frames sent, frame
  timeouts, touches, and bytes sent and received.

## Sending frames

There are two ways to draw:

* **`irs_device_present_frame()`** (recommended): pass the whole screen whenever you have drawn
  something new. The library compares it with what the device shows, sends only the 16 x 16 tiles
  that changed, and never waits: if the device is busy, it keeps only your newest frame and sends
  that as soon as it can, so the screen never lags behind your app. The
  `examples/cpp/touch_paint.cpp` example uses it.
* **`irs_device_send_frame()`**: pass the rectangles that changed yourself, for example when your
  UI toolkit already tracks them. It waits for the previous frame if the device is still busy;
  check `irs_device_is_ready_for_frame()` first to skip frames rather than wait.

Use one or the other for a device. The C example (`examples/c/test_pattern.c`) uses
`irs_device_send_frame()`.

## Building the examples

```sh
cmake -S examples -B build -DREMOTE_SCREEN_SDK_DIR=<path to this SDK>
cmake --build build
```

On macOS, the examples find the libraries next to themselves (`@loader_path`); the build copies
them. On Windows, the DLLs are copied next to the executables.

The Python example needs only Python 3 (it uses `ctypes`):

```sh
python3 examples/python/test_pattern.py
```

## Shipping your application

Ship both libraries with your application:

* macOS: put `libinmusic_remote_screen.dylib` and `libusb-1.0.dylib` in your bundle's
  `Contents/Frameworks` and add `@executable_path/../Frameworks` to your executable's run-path
  search paths. Sign them with your own identity.
* Windows: put `inmusic_remote_screen.dll` and `libusb-1.0.dll` next to your executable.

`libusb-1.0` is libusb, licensed under the GNU LGPL 2.1. It is a separate dynamic library so that you
meet the LGPL simply by shipping it unmodified with its licence (see `THIRD_PARTY_NOTICES.txt`).

## Versioning

The SDK follows semantic versioning. Check compatibility at run time with
`IRS_LIBRARY_IS_COMPATIBLE()`. Within major version 2, functions and enum values are only ever
added, and structures with a `struct_size` field only grow at the end.

## Support

Contact your inMusic developer relations representative.
