//==============================================================================
// remote_screen.hpp
// Copyright 2026 inMusic Brands.
//
// inMusic Remote Screen SDK - header-only C++17 wrapper over the C API.
//
// SPDX-License-Identifier: MIT
//==============================================================================

#pragma once

#include "remote_screen.h"

#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/// @file
/// Header-only C++17 wrapper over the C API. It adds RAII ownership and
/// exceptions; it adds no ABI of its own, so it works with any C++ compiler.

namespace inmusic::remote_screen
{
    /// Thrown when a C API call fails.
    class Error : public std::runtime_error
    {
    public:
        /// Wraps a C API result code.
        explicit Error(irs_result result)
            : std::runtime_error(irs_result_string(result))
            , result(result)
        {
        }

        /// The C API result code.
        irs_result Result() const noexcept { return result; }

    private:
        irs_result result;
    };

    /// Throws Error if @p result is not ::IRS_OK.
    inline void Check(irs_result result)
    {
        if (result != IRS_OK)
            throw Error(result);
    }

    using DeviceId = irs_device_id; ///< See ::irs_device_id.
    using Event = irs_event;        ///< See ::irs_event.
    using Rect = irs_rect;          ///< See ::irs_rect.
    using Gesture = irs_gesture;    ///< See ::irs_gesture.

    /// Information about an attached device.
    struct DeviceInfo
    {
        DeviceId id = 0;                           ///< Device id.
        irs_product product = IRS_PRODUCT_UNKNOWN; ///< Product type.
        std::string productName;                   ///< Marketing name.
        std::string serialNumber;                  ///< USB serial number.
        std::string usbProductString;              ///< USB product string.
        uint16_t usbVendorId = 0;                  ///< USB vendor id.
        uint16_t usbProductId = 0;                 ///< USB product id.
        uint16_t usbDeviceVersion = 0;             ///< USB bcdDevice.
        int width = 0;                             ///< Screen width in pixels.
        int height = 0;                            ///< Screen height in pixels.
        std::string usbPortPath;                   ///< Where it is plugged in, e.g. "20-1.2".
        std::string firmwareVersion;               ///< Empty until reported.
        int protocolVersion = -1;                  ///< -1 until reported.
    };

    using DeviceStats = irs_device_stats; ///< See ::irs_device_stats.

    /// Sends the library's log messages to @p callback (see
    /// irs_set_log_callback(): it is called on library threads). A plain
    /// function pointer keeps the wrapper free of global state.
    inline void SetLogCallback(irs_log_callback callback,
                               irs_log_level maxLevel = IRS_LOG_INFO,
                               void *userData = nullptr)
    {
        irs_set_log_callback(callback, maxLevel, userData);
    }

    /// An open device session. Move-only; closes the session when destroyed.
    class Device
    {
    public:
        Device() = default;

        /// Takes ownership of a handle from irs_device_open().
        explicit Device(irs_device *handle)
            : handle(handle)
        {
        }

        ~Device() { irs_device_close(handle); }

        /// Moves the session; @p o becomes empty.
        Device(Device &&o) noexcept
            : handle(std::exchange(o.handle, nullptr))
        {
        }

        /// Closes this session and takes over @p o.
        Device &operator=(Device &&o) noexcept
        {
            if (this != &o)
            {
                irs_device_close(handle);
                handle = std::exchange(o.handle, nullptr);
            }
            return *this;
        }

        Device(const Device &) = delete;
        Device &operator=(const Device &) = delete;

        /// True if this holds an open session.
        explicit operator bool() const { return handle != nullptr; }

        /// The C handle, for calling the C API directly.
        irs_device *Handle() const { return handle; }

        /// See irs_device_get_id().
        DeviceId Id() const { return irs_device_get_id(handle); }

        /// See irs_device_is_connected().
        bool IsConnected() const { return irs_device_is_connected(handle) != 0; }

        /// See irs_device_is_ready_for_frame().
        bool IsReadyForFrame() const { return irs_device_is_ready_for_frame(handle) != 0; }

        /// Sends a frame. See irs_device_send_frame(). Returns false if the
        /// device was not connected (which is not exceptional: it may just
        /// have been unplugged); throws for other errors.
        bool SendFrame(const void *pixels,
                       size_t strideBytes,
                       irs_pixel_format format,
                       const std::vector<Rect> &dirty = {})
        {
            const irs_result r = irs_device_send_frame(handle,
                                                       pixels,
                                                       strideBytes,
                                                       format,
                                                       dirty.empty() ? nullptr : dirty.data(),
                                                       dirty.size());
            if (r == IRS_ERROR_NOT_CONNECTED)
                return false;
            Check(r);
            return true;
        }

