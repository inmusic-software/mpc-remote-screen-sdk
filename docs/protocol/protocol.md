# inMusic Remote Screen Protocol

**Wire protocol specification, revision 1**

Copyright 2026 inMusic Brands. Published under the MIT licence; see LICENSE.txt in the SDK.

---

## Contents

1. [Introduction](#1-introduction)
2. [Conformance language](#2-conformance-language)
3. [Overview and layering](#3-overview-and-layering)
4. [Data types and endianness](#4-data-types-and-endianness)
5. [USB transport](#5-usb-transport)
6. [Reserved](#6-reserved)
7. [Message framing](#7-message-framing)
8. [Service multiplexing](#8-service-multiplexing)
9. [Session lifecycle](#9-session-lifecycle)
10. [Ping-pong service (keepalive)](#10-ping-pong-service-keepalive)
11. [Control service](#11-control-service)
12. [Remote screen service (image stream)](#12-remote-screen-service-image-stream)
13. [Touch input service](#13-touch-input-service)
14. [Message block service (reserved)](#14-message-block-service-reserved)
15. [Versioning and compatibility](#15-versioning-and-compatibility)
16. [Error handling](#16-error-handling)
17. [Device table](#17-device-table)
18. [Known limitations](#18-known-limitations)
19. [Appendix A: Worked byte examples](#appendix-a-worked-byte-examples)

---

## 1. Introduction

The Remote Screen protocol lets a desktop computer (the **host**) drive the built-in touchscreen of
an attached Akai Professional MPC or Force (the **device**) and receive that screen's touch
input.

The host renders the user interface. It sends compressed pixel rectangles to the device, which
displays them. The device sends touch events back. A small control channel carries the version
handshake, screen brightness, screensaver state, the clock, battery status, the hardware power key
and mode changes. A keepalive ("ping-pong") channel detects when either side goes away.

The protocol runs over a vendor-specific USB interface. It is only present while the device is in
**controller mode** (also called "computer mode"); see [5.1](#51-when-the-interface-is-present).

This document describes the protocol as implemented by inMusic's own host software and device
firmware. Behaviour that implementations must allow for is
described in [Known limitations](#18-known-limitations).

## 2. Conformance language

The key words **MUST**, **MUST NOT**, **REQUIRED**, **SHOULD**, **SHOULD NOT**, **RECOMMENDED**,
**MAY** and **OPTIONAL** are to be interpreted as described in RFC 2119 and RFC 8174 when, and only
when, they appear in bold capitals.

"Host" means the computer application. "Device" means the MPC or Force. Statements describing
what "current devices" or "the reference host" do are informative: they describe inMusic's
implementation so that you can interoperate with it.

## 3. Overview and layering

```
   HOST (computer)                                        DEVICE (MPC / Force)
 +-------------------------------------------------+   +-------------------------------------------------+
 | Services                                        |   | Services                                        |
 |  0 Control      key/value strings      <---->   |   |  0 Control                                      |
 |  1 PingPong     keepalive              <---->   |   |  1 PingPong                                     |
 |  2 RemoteScreen pixel rectangles       ----->   |   |  2 RemoteScreen  (decode + display)             |
 |  3 TouchInput   touch events           <-----   |   |  3 TouchInput    (touch panel)                  |
 |  4 MessageBlock opaque (reserved)      <---->   |   |  4 MessageBlock                                 |
 +-------------------------------------------------+   +-------------------------------------------------+
 | Service multiplexing: 1-byte service UID        |   | Service multiplexing                            |
 +-------------------------------------------------+   +-------------------------------------------------+
 | Message framing: u32 little-endian length       |   | Message framing                                 |
 +-------------------------------------------------+   +-------------------------------------------------+
 | USB: vendor interface FF/01/00                  |   | USB gadget function (Linux FunctionFS)          |
 |   bulk OUT  (large messages, host -> device)    |==>|                                                 |
 |   bulk IN   (large messages, device -> host)    |<==|                                                 |
 |   intr OUT  (<= 64-byte messages, host -> dev)  |==>|                                                 |
 |   intr IN   (<= 64-byte messages, dev -> host)  |<==|                                                 |
 +-------------------------------------------------+   +-------------------------------------------------+
```

A **message** is a length-prefixed block of bytes ([7](#7-message-framing)). The first byte of
every message's payload is a **service UID** ([8](#8-service-multiplexing)). The rest of the payload
belongs to that service.

All messages are independent: there is no request ID, no sequence number, no acknowledgement and no
retransmission at the protocol level. USB bulk and interrupt transfers provide reliable, ordered
delivery per endpoint.

## 4. Data types and endianness

All multi-byte integers and floats are **little-endian**, in every layer.

| Type   | Size | Encoding |
|--------|------|----------|
| `u8`   | 1    | Unsigned byte. |
| `u16`  | 2    | Unsigned, little-endian. |
| `u32`  | 4    | Unsigned, little-endian. |
| `i32`  | 4    | Two's complement, little-endian (same bytes as `u32`). |
| `u64`  | 8    | Unsigned, little-endian. |
| `f32`  | 4    | IEEE 754 binary32, stored as its 32-bit pattern, little-endian. |
| `string` | 4 + n | `u32` byte count *n*, then *n* bytes of UTF-8. No terminator, no padding. An empty string is `00 00 00 00`. |

Decimal numbers carried inside control-message strings are plain ASCII (for example `"28"`,
`"1732190400000"`).

## 5. USB transport

### 5.1 When the interface is present

The device exposes the remote screen interface only while it runs in controller mode. When the
device switches to controller mode, it disables its standalone-mode USB gadget, switches its
internal USB routing, and creates a new composite USB gadget that contains the remote screen
function. When it leaves controller mode (for example after the host sends
`smex.restart.standalone`, [11.4](#114-message-catalogue)), the gadget is torn down and the device
disappears from the bus.

Depending on the product, the same composite USB device can also carry other functions alongside
the remote screen interface: USB Audio Class 2 audio, USB MIDI (the product's control surface), and
USB mass storage (internal drive, SD card). On other products the control surface appears as a
separate USB device through the product's internal hub. Hosts **MUST** ignore functions they do not
use, and **MUST NOT** assume a fixed interface number for the remote screen interface.

### 5.2 Device descriptor

| Field | Value |
|-------|-------|
| `idVendor` | Brand vendor ID ([17](#17-device-table)). |
| `idProduct` | Remote screen product ID ([17](#17-device-table)). |
| `bcdDevice` | `0x0101` on current firmware. `0x0102` means the device can decode zstd-compressed image data ([12.5](#125-compression)). |
| `iManufacturer` | Brand vendor string, for example `"Akai Professional"`. |
| `iProduct` | The product's remote screen name, for example `"MPC Live III"` or `"MPC X SE"` ([17](#17-device-table)). |
| `iSerialNumber` | The unit's serial number, or `"<None Stored>"` if none is programmed. |
| Configuration | One configuration, value 1, `bmAttributes = 0xC0` (self-powered). |

The remote screen interface is one function of a composite device. On MPC and Force products the
same configuration also carries, depending on the product:

* a USB MIDI function, interface string `"<iProduct> MIDI"`, carrying the pads, knobs and buttons;
* a USB Audio Class 2 function, interface string `"<iProduct> Audio"`;
* a mass storage function exposing the unit's drives.

These are standard class functions, driven by the host operating system. They are not part of this
protocol, but because they share the device's VID, PID, serial number and bus location, a host can
use those to find the MIDI and audio ports that belong to a particular remote screen.

### 5.3 Remote screen interface

Hosts **MUST** locate the interface by class triple, not by number:

| Field | Value |
|-------|-------|
| `bInterfaceClass` | `0xFF` (vendor specific) |
| `bInterfaceSubClass` | `0x01` (inMusic remote screen) |
| `bInterfaceProtocol` | `0x00` |
| `bNumEndpoints` | 4 |
| `iInterface` | `"<vendor string> Remote Screen"`, for example `"Akai Professional Remote Screen"` |

Endpoints, in descriptor order:

| # | Nominal address | Type | Direction | wMaxPacketSize FS / HS / SS | bInterval FS / HS / SS |
|---|-----------------|------|-----------|-----------------------------|------------------------|
| 1 | `0x81` | Bulk | IN (device to host) | 64 / 512 / 1024 (SS `bMaxBurst` 15) | n/a |
| 2 | `0x02` | Bulk | OUT (host to device) | 64 / 512 / 1024 (SS `bMaxBurst` 15) | n/a |
| 3 | `0x83` | Interrupt | IN | 64 / 64 / 64 | 1 / 4 / 4 |
| 4 | `0x04` | Interrupt | OUT | 64 / 64 / 64 | 1 / 4 / 4 |

The addresses above are the ones the device's function declares. The device's USB controller can
renumber endpoints when it builds the composite descriptor, so hosts **MUST** find the endpoints by
transfer type and direction (as the reference host does), not by address.

A host **MUST** have a bulk IN and a bulk OUT endpoint to use the interface. If the interface has
no interrupt OUT endpoint, a host **MUST** send interrupt-class messages on bulk OUT instead (the
reference host does this). Current devices always provide all four endpoints.

### 5.4 Which endpoint carries what

There are two classes of message:

* **Bulk messages** may be up to 4 MiB ([7.2](#72-size-limits)). Hosts send them on bulk OUT;
  devices send them on bulk IN.
* **Interrupt messages** are small, latency-sensitive messages of at most 64 bytes *including* the
  4-byte length prefix. Hosts send them on interrupt OUT; devices send them on interrupt IN.

| Service | Direction | Endpoint used by current implementations |
|---------|-----------|-------------------------------------------|
| Control | both | bulk |
| PingPong | both | interrupt |
| RemoteScreen | host to device | bulk |
| TouchInput | device to host | interrupt |
| MessageBlock | both | bulk (or interrupt for small "priority" blocks) |

Receivers **MUST** accept any message on either endpoint in a given direction: both endpoints feed
the same framing parser and service router. Each endpoint has its own independent reassembly state
([7.3](#73-reassembly)), so messages on different endpoints can be interleaved.

### 5.5 Windows driver binding

The device advertises Microsoft OS 1.0 descriptors: the OS string descriptor carries the signature
`"MSFT100"` with vendor code `0x10`, and the remote screen function carries an Extended Compat ID
descriptor (`wIndex = 4`) with `CompatibleID = "WINUSB"` for its first interface. Windows therefore
binds the WinUSB driver to the remote screen interface automatically, with no INF file. libusb
(and other WinUSB-based stacks) can then open it. No Extended Properties descriptor
(`DeviceInterfaceGUID`) is provided.

On macOS and Linux no driver is needed. The interface is vendor-specific, so no class driver claims
it.

### 5.6 Opening the device

The reference host does the following, and third-party hosts **SHOULD** do the same:

1. Find a USB device whose VID:PID is in the [device table](#17-device-table), or that has an
   interface with the triple `FF/01/00`.
2. Open it, read configuration descriptor index 0, find the `FF/01/00` interface with bulk IN and
   bulk OUT endpoints, and claim that interface.
3. Keep the following IN transfers queued at all times: 24 transfers of 512 bytes on bulk IN, and
   8 of 512 bytes on interrupt IN. (Any IN buffer **SHOULD** be a multiple of the endpoint's
   `wMaxPacketSize`; see [Known limitations](#18-known-limitations) for SuperSpeed.)
4. Start the session ([9](#9-session-lifecycle)).

Only one host process can claim the interface at a time.

The reference host waits 0.5 s after it first detects the product's control surface before it
opens the remote screen interface, because the product's USB functions do not enumerate in a fixed
order.

## 6. Reserved

Section 6 is reserved. Shipping devices use the USB transport only.

## 7. Message framing

### 7.1 Message layout

Each message on a USB endpoint is:

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0 | 4 | `length` | `u32`. Number of bytes that follow (the payload). Does not include itself. |
| 4 | `length` | `payload` | Starts with the 1-byte service UID ([8](#8-service-multiplexing)). |

A sender writes one whole message per USB transfer: the 4-byte length and the payload are submitted
as a single bulk or interrupt transfer.

### 7.2 Size limits

| Message class | Maximum total size (length prefix + payload) |
|---------------|-----------------------------------------------|
| Bulk | 4 194 304 bytes (4 MiB) |
| Interrupt | 64 bytes |

Senders **MUST NOT** send larger messages. Current senders refuse to send them. A current device
discards a received bulk message whose `length + 4` exceeds 4 MiB, and discards an interrupt
message whose `length + 4` exceeds 64.

A message with a payload of 0 bytes carries no service UID and is ignored. Senders **MUST NOT**
send one.

### 7.3 Reassembly

USB delivers a byte stream per endpoint. A receiver reassembles messages from it like this, keeping
separate state for each IN (host) or OUT (device) endpoint:

1. In the "header" state, read a `u32` length *L* from the next 4 bytes, then enter the "data"
   state.
2. In the "data" state, append bytes until *L* payload bytes have been received, deliver the
   message, and go back to the "header" state.
3. One USB transfer can contain the end of one message and the start of the next. Keep parsing
   until the transfer's bytes are used up.

Current implementations do not handle a length prefix that is split across two USB transfers: if
fewer than 4 bytes remain in a transfer when a header is expected, those bytes are dropped. Because
senders submit each message as one transfer, a header normally starts a transfer. To stay safe:

* Hosts **SHOULD** submit each message as a separate USB transfer (as the reference host does).
* Receivers **SHOULD** handle split headers correctly even though current peers do not need it.

## 8. Service multiplexing

The first payload byte is the service UID. The receiver strips it and passes the rest of the
payload to that service.

| UID | Service | Section |
|-----|---------|---------|
| `0x00` | Control | [11](#11-control-service) |
| `0x01` | PingPong | [10](#10-ping-pong-service-keepalive) |
| `0x02` | RemoteScreen | [12](#12-remote-screen-service-image-stream) |
| `0x03` | TouchInput | [13](#13-touch-input-service) |
| `0x04` | MessageBlock | [14](#14-message-block-service-reserved) |

Values `0x05` to `0xFF` are reserved. A receiver **MUST** silently discard a message with a
reserved or unhandled UID. (Current implementations discard it, and assert in debug builds.)

A receiver can also discard messages for a service it has not enabled yet; see
[9.3](#93-service-enablement).

## 9. Session lifecycle

### 9.1 Sequence

```
 Host                                                         Device (controller mode)
  |                                                              |
  |  (device enumerates; USB configuration set)                  |  gadget function enabled:
  |                                                              |  Control, PingPong, RemoteScreen
  |                                                              |  receivers start; keepalive state
  |                                                              |  = Awaiting (no timeout yet)
  |-- open, claim FF/01/00, queue IN transfers                   |
  |   enable Control, PingPong, RemoteScreen, TouchInput         |
  |                                                              |
  |== PingPong InitialPing(session S) ========================>  |  state = Connected (session S)
  |<========================== PingPong InitialPong(session S) = |  TouchInput sending enabled
  |  keepalive connected                                         |
  |                                                              |
  |-- Control smex.protocolversion "1" -----------------------> |
  |-- Control smex.version "1" -------------------------------> |
  |-- Control smex.screensaver.set "off" ---------------------> |
  |-- Control smex.battery "" --------------------------------> |
  |-- Control smex.brightness.request "" ---------------------> |
  |-- Control smex.time.set "<ms since epoch>" ---------------> |
  |<------------------------- Control smex.protocolversion "1"  |
  |<------------------------- Control smex.version "3.7.0.42"   |
  |<------------------------- Control smex.battery "1.0.0.0..." |
  |<------------------------- Control smex.brightness.set "28"  |
  |                                                              |
  |-- RemoteScreen full frame (x=0, y=0, 1280x800) -----------> |  display
  |-- RemoteScreen dirty rectangles ... (up to ~30 Hz) -------> |
  |<--------------------------------- TouchInput events ...      |
  |                                                              |
  |== OngoingPing (every 2 s) ================================>  |
  |<================================================ OngoingPong |
  |== UIActivityPing (every 2 s) =============================>  |  (no reply)
  |                                                              |
```

(`==` marks interrupt messages, `--` bulk messages. The version string shown is an example.)

### 9.2 Discovery and open

See [5.6](#56-opening-the-device). If opening fails, the reference host retries after **5 s**.

### 9.3 Service enablement

On the host, as soon as the USB interface is open, the reference host enables all services. It
starts the keepalive immediately, and it can send image data before the keepalive has connected.
It sends the control handshake ([11.3](#113-handshake)) only once the keepalive has connected.

On the device:

* Control, PingPong and RemoteScreen messages are accepted as soon as the USB function is enabled
  by the host (that is, once the host has selected the configuration).
* Touch events are sent from the moment the keepalive first connects until the device's keepalive
  state reaches Disconnected ([10.3](#103-device-behaviour)). They continue during Awaiting.

A host **SHOULD NOT** send control messages before it has received an `InitialPong`, so that its
protocol version reaches the device first ([11.3](#113-handshake)).

### 9.4 Keepalive

See [10](#10-ping-pong-service-keepalive). In summary: the host pings every 2 s; the host declares
the device lost after 4 s without a pong; the device declares the host lost after 4 s without a
ping, and gives up completely 8 s after that.

### 9.5 Disconnect

A session ends when any of these happens:

* The USB device disappears, or a USB transfer fails with a non-recoverable error.
* The keepalive times out on either side.
* The host sends `LastPing` (host shutting down) or the device sends `LastPong` (device leaving
  controller mode or shutting down).
* The host sends `smex.restart.standalone`, `smex.restart.updater` or `smex.restart.powerdown`. The
  device leaves controller mode and drops off the bus.

When the host is going away cleanly, it **SHOULD** send `LastPing` before releasing the interface.

### 9.6 Reconnect

After a keepalive timeout or USB disconnection, the reference host closes the interface and
reopens it after **5 s**, then starts again from [9.1](#91-sequence). Hosts **SHOULD** use a similar
back-off.

After any reconnection, the host **MUST** send a full-frame image update (x = 0, y = 0, full
screen size) before any partial update, because the device's framebuffer size is set by the first
full-frame update ([12.4](#124-device-decoding-rules)). The reference host repaints the whole
screen every time the keepalive connects.

## 10. Ping-pong service (keepalive)

Service UID `0x01`. Every ping-pong message is an interrupt message.

### 10.1 Message layout

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0 | 4 | `session` | `u32` session ID. |
| 4 | 1 | `type` | `u8` message type, below. |

Receivers ignore messages with fewer than 5 bytes. Total size on the wire: 4 (length) + 1 (UID) +
5 = 10 bytes.

| Value | Type | Sent by | Meaning |
|-------|------|---------|---------|
| `0` | `InitialPing` | host | Start a new session with this session ID. |
| `1` | `OngoingPing` | host | Keepalive for an established session. |
| `2` | `LastPing` | host | Host is ending the session. |
| `3` | `InitialPong` | device | Reply to `InitialPing`. |
| `4` | `OngoingPong` | device | Reply to `OngoingPing`. |
| `5` | `LastPong` | device | Device is ending the session. |
| `6` | `UIActivityPing` | host | The host's user interface is alive (no reply). |

The session ID `0xFFFFFFFF` means "no session". Hosts **MUST NOT** use it. The reference host picks
a random non-negative value from the C library `rand()` for each new session.

### 10.2 Timing constants

| Constant | Value | Used by |
|----------|-------|---------|
| Poll period | 2000 ms | Host ping interval. |
| Timeout | 4000 ms | Host: time without a pong before the device is lost. Device: time after its last pong before it enters Awaiting. |
| Disconnect time | 8000 ms | Device: time in Awaiting before it gives up (Disconnected). |
| UI stall timeout | 4000 ms | Device: time without UI activity before it shows a "host not responding" state. |

### 10.3 Device behaviour

The device keeps a state: **Awaiting**, **Connected** or **Disconnected**. It starts in Awaiting
(with no timer) when the USB function is enabled.

| Device receives | Device does |
|-----------------|-------------|
| `InitialPing(S)` | Store S as its session; state = Connected; reply `InitialPong(S)`; restart the 4000 ms timer. |
| `OngoingPing(S)` | If state was Awaiting or S differs from its stored session, store S and state = Connected. Reply `OngoingPong(stored session)`; restart the 4000 ms timer. |
| `UIActivityPing` | Restart the UI stall timer. No reply. The session ID is not checked. |
| `LastPing` | State = Disconnected; session cleared. No reply. |

| Device timer expires | Device does |
|----------------------|-------------|
| 4000 ms timer while Connected | State = Awaiting; start an 8000 ms timer. |
| 8000 ms timer while Awaiting | State = Disconnected; session cleared. |
| UI stall timer | Mark the host user interface as stalled. |

So the device enters Awaiting (it shows that it is waiting for the host) 4 s after its last pong,
and is fully disconnected 12 s after its last pong. Any ping in that window restores the session.
A received RemoteScreen message also restarts the UI stall timer.

When the device leaves the session on its own (for example when it leaves controller mode), it
sends `LastPong` with its stored session.

The device starts sending touch events when it first becomes Connected and stops when it becomes
Disconnected. It keeps sending them while Awaiting.

### 10.4 Host behaviour

The reference host behaves as follows. Third-party hosts **MUST** at least send a ping at an
interval shorter than 4000 ms, and **SHOULD** follow the rest.

1. When it starts, choose a session ID S and send `InitialPing(S)`.
2. Every 2000 ms:
   * If connected: add 2000 ms to the time since the last pong. If that is 4000 ms or more, the
     device is lost (disconnect, [9.6](#96-reconnect)). Then send `OngoingPing(S)`.
   * If not connected: choose a new session ID S and send `InitialPing(S)`.
   * Send `UIActivityPing(S)` from the thread that runs the host's user interface, so that the
     device can tell when the host's interface has frozen even though the keepalive thread still
     runs.
3. When a pong arrives:
   * `InitialPong` with the current S: connected.
   * Any pong whose session is not S: the session is invalid; mark disconnected (a new
     `InitialPing` follows at the next poll).
   * `LastPong`: mark disconnected.
   * In every case, reset the time since the last pong to 0.
4. When stopping, send `LastPing(S)`.

`OngoingPong` does not move the host from disconnected to connected; only `InitialPong` does.

A host that knows it will be busy **MAY** send an `OngoingPing` and then pause pings for a while.
Pauses longer than 4000 ms make the device enter Awaiting, and pauses longer than 12 000 ms
disconnect it.

## 11. Control service

Service UID `0x00`. Control messages are bulk messages.

### 11.1 Message layout

| Field | Type | Description |
|-------|------|-------------|
| `id` | `string` | Message identifier, for example `"smex.brightness.set"`. |
| `param` | `string` | Parameter. May be empty, but **MUST** be present. |

Both sides use the same layout. Receivers ignore a control message with an empty payload.

### 11.2 Semantics

Control messages are asynchronous. "Requests" and "replies" are only conventions: a reply is simply
a message the other side sends in response, and replies to messages sent in a given order arrive in
that order (the reference host relies on this, [11.3](#113-handshake)).

A receiver that gets a message `id` it does not recognise **MUST** reply with
`smex.unknown` whose `param` is the unrecognised `id`. A receiver of `smex.unknown` **MUST NOT**
reply to it. (Current implementations only log it.)

### 11.3 Handshake

When the keepalive connects, the host sends, in this order:

1. `smex.protocolversion` with param `"1"` (the host's control protocol version).
2. `smex.version` with param `"1"` (the host's control protocol version again).
3. `smex.screensaver.set` with param `"on"` or `"off"` (the current screensaver state).
4. `smex.battery` with an empty param (request battery state).
5. `smex.brightness.request` with an empty param (request brightness).
6. `smex.time.set` with the current time ([11.4](#114-message-catalogue)).

The device answers 1 with `smex.protocolversion "1"`, 2 with `smex.version "<firmware version>"`,
4 with `smex.battery "<state>"` and 5 with `smex.brightness.set "<level>"`.

**Determining the device's protocol version.** If the host receives the device's
`smex.protocolversion` reply before the device's `smex.version` reply, the device's protocol version
is the integer in that reply. If the `smex.version` reply arrives first, the device does not know
`smex.protocolversion` (it will also send back `smex.unknown`) and its protocol version is 0.

**Determining the host's protocol version (device side).** The device takes the host's version from
`smex.protocolversion` if present. When it receives `smex.version`, it takes the integer in the
param, with an empty param meaning 0. A host **MUST** therefore send its protocol version in the
`smex.version` param, and the reference host sends both messages for that reason. If the host's
version is 0, the device turns its screensaver off when it receives `smex.version`.

### 11.4 Message catalogue

"H to D" means host to device; "D to H" means device to host.

| `id` | Direction | `param` | Behaviour |
|------|-----------|---------|-----------|
| `smex.protocolversion` | H to D | Host protocol version, decimal (`"1"`). | Device records it and replies `smex.protocolversion` with its own version (`"1"`). |
| `smex.protocolversion` | D to H | Device protocol version, decimal. | Reply; host records it. |
| `smex.version` | H to D | Host protocol version, decimal; empty means 0. | Device records the host protocol version and replies `smex.version` with its firmware version. |
| `smex.version` | D to H | Device firmware version `"major.minor.revision.build"`, for example `"3.7.0.42"`. | Reply; informational. |
| `smex.screensaver.set` | H to D | `"on"` or anything else (the host sends `"off"`). | Device turns its screensaver on if the param is exactly `"on"`, otherwise off. Only for devices with protocol version 1 or later; see [15.2](#152-control-protocol-versions). |
| `smex.brightness.request` | H to D | Empty. | Device replies `smex.brightness.set` with its current brightness, or `"2"` if the host's protocol version is 0 and the screensaver is on. |
| `smex.brightness.set` | H to D | Brightness level 0 to 31, decimal. | Device sets its screen brightness for this session (it does not save the value as a setting). For protocol-0 hosts, `"2"` means "screensaver on" and is not applied as a brightness. |
| `smex.brightness.set` | D to H | Brightness level 0 to 31, decimal. | Reply to `smex.brightness.request`. The reference host ignores the value and sends its own `smex.brightness.set`, because it keeps controller-mode brightness separate from standalone mode. |
| `smex.time.set` | H to D | Milliseconds since 1970-01-01T00:00:00Z, decimal (64-bit). | Device sets its system clock and its hardware clock. No reply. |
| `smex.time.request` | H to D | Empty. | Device replies `smex.time.set` with its current time in the same format. |
| `smex.time.set` | D to H | As above. | Reply to `smex.time.request`; informational. |
| `smex.battery` | H to D | Empty. | Device replies `smex.battery` with its battery state. |
| `smex.battery` | D to H | Battery state, below. | Sent as a reply, and also unprompted when the device's battery state changes. |
| `smex.powerkey` | D to H | Empty. | The device's power key was pressed while connected. The reference host asks the user to confirm, then sends `smex.restart.powerdown`. |
| `smex.restart.standalone` | H to D | Empty (ignored). | Device leaves controller mode and restarts in standalone mode. The USB device disconnects. |
| `smex.restart.updater` | H to D | Empty (ignored). | Device restarts into its firmware updater. The USB device disconnects. |
| `smex.restart.powerdown` | H to D | Empty (ignored). | Device powers down. The USB device disconnects. |
| `smex.unknown` | both | The unrecognised `id`. | Sent in reply to any unrecognised message. Informational. |

**Battery state format.** Four fields separated by `.` characters, formatted as
`"%d.%d.%d.%f"`:

| Field | Meaning |
|-------|---------|
| 1 | `1` if connected to mains power, else `0`. |
| 2 | `1` if a battery is present, else `0`. |
| 3 | `1` if the battery is charging, else `0`. |
| 4 | Charge remaining, 0.0 to 1.0, with six decimal places. |

Example: `"1.1.1.0.750000"` means on mains power, battery present, charging, 75% charged. Parse the
first three fields as integers and the remainder (everything after the third `.`) as a decimal
number.

**Brightness.** Levels run from 0 to 31. Hosts **MUST** send values in that range. Hosts **SHOULD
NOT** send `"2"` to protocol-0 devices unless they mean "screensaver on".

**Time.** Hosts **SHOULD** send `smex.time.set` with the correct UTC time on every connection,
because the device sets its own clock from it.

## 12. Remote screen service (image stream)

Service UID `0x02`. Image messages are bulk messages, host to device only. The device sends nothing
on this service.

### 12.1 Model

The device keeps a framebuffer. Each image message updates one rectangle of it. There is no frame
boundary marker: the device redisplays its framebuffer after each message. The host sends several
messages, one per dirty rectangle, to update several regions.

### 12.2 Message layout

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0 | 4 | `flags` | `u32` flag bits, below. |
| 4 | 2 | `x` | `u16` left edge of the rectangle, in pixels. |
| 6 | 2 | `y` | `u16` top edge of the rectangle, in pixels. |
| 8 | 2 | `width` | `u16` rectangle width, in pixels. |
| 10 | 2 | `height` | `u16` rectangle height, in pixels. |
| 12 | … | `data` | Compressed pixel data, to the end of the message. |

Flag bits:

| Bit | Mask | Name | Meaning |
|-----|------|------|---------|
| 0 | `0x00000001` | — | Reserved; send 0. |
| 1 | `0x00000002` | `RGB_ORDER` | Pixel byte order. Set: each pixel is R, G, B. Clear: each pixel is B, G, R. |
| 2 | `0x00000004` | `ZSTD` | Data is zstd-compressed. Clear: data is zlib-compressed. See [12.5](#125-compression). |
| 3–31 | | — | Reserved; send 0. |

Note on `RGB_ORDER`: the reference host sets this bit when it runs on macOS, where its native
pixel order is R, G, B, and clears it on Windows and Linux, where it is B, G, R. A device whose
native order differs from the one indicated swaps the bytes on receipt. Hosts **MAY** use either
order.

### 12.3 Pixel data

Before compression, the pixel data is:

* 3 bytes per pixel, 8 bits per channel, no alpha, in the order given by `RGB_ORDER`.
* Rows from top to bottom, pixels left to right within a row.
* Each row is exactly `width × 3` bytes, with no padding between rows.
* `width × height × 3` bytes in total.

The whole rectangle is compressed as one stream ([12.5](#125-compression)).

### 12.4 Device decoding rules

Current devices decode an image message like this. Hosts **MUST** produce messages that decode
correctly under these rules.

1. Read the 12-byte header.
2. **Framebuffer size.** The framebuffer starts empty (0 × 0). If `x == 0` and `y == 0` and the
   rectangle is wider or taller than the current framebuffer, the device allocates a new
   framebuffer of exactly `width × height`. Its contents are undefined until written, so that
   message **SHOULD** cover the whole screen.
3. If `width` or `height` is larger than the framebuffer's, the message is ignored.
4. Otherwise decompress the data into the rectangle at (`x`, `y`), row by row. If the compressed
   stream ends early, the remaining pixels are left unchanged. Bytes after the end of the
   compressed stream are ignored.
5. Swap R and B if the message's byte order differs from the device's native order.
6. Display the framebuffer.

Hosts **MUST NOT** send a rectangle with `x + width` or `y + height` larger than the framebuffer.
(Current devices only check `width` and `height` against the framebuffer; see
[Known limitations](#18-known-limitations).)

The first image message of every session **MUST** be a full-screen update at (0, 0). The protocol
does not negotiate the screen size. The reference host always renders a 1280 × 800 screen for every
product it supports.

### 12.5 Compression

**zlib (default).** When `ZSTD` is clear, `data` is one complete zlib stream (RFC 1950: 2-byte
zlib header, DEFLATE data per RFC 1951, 4-byte Adler-32 trailer) that decompresses to the pixel
data of [12.3](#123-pixel-data). It is not gzip (RFC 1952) and not raw DEFLATE. The reference host
compresses at zlib level 3 with the default 32 KiB window; any valid zlib stream is acceptable.

**zstd (optional, not currently enabled).** When `ZSTD` is set, `data` is zstd-compressed (the
reference encoder uses zstd's streaming API at level 1). A host **MUST NOT** set `ZSTD` unless the
device's `bcdDevice` is `0x0102` or higher. Current firmware reports `bcdDevice = 0x0101`, and
zstd support is disabled in every current host and device build. Treat this bit as reserved; see
[Known limitations](#18-known-limitations).

### 12.6 Rate and flow control

There is no protocol-level flow control and no acknowledgement for image messages. The reference
host:

* collects dirty regions and renders at most about 30 times per second;
* merges overlapping regions, and sends a single bounding rectangle instead if the regions cover the
  whole screen or there are more than 32 of them;
* does not start rendering the next update until it has finished compressing and queuing the
  previous one.

USB bulk transfers provide back-pressure: a host that queues image messages faster than the device
reads them will see its queue grow. Hosts **SHOULD** limit how many image messages they have in
flight, and **SHOULD** merge or drop intermediate updates rather than queue them without limit.

A complete, uncompressed 1280 × 800 frame is 3 072 000 bytes, so even an incompressible frame fits
in one bulk message.

## 13. Touch input service

Service UID `0x03`. Touch messages are interrupt messages, device to host only.

### 13.1 Message layout

| Offset | Size | Field | Type | Description |
|--------|------|-------|------|-------------|
| 0 | 4 | `x` | `f32` | Horizontal position in screen pixels (0 = left edge). |
| 4 | 4 | `y` | `f32` | Vertical position in screen pixels (0 = top edge). |
| 8 | 4 | `modifiers` | `u32` | Flag bits, below. |
| 12 | 4 | `index` | `i32` | Touch point index. |
| 16 | 8 | `time` | `u64` | Event timestamp in milliseconds. |

Total on the wire: 4 (length) + 1 (UID) + 24 = 29 bytes.

### 13.2 Fields

**Position.** Coordinates are in the device's screen pixel space, which is the same as the image
framebuffer's coordinate space. They are floats and can have fractional parts.

**Modifiers.** The bit that matters is `0x10`, "primary button down":

| Mask | Meaning |
|------|---------|
| `0x00000010` | Set while the finger is touching the screen. |
| `0x00000001`, `0x00000002`, `0x00000004`, `0x00000008` | Shift, Ctrl, Alt, Command keyboard state. Not expected from touchscreens; ignore. |
| `0x00000020`, `0x00000040` | Secondary and middle buttons. Not expected from touchscreens; ignore. |

**Index.** Identifies one finger for the life of a touch. On current devices it is the touch
controller's contact slot plus 1, so the first finger is 1, the second is 2, and so on. Index 0 is
reserved for a mouse pointer. The reference host accepts indices 1 to 10.

**Time.** A millisecond timestamp in the device's own time base. On current devices it comes from
the device's input subsystem and is a monotonic clock, not wall-clock time. Hosts **MUST** use it
only to compare events from the same session.

### 13.3 Event kinds

The message does not carry an event kind. Hosts **MUST** derive press, move and release from the
`0x10` bit for each `index`:

| Previous state for this index | `0x10` in this event | Interpretation |
|-------------------------------|----------------------|----------------|
| up (or unseen) | clear | Hover / position update. Current devices send one of these just before a press. |
| up (or unseen) | set | Touch down. |
| down | set | Touch move (drag). |
| down | clear | Touch up. |

A current device sends one event for each pointer event of its own user interface (enter, move,
down, drag, up, exit, double-click). So hosts can receive several events with identical content
(for example around a double tap) and **MUST** tolerate them.

## 14. Message block service (reserved)

Service UID `0x04`. This service carries opaque application data in both directions. No message
format is defined and no current feature uses it.

Current receivers discard the **first** payload byte after the service UID, and ignore messages
whose payload after the UID is 2 bytes or fewer.

Third-party hosts **MUST NOT** send messages on this service, and **MUST** discard any they
receive.

## 15. Versioning and compatibility

### 15.1 Version indicators

There are three independent indicators:

| Indicator | Where | Current value | Meaning |
|-----------|-------|---------------|---------|
| Control protocol version | `smex.protocolversion` / `smex.version` params | `1` | Which control messages are understood ([15.2](#152-control-protocol-versions)). |
| `bcdDevice` | USB device descriptor | `0x0101` | `0x0102` or higher: device can decode zstd image data. |
| Device firmware version | `smex.version` reply | for example `"3.7.0.42"` | Informational. |

The framing, the service UIDs, the ping-pong layout and the image and touch layouts have no
version of their own. They have not changed since protocol version 0.

### 15.2 Control protocol versions

| Version | Differences |
|---------|-------------|
| 0 | No `smex.protocolversion`; no `smex.screensaver.set`. Brightness value `2` doubles as "screensaver on". |
| 1 | Adds `smex.protocolversion` and `smex.screensaver.set`. Brightness `2` is an ordinary level. |

When talking to a protocol-0 device, a host turns the screensaver on by sending
`smex.brightness.set "2"`, and off by sending its normal brightness.

### 15.3 Compatibility rules

* Peers **MUST** answer unrecognised control messages with `smex.unknown` and otherwise carry on
  ([11.2](#112-semantics)). This is how new control messages are added.
* New control messages **MUST** be added with a new control protocol version, and both sides
  **MUST** remain compatible with older peers.
* Receivers **MUST** ignore reserved flag bits in image messages and reserved service UIDs.
* Senders **MUST** send reserved bits and fields as zero.
* Optional transport features (currently only zstd) are enabled only when the device advertises
  them through `bcdDevice`.

## 16. Error handling

| Condition | Required or recommended handling |
|-----------|----------------------------------|
| USB IN transfer fails, or OUT transfer submission fails with anything other than "busy" | Treat the session as ended; close the interface; reconnect after a back-off ([9.6](#96-reconnect)). |
| Message too large to send | Do not send it ([7.2](#72-size-limits)). |
| Received length prefix too large (device side) | Current devices discard that transfer and try to resynchronise at the next transfer. |
| Fewer than 4 bytes left in a transfer where a length prefix is expected | Current implementations drop those bytes ([7.3](#73-reassembly)). |
| Empty payload, or unknown service UID | Discard the message ([8](#8-service-multiplexing)). |
| Ping-pong message shorter than 5 bytes | Discard. |
| Pong with the wrong session (host) | Mark disconnected; start a new session at the next poll. |
| Image rectangle larger than the framebuffer | Current devices ignore the message. |
| Truncated or corrupt compressed image data | Current devices leave the undecoded part of the rectangle unchanged. |
| Unrecognised control message | Reply `smex.unknown` ([11.2](#112-semantics)). |
| Keepalive timeout | See [10](#10-ping-pong-service-keepalive) and [9.6](#96-reconnect). |

The protocol has no error messages, no negative acknowledgements and no retransmission.

## 17. Device table

Remote screen interface IDs. The product ID is the brand's remote screen offset plus the product's
MIDI model ID:

| Brand | Vendor ID | Remote screen PID offset |
|-------|-----------|--------------------------|
| Akai Professional | `0x09E8` | `0x1000` |

### 17.1 Akai Professional (VID `0x09E8`)

| Product | PID | Model ID | `iProduct` string |
|---------|-----|----------|-------------------|
| MPC X | `0x103A` | `0x3A` | `MPC X` |
| MPC X SE | `0x103A` (shared with MPC X) | `0x3A` | `MPC X SE` |
| MPC Live | `0x103B` | `0x3B` | `MPC Live` |
| MPC Live II | `0x1047` | `0x47` | `MPC Live Mk II` |
| MPC Live III | `0x1058` | `0x58` | `MPC Live III` |
| MPC One | `0x1046` | `0x46` | `MPC One` |
| MPC One+ | `0x1056` | `0x56` | `MPC One+` |
| MPC One (Gen 2) | `0x1000` | `0x00` | `MPC One` |
| MPC XL | `0x105A` | `0x5A` | `MPC XL` |
| MPC Key 61 | `0x104B` | `0x4B` | `MPC Key 61` |
| MPC Key 37 | `0x1057` | `0x57` | `MPC Key 37` |
| MPC Key 37 (Gen 2) | `0x1001` | `0x01` | `MPC Key 37` |
| Force | `0x1040` | `0x40` | `Force` |

### 17.2 Products that share a PID

No message in this protocol carries a product type. The control handshake reports only the control
protocol version and the device firmware version. Products that share a VID:PID (MPC X and MPC X
SE) can be told apart by the USB
`iProduct` string listed above, which the device sets from its own product type. They use the
same protocol, so a host that does not need to know the exact model can treat them identically.

Similarly, MPC One and MPC One (Gen 2), and Key 37 and Key 37 (Gen 2), report the same
`iProduct` string but have different PIDs.

## 18. Known limitations

These are properties of current devices that an implementation should allow for.

1. **Products that share a PID cannot be told apart by the protocol.** No control message carries
   the product type. The USB `iProduct` string differs ("MPC X SE") and is the only
   distinguishing information. See section 17.2.
2. **The screen resolution is fixed and not negotiated.** All listed products use 1280x800. A
   device sizes its framebuffer from the first full-screen update; send a full 1280x800 frame
   first after every (re)connection.
3. **Send each message in a single transfer.** Do not split a message's 4-byte length prefix
   across USB transfers; devices do not reassemble a split prefix.
4. **IN buffer sizes.** Use IN transfer buffers that are a multiple of 1024 bytes so they are a
   multiple of the endpoint's `wMaxPacketSize` at every bus speed.
5. **Rectangles must lie within the screen.** Devices do not reject rectangles that extend past
   the right or bottom edge (see section 12.4); hosts must clip.
6. **Touch.** Up to 10 simultaneous contacts are reported (`index` 1 to 10). Event kinds are
   derived from the finger-down bit (section 13.3), so a double tap can produce extra
   begin/end pairs in quick succession.
7. **Session ids** chosen by devices may use only the low 15 bits; treat them as opaque 32-bit
   values.
8. **Compression.** Only zlib is used. The zstd flag bit is reserved (section 12.5).


## Appendix A: Worked byte examples

All examples show complete USB messages as hex bytes, starting with the 4-byte length prefix.
They are derived from the encoding rules above.

### A.1 Ping-pong

Host starts a session with ID `0x12345678` (interrupt OUT):

```
06 00 00 00   length = 6
01            service = PingPong
78 56 34 12   session = 0x12345678
00            type = InitialPing
```

Device replies (interrupt IN):

```
06 00 00 00  01  78 56 34 12  03          InitialPong, session 0x12345678
```

### A.2 Control message

Host sends `smex.protocolversion` with param `"1"` (bulk OUT, 34 bytes in total):

```
1e 00 00 00                                length = 30
00                                         service = Control
14 00 00 00                                id length = 20
73 6d 65 78 2e 70 72 6f 74 6f 63 6f 6c     "smex.protocol"
76 65 72 73 69 6f 6e                       "version"
01 00 00 00                                param length = 1
31                                         "1"
```

A request with an empty param, such as `smex.battery`, ends with `00 00 00 00`.

### A.3 Image update

A 2 × 2 rectangle at (10, 20), sent by a host using B, G, R order (`flags = 0`). The pixels are:

| | column 0 | column 1 |
|---|---|---|
| row 0 | red | green |
| row 1 | blue | white |

Uncompressed pixel data, B G R per pixel, row 0 then row 1 (12 bytes):

```
00 00 ff  00 ff 00  ff 00 00  ff ff ff
```

Compressed with zlib at level 3 (17 bytes; another valid zlib stream for the same data is equally
acceptable):

```
78 5e 63 60 f8 0f 86 0c ff ff ff 07 00 1d ee 05 fb
```

Complete message (bulk OUT, 34 bytes):

```
1e 00 00 00        length = 30
02                 service = RemoteScreen
00 00 00 00        flags = 0 (B,G,R order; zlib)
0a 00              x = 10
14 00              y = 20
02 00              width = 2
02 00              height = 2
78 5e 63 60 f8 0f 86 0c ff ff ff 07 00 1d ee 05 fb   zlib data
```

The same pixels from a host using R, G, B order would have `flags = 02 00 00 00` and
uncompressed data `ff 00 00  00 ff 00  00 00 ff  ff ff ff`.

This rectangle is a partial update. It is only valid after a full-screen update at (0, 0) has set
the framebuffer size ([12.4](#124-device-decoding-rules)).

### A.4 Touch event

Finger 1 touching at (640.0, 400.0), device timestamp 123 456 789 ms (interrupt IN, 29 bytes):

```
19 00 00 00               length = 25
03                        service = TouchInput
00 00 20 44               x = 640.0f
00 00 c8 43               y = 400.0f
10 00 00 00               modifiers = 0x10 (finger down)
01 00 00 00               index = 1
15 cd 5b 07 00 00 00 00   time = 123456789
```

---
