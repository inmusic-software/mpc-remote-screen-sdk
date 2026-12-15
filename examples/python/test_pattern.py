#!/usr/bin/env python3
# ==============================================================================
# test_pattern.py
# Copyright 2026 inMusic Brands.
# SPDX-License-Identifier: MIT
#
# Remote Screen SDK example (Python, ctypes only): opens every device that
# appears, draws colour bars on it and prints touches. Ctrl+C to quit.
#
#   python3 examples/python/test_pattern.py
#
# The library is looked for in ../../lib/<platform>/ relative to this file, or
# set IRS_LIBRARY to its full path.
# ==============================================================================

import ctypes
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def load_library():
    path = os.environ.get("IRS_LIBRARY")
    if not path:
        if sys.platform == "darwin":
            path = os.path.join(HERE, "..", "..", "lib", "macos", "libinmusic_remote_screen.dylib")
        elif sys.platform == "win32":
            lib_dir = os.path.join(HERE, "..", "..", "lib", "windows-x64")
            os.add_dll_directory(os.path.abspath(lib_dir))  # so libusb-1.0.dll is found
            path = os.path.join(lib_dir, "inmusic_remote_screen.dll")
        else:
            sys.exit("The Remote Screen SDK library supports macOS and Windows; "
                     "set IRS_LIBRARY to use another build.")
    return ctypes.CDLL(os.path.abspath(path))


lib = load_library()

# --- Types (mirroring remote_screen.h) ---------------------------------------

IRS_OK = 0
IRS_EVENT_DEVICE_ATTACHED, IRS_EVENT_DEVICE_DETACHED = 1, 2
IRS_EVENT_DEVICE_CONNECTED, IRS_EVENT_DEVICE_DISCONNECTED = 3, 4
IRS_EVENT_TOUCH, IRS_EVENT_POWER_BUTTON = 5, 6
IRS_EVENT_DEVICE_INFO_CHANGED, IRS_EVENT_GESTURE = 7, 8
IRS_GESTURES_ALL = 0xFFFFFFFF
GESTURES = ("tap", "double tap", "long press", "drag began", "drag moved", "drag ended",
            "scroll", "pinch")
IRS_PIXEL_FORMAT_RGB24 = 0
PHASES = ("began", "moved", "ended")


class Touch(ctypes.Structure):
    _fields_ = [("phase", ctypes.c_int), ("index", ctypes.c_int32),
                ("x", ctypes.c_int32), ("y", ctypes.c_int32)]


class Gesture(ctypes.Structure):
    _fields_ = [("type", ctypes.c_int), ("x", ctypes.c_int32), ("y", ctypes.c_int32),
                ("dx", ctypes.c_float), ("dy", ctypes.c_float), ("scale", ctypes.c_float)]


class Event(ctypes.Structure):
    _fields_ = [("type", ctypes.c_int), ("device_id", ctypes.c_uint32), ("touch", Touch),
                ("gesture", Gesture), ("reserved", ctypes.c_uint8 * 64)]


class DeviceInfo(ctypes.Structure):
    _fields_ = [("struct_size", ctypes.c_uint32), ("device_id", ctypes.c_uint32),
                ("product", ctypes.c_int), ("product_name", ctypes.c_char_p),
                ("usb_vendor_id", ctypes.c_uint16), ("usb_product_id", ctypes.c_uint16),
                ("usb_device_version", ctypes.c_uint16),
                ("serial_number", ctypes.c_char * 64), ("usb_product_string", ctypes.c_char * 64),
                ("screen_width", ctypes.c_int32), ("screen_height", ctypes.c_int32),
                ("usb_port_path", ctypes.c_char * 32), ("firmware_version", ctypes.c_char * 32),
                ("protocol_version", ctypes.c_int32)]


Context = ctypes.c_void_p
Device = ctypes.c_void_p