        /// See irs_device_set_brightness().
        void SetBrightness(int brightness) { Check(irs_device_set_brightness(handle, brightness)); }

        /// See irs_device_set_screensaver().
        void SetScreensaver(bool enabled)
        {
            Check(irs_device_set_screensaver(handle, enabled ? 1 : 0));
        }

        /// Shows a whole frame, sending only what changed; never waits. See
        /// irs_device_present_frame().
        void PresentFrame(const void *pixels, size_t strideBytes, irs_pixel_format format)
        {
            Check(irs_device_present_frame(handle, pixels, strideBytes, format));
        }

        /// See irs_device_set_gestures(). With no argument, turns on every gesture.
        void SetGestures(uint32_t mask = IRS_GESTURES_ALL)
        {
            Check(irs_device_set_gestures(handle, mask));
        }

        /// See irs_device_restart_standalone().
        void RestartStandalone() { Check(irs_device_restart_standalone(handle)); }

        /// See irs_device_power_down().
        void PowerDown() { Check(irs_device_power_down(handle)); }

        /// See irs_device_get_stats().
        DeviceStats Stats() const
        {
            DeviceStats stats{};
            stats.struct_size = sizeof(stats);
            Check(irs_device_get_stats(handle, &stats));
            return stats;
        }

    private:
        irs_device *handle = nullptr;
    };

    /// The library context. Move-only; destroys the context when destroyed.
    class Context
    {
    public:
        /// Creates the context and starts discovery. Throws Error on failure.
        Context() { Check(irs_context_create(&handle)); }

        ~Context() { irs_context_destroy(handle); }

        /// Moves the context; @p o becomes empty.
        Context(Context &&o) noexcept
            : handle(std::exchange(o.handle, nullptr))
        {
        }

        /// Destroys this context and takes over @p o.
        Context &operator=(Context &&o) noexcept
        {
            if (this != &o)
            {
                irs_context_destroy(handle);
                handle = std::exchange(o.handle, nullptr);
            }
            return *this;
        }

        Context(const Context &) = delete;
        Context &operator=(const Context &) = delete;

        /// The C handle, for calling the C API directly.
        irs_context *Handle() const { return handle; }

        /// The next event, if one is queued.
        std::optional<Event> Poll()
        {
            Event e;
            if (irs_context_poll_event(handle, &e))
                return e;
            return std::nullopt;
        }

        /// The next event, waiting up to @p timeout for one.
        std::optional<Event> Wait(std::chrono::milliseconds timeout)
        {
            Event e;
            if (irs_context_wait_event(handle, &e, int32_t(timeout.count())))
                return e;
            return std::nullopt;
        }

        /// See irs_context_interrupt_wait().
        void InterruptWait() { irs_context_interrupt_wait(handle); }

        /// The ids of all attached devices.
        std::vector<DeviceId> AttachedDevices() const
        {
            std::vector<DeviceId> ids(irs_context_get_attached_devices(handle, nullptr, 0));
            ids.resize(irs_context_get_attached_devices(handle, ids.data(), ids.size()));
            return ids;
        }

        /// Information about an attached device. Throws Error if it is not attached.
        DeviceInfo Info(DeviceId id) const
        {
            irs_device_info raw{};
            raw.struct_size = sizeof(raw);
            Check(irs_context_get_device_info(handle, id, &raw));

            DeviceInfo info;
            info.id = raw.device_id;
            info.product = raw.product;
            info.productName = raw.product_name;
            info.serialNumber = raw.serial_number;
            info.usbProductString = raw.usb_product_string;
            info.usbVendorId = raw.usb_vendor_id;
            info.usbProductId = raw.usb_product_id;
            info.usbDeviceVersion = raw.usb_device_version;
            info.width = raw.screen_width;
            info.height = raw.screen_height;
            info.usbPortPath = raw.usb_port_path;
            info.firmwareVersion = raw.firmware_version;
            info.protocolVersion = raw.protocol_version;
            return info;
        }

        /// Opens a device session. Throws Error on failure (for example ::IRS_ERROR_BUSY).
        Device Open(DeviceId id)
        {
            irs_device *device = nullptr;
            Check(irs_device_open(handle, id, &device));
            return Device(device);
        }

    private:
        irs_context *handle = nullptr;
    };
} // namespace inmusic::remote_screen