lib.irs_get_version_string.restype = ctypes.c_char_p
lib.irs_result_string.restype = ctypes.c_char_p
lib.irs_result_string.argtypes = [ctypes.c_int]
lib.irs_context_create.argtypes = [ctypes.POINTER(Context)]
lib.irs_context_destroy.argtypes = [Context]
lib.irs_context_wait_event.argtypes = [Context, ctypes.POINTER(Event), ctypes.c_int32]
lib.irs_context_get_device_info.argtypes = [Context, ctypes.c_uint32, ctypes.POINTER(DeviceInfo)]
lib.irs_device_open.argtypes = [Context, ctypes.c_uint32, ctypes.POINTER(Device)]
lib.irs_device_close.argtypes = [Device]
lib.irs_device_set_gestures.argtypes = [Device, ctypes.c_uint32]
lib.irs_device_send_frame.argtypes = [Device, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                                      ctypes.c_void_p, ctypes.c_size_t]


def colour_bars(width, height):
    bars = [(255, 255, 255), (255, 255, 0), (0, 255, 255), (0, 255, 0),
            (255, 0, 255), (255, 0, 0), (0, 0, 255), (0, 0, 0)]
    row = bytearray()
    for x in range(width):
        row += bytes(bars[(x * 8) // width])
    return bytes(row) * height


def main():
    print("inMusic Remote Screen SDK", lib.irs_get_version_string().decode())

    ctx = Context()
    result = lib.irs_context_create(ctypes.byref(ctx))
    if result != IRS_OK:
        sys.exit("irs_context_create: " + lib.irs_result_string(result).decode())

    devices = {}
    frames = {}
    event = Event()
    print("Waiting for devices in controller mode. Ctrl+C to quit.")

    try:
        while True:
            if not lib.irs_context_wait_event(ctx, ctypes.byref(event), 250):
                continue

            if event.type == IRS_EVENT_DEVICE_ATTACHED:
                info = DeviceInfo(struct_size=ctypes.sizeof(DeviceInfo))
                lib.irs_context_get_device_info(ctx, event.device_id, ctypes.byref(info))
                print(f"[{event.device_id}] attached: {info.product_name.decode()}, "
                      f"serial '{info.serial_number.decode()}', "
                      f"USB port {info.usb_port_path.decode()}")
                device = Device()
                result = lib.irs_device_open(ctx, event.device_id, ctypes.byref(device))
                if result == IRS_OK:
                    devices[event.device_id] = device
                    lib.irs_device_set_gestures(device, IRS_GESTURES_ALL)
                    frames[event.device_id] = (colour_bars(info.screen_width, info.screen_height),
                                               info.screen_width * 3)
                else:
                    print(f"[{event.device_id}] cannot open:", lib.irs_result_string(result).decode())

            elif event.type == IRS_EVENT_DEVICE_CONNECTED and event.device_id in devices:
                pixels, stride = frames[event.device_id]
                lib.irs_device_send_frame(devices[event.device_id], pixels, stride,
                                          IRS_PIXEL_FORMAT_RGB24, None, 0)
                print(f"[{event.device_id}] connected")

            elif event.type == IRS_EVENT_DEVICE_INFO_CHANGED:
                info = DeviceInfo(struct_size=ctypes.sizeof(DeviceInfo))
                if lib.irs_context_get_device_info(ctx, event.device_id,
                                                   ctypes.byref(info)) == IRS_OK:
                    print(f"[{event.device_id}] firmware {info.firmware_version.decode()}, "
                          f"control protocol {info.protocol_version}")

            elif event.type == IRS_EVENT_DEVICE_DETACHED and event.device_id in devices:
                lib.irs_device_close(devices.pop(event.device_id))
                print(f"[{event.device_id}] detached")

            elif event.type == IRS_EVENT_TOUCH:
                t = event.touch
                print(f"[{event.device_id}] touch {t.index} {PHASES[t.phase]} at ({t.x}, {t.y})")

            elif event.type == IRS_EVENT_GESTURE:
                g = event.gesture
                print(f"[{event.device_id}] {GESTURES[g.type]} at ({g.x}, {g.y})"
                      f" moved ({g.dx:.1f}, {g.dy:.1f}) scale {g.scale:.3f}")

            elif event.type == IRS_EVENT_POWER_BUTTON:
                print(f"[{event.device_id}] power button")
    except KeyboardInterrupt:
        pass
    finally:
        for device in devices.values():
            lib.irs_device_close(device)
        lib.irs_context_destroy(ctx)


if __name__ == "__main__":
    main()
