/*==============================================================================
 * remote_screen.h
 * Copyright 2026 inMusic Brands.
 *
 * inMusic Remote Screen SDK - C API.
 *
 * SPDX-License-Identifier: MIT
 *============================================================================*/

#ifndef INMUSIC_REMOTE_SCREEN_H
#define INMUSIC_REMOTE_SCREEN_H

#include <stddef.h>
#include <stdint.h>

/**
 @file
 The C API for the inMusic Remote Screen SDK.

 @mainpage inMusic Remote Screen SDK

 The Remote Screen SDK lets a computer application draw on the touchscreen of
 an attached Akai Professional MPC or Force and receive its touch input, over
 USB.

 The device must be connected to the computer by USB and be in
 <em>controller mode</em> (sometimes called "computer mode"). In standalone
 mode the remote screen interface is not present on the USB bus.

 @section sdk_layers What is in the SDK

 - <b>remote_screen.h</b>: this C API. It has a stable ABI and can be used from
   any language that can call C functions (C, C++, Python via ctypes, Rust,
   C#, Swift, ...).
 - <b>remote_screen.hpp</b>: a header-only C++17 wrapper over the C API, with
   RAII handles. It adds no ABI of its own.
 - <b>The wire protocol specification</b> (docs/protocol/protocol.md). You do
   not need it to use the library, but it allows you to implement the
   protocol yourself, for example on a platform the library does not
   support or on an embedded host.

 The library is available for macOS (universal) and Windows x64.

 @section sdk_model Programming model

 1. Create a context with irs_context_create(). This starts device discovery
    on the library's own background threads.
 2. Call irs_context_poll_event() (or irs_context_wait_event()) regularly, from
    any one thread, to receive events: devices arriving and leaving, sessions
    connecting, touches, gestures (once turned on with
    irs_device_set_gestures()), and the hardware power button.
 3. When an ::IRS_EVENT_DEVICE_ATTACHED event arrives, call irs_device_open()
    with its device id. When ::IRS_EVENT_DEVICE_CONNECTED follows, the screen is
    yours.
 4. Draw by calling irs_device_send_frame() with your own pixel buffer.
 5. Close devices with irs_device_close() and destroy the context with
    irs_context_destroy().

 The library never calls back into your code on its own threads. Everything
 you need to react to arrives as an event, on whichever thread you poll from.
 The one exception is the optional log callback (irs_set_log_callback()).

 @section sdk_ports MIDI and audio

 On MPC and Force products, controller mode makes the device a single USB
 device that also presents class-compliant MIDI (the pads, knobs and buttons)
 and a USB audio interface. The operating system drives those itself; use your
 usual MIDI and audio APIs for them. To find the ports that belong to a
 particular device, match on its USB identity: the port and device names
 start with irs_device_info::usb_product_string (the MIDI interface is named
 "<product string> MIDI" and the audio interface "<product string> Audio"),
 and, with several identical devices attached, irs_device_info::serial_number
 and irs_device_info::usb_port_path tell them apart.

 @section sdk_threads Thread safety

 All functions are thread-safe. Objects must not be used after they have been
 closed or destroyed. Events must be polled from one thread at a time.

 @section sdk_versions Versioning

 The SDK follows semantic versioning. Within a major version, the ABI only
 grows: functions are added, enum values are added, and structures that carry
 a @c struct_size field may grow at the end. Always set @c struct_size before
 passing such a structure to the library.
 */

/* -------------------------------------------------------------------------- */
/* Export decoration                                                          */
/* -------------------------------------------------------------------------- */

#if defined(_WIN32)
    #if defined(IRS_BUILDING_LIBRARY)
        #define IRS_API __declspec(dllexport)
    #else
        #define IRS_API __declspec(dllimport)
    #endif
    #define IRS_CALL __cdecl
#else
    #if defined(IRS_BUILDING_LIBRARY)
        #define IRS_API __attribute__((visibility("default")))
    #else
        #define IRS_API
    #endif
    #define IRS_CALL
#endif

/** @def IRS_API
    Marks a function exported by the SDK library. */
/** @def IRS_CALL
    The calling convention of SDK functions (__cdecl on Windows). */

#ifdef __cplusplus
extern "C"
{
#endif

/* -------------------------------------------------------------------------- */
/* Versions                                                                   */
/* -------------------------------------------------------------------------- */

/** @defgroup version Version
    Library and header version information.
    @{ */

/** Major version of this header. A library with a different major version is
    not compatible with it. */
#define IRS_VERSION_MAJOR 2
/** Minor version of this header. */
#define IRS_VERSION_MINOR 0
/** Patch version of this header. */
#define IRS_VERSION_PATCH 0

    /** Returns the version of the loaded library, packed as
        (major << 16) | (minor << 8) | patch. */
    IRS_API uint32_t IRS_CALL irs_get_version(void);

    /** Returns the version of the loaded library as a human readable string,
        including build information. The string is owned by the library. */
    IRS_API const char *IRS_CALL irs_get_version_string(void);

/** Returns non-zero if the loaded library can be used with this header (that
    is, it has the same major version and at least this minor version). */
#define IRS_LIBRARY_IS_COMPATIBLE()                                                                \
    ((irs_get_version() >> 16) == IRS_VERSION_MAJOR                                                \
     && ((irs_get_version() >> 8) & 0xffu) >= IRS_VERSION_MINOR)

    /** @} */

    /* -------------------------------------------------------------------------- */
    /* Results                                                                    */
    /* -------------------------------------------------------------------------- */

    /** @defgroup results Results
        Every fallible function returns an ::irs_result.
        @{ */

    /** Result codes. Zero is success; errors are negative. */
    typedef enum irs_result
    {
        IRS_OK = 0,                      /**< Success. */
        IRS_ERROR_INVALID_ARGUMENT = -1, /**< A parameter was null or out of range. */
        IRS_ERROR_NOT_FOUND = -2,        /**< No such device (it may have been unplugged). */
        IRS_ERROR_BUSY = -3, /**< The device is already open, in this or another application. */
        IRS_ERROR_NOT_CONNECTED = -4, /**< The device session is not connected. */
        IRS_ERROR_USB = -5,           /**< The USB layer reported an error. */
        IRS_ERROR_NO_MEMORY = -6,     /**< Memory could not be allocated. */
        IRS_ERROR_TIMEOUT = -7,       /**< The operation timed out. */
        IRS_ERROR_UNSUPPORTED = -8,   /**< The device does not support this operation. */
        IRS_ERROR_INTERNAL = -99      /**< An unexpected internal error. */
    } irs_result;

    /** Returns a short English description of a result code. The string is owned
        by the library. */
    IRS_API const char *IRS_CALL irs_result_string(irs_result result);

    /** @} */

    /* -------------------------------------------------------------------------- */
    /* Products                                                                   */
    /* -------------------------------------------------------------------------- */

    /** @defgroup products Products
        The products whose screens the SDK can drive.

        The values are stable and will never be renumbered. New products are
        added in later minor versions, so always handle unknown values.

        Some products share a USB identity with a sibling and cannot be told
        apart over the remote screen interface (for example the MPC X and the
        MPC X Special Edition). These are reported as a single combined product;
        irs_device_info::usb_product_string may help you to distinguish them.
        @{ */

    /** A product type. */
    typedef enum irs_product
    {
        IRS_PRODUCT_UNKNOWN = 0,

        /* Akai Professional: 0x01xx */
        IRS_PRODUCT_AKAI_MPC_X = 0x0101,           /**< MPC X and MPC X Special Edition. */
        IRS_PRODUCT_AKAI_MPC_LIVE = 0x0102,        /**< MPC Live. */
        IRS_PRODUCT_AKAI_MPC_LIVE_II = 0x0103,     /**< MPC Live II. */
        IRS_PRODUCT_AKAI_MPC_LIVE_III = 0x0104,    /**< MPC Live III. */
        IRS_PRODUCT_AKAI_MPC_ONE = 0x0105,         /**< MPC One (original). */
        IRS_PRODUCT_AKAI_MPC_ONE_PLUS = 0x0106,    /**< MPC One+. */
        IRS_PRODUCT_AKAI_MPC_ONE_GEN2 = 0x0107,    /**< MPC One (second generation). */
        IRS_PRODUCT_AKAI_MPC_KEY_61 = 0x0108,      /**< MPC Key 61. */
        IRS_PRODUCT_AKAI_MPC_KEY_37 = 0x0109,      /**< MPC Key 37. */
        IRS_PRODUCT_AKAI_MPC_KEY_37_GEN2 = 0x010a, /**< MPC Key 37 (second generation). */
        IRS_PRODUCT_AKAI_MPC_XL = 0x010b,          /**< MPC XL. */
        IRS_PRODUCT_AKAI_FORCE = 0x0120            /**< Force. */
    } irs_product;

    /** Returns the marketing name of a product ("MPC Live II"), or "Unknown". The
        string is owned by the library. */
    IRS_API const char *IRS_CALL irs_product_name(irs_product product);

    /** Description of one supported product, as returned by irs_get_product(). */
    typedef struct irs_product_info
    {
        irs_product product;     /**< The product. */
        const char *name;        /**< Marketing name. Owned by the library. */
        const char *brand;       /**< "Akai Professional". */
        uint16_t usb_vendor_id;  /**< USB vendor id of the remote screen interface. */
        uint16_t usb_product_id; /**< USB product id of the remote screen interface. */
        int32_t screen_width;    /**< Screen width in pixels. */
        int32_t screen_height;   /**< Screen height in pixels. */
    } irs_product_info;

    /** Returns the number of products this library supports. */
    IRS_API size_t IRS_CALL irs_get_product_count(void);

    /** Fills in @p info for the product at @p index (0 to irs_get_product_count() - 1).
        @return ::IRS_OK, or ::IRS_ERROR_INVALID_ARGUMENT if the index is out of range. */
    IRS_API irs_result IRS_CALL irs_get_product(size_t index, irs_product_info *info);

    /** @} */

    /* -------------------------------------------------------------------------- */
    /* Context and events                                                         */
    /* -------------------------------------------------------------------------- */

    /** @defgroup context Context and events
        The context owns device discovery and delivers events.
        @{ */

    /** Opaque library context. */
    typedef struct irs_context irs_context;

    /** Opaque handle to an open device session. */
    typedef struct irs_device irs_device;

    /** Identifies an attached device for the lifetime of its USB connection. Ids
        are never reused within a context. Zero is never a valid id. */
    typedef uint32_t irs_device_id;

    /** Event types. */
    typedef enum irs_event_type
    {
        IRS_EVENT_NONE = 0,

        /** A supported device appeared on the USB bus. Open it with
            irs_device_open(). */
        IRS_EVENT_DEVICE_ATTACHED = 1,

        /** A device left the USB bus. If you had it open, it has already been
            disconnected (you will have received ::IRS_EVENT_DEVICE_DISCONNECTED);
            you must still call irs_device_close(). */
        IRS_EVENT_DEVICE_DETACHED = 2,

        /** An opened device session is connected and ready for frames. Send a
            full-screen frame first (irs_device_send_frame() with no dirty
            rectangles); the device shows a blank screen until you do. After a
            reconnection the library re-sends your last frame for you. */
        IRS_EVENT_DEVICE_CONNECTED = 3,

        /** An opened device session lost its connection. The library keeps trying
            to reconnect for as long as the device remains attached and open. */
        IRS_EVENT_DEVICE_DISCONNECTED = 4,

        /** A touch began, moved or ended. See irs_event::touch. */
        IRS_EVENT_TOUCH = 5,

        /** The user pressed the device's power button. The device does not power
            down by itself; call irs_device_power_down() if you want it to. */
        IRS_EVENT_POWER_BUTTON = 6,

        /** More information about the device is available from
            irs_context_get_device_info(): its firmware and protocol versions,
            which the device reports shortly after the session connects. */
        IRS_EVENT_DEVICE_INFO_CHANGED = 7,

        /** A gesture was recognised. See irs_event::gesture. Only sent for
            the gestures turned on with irs_device_set_gestures(). */
        IRS_EVENT_GESTURE = 8
    } irs_event_type;

    /** Touch phases. */
    typedef enum irs_touch_phase
    {
        IRS_TOUCH_BEGAN = 0, /**< A finger touched the screen. */
        IRS_TOUCH_MOVED = 1, /**< A finger moved. */
        IRS_TOUCH_ENDED = 2  /**< A finger left the screen. */
    } irs_touch_phase;

    /** A touch on the device screen. */
    typedef struct irs_touch
    {
        irs_touch_phase phase; /**< Began, moved or ended. */
        int32_t index;         /**< Identifies the finger; stable from began to ended. 1 to 10. */
        int32_t x;             /**< Horizontal position in screen pixels, 0 at the left. */
        int32_t y;             /**< Vertical position in screen pixels, 0 at the top. */
    } irs_touch;

    /** Gesture types. See irs_device_set_gestures(). */
    typedef enum irs_gesture_type
    {
        /** One finger touched and lifted without moving (and before a long
            press). Sent when the finger lifts. */
        IRS_GESTURE_TAP = 0,

        /** A second tap close to the first, soon after it. The second tap is
            also reported as ::IRS_GESTURE_TAP, just before this. */
        IRS_GESTURE_DOUBLE_TAP = 1,

        /** One finger held still for half a second. Sent while the finger is
            still down; no tap follows when it lifts. Moving the finger
            afterwards starts a drag. */
        IRS_GESTURE_LONG_PRESS = 2,

        /** One finger started moving. irs_gesture::dx and dy give the
            distance from where it first touched. */
        IRS_GESTURE_DRAG_BEGAN = 3,

        /** The dragging finger moved. dx and dy give the movement since the
            previous drag event. */
        IRS_GESTURE_DRAG_MOVED = 4,

        /** The dragging finger lifted (or a second finger touched). */
        IRS_GESTURE_DRAG_ENDED = 5,

        /** Two fingers moved. x and y are their centre; dx and dy its
            movement since the previous event. */
        IRS_GESTURE_SCROLL = 6,

        /** Two fingers moved apart or together. x and y are their centre;
            irs_gesture::scale is the change in their spacing since the previous
            event (above 1 means apart). Often arrives alongside
            ::IRS_GESTURE_SCROLL. */
        IRS_GESTURE_PINCH = 7
    } irs_gesture_type;

    /** A recognised gesture. Positions are in screen pixels. */
    typedef struct irs_gesture
    {
        irs_gesture_type type; /**< Which gesture. */
        int32_t x;             /**< Where it happened (see each type). */
        int32_t y;             /**< Where it happened (see each type). */
        float dx;              /**< Horizontal movement (drag and scroll), else 0. */
        float dy;              /**< Vertical movement (drag and scroll), else 0. */
        float scale;           /**< Spacing change (pinch), else 1. */
    } irs_gesture;

    /** An event, as returned by irs_context_poll_event(). */
    typedef struct irs_event
    {
        irs_event_type type;     /**< What happened. */
        irs_device_id device_id; /**< The device it happened to. */
        irs_touch touch;         /**< Valid for ::IRS_EVENT_TOUCH only. */
        irs_gesture gesture;     /**< Valid for ::IRS_EVENT_GESTURE only. */

        /** Reserved, so that later 2.x versions can add event data without
            changing the size of this structure. Ignore it. */
        uint8_t reserved[64];
    } irs_event;

    /** Creates a library context and starts looking for devices.

        Devices that are already attached are reported as ::IRS_EVENT_DEVICE_ATTACHED
        events shortly afterwards.

        @param[out] context Receives the new context.
        @return ::IRS_OK, or an error if USB could not be initialised. */
    IRS_API irs_result IRS_CALL irs_context_create(irs_context **context);

    /** Destroys a context. Any devices still open are closed first. Passing null
        does nothing. */
    IRS_API void IRS_CALL irs_context_destroy(irs_context *context);

    /** Takes the next event from the queue, without waiting.

        @return 1 if @p event was filled in, 0 if the queue was empty. */
    IRS_API int IRS_CALL irs_context_poll_event(irs_context *context, irs_event *event);

    /** Takes the next event from the queue, waiting up to @p timeout_ms
        milliseconds for one to arrive. A negative timeout waits forever.

        @return 1 if @p event was filled in, 0 on timeout. */
    IRS_API int IRS_CALL irs_context_wait_event(irs_context *context,
                                                irs_event *event,
                                                int32_t timeout_ms);

    /** Wakes up a thread blocked in irs_context_wait_event(), which then returns 0.
        Useful when shutting down. */
    IRS_API void IRS_CALL irs_context_interrupt_wait(irs_context *context);

    /** @} */

    /* -------------------------------------------------------------------------- */
    /* Devices                                                                    */
    /* -------------------------------------------------------------------------- */

    /** @defgroup devices Devices
        Opening devices and drawing on their screens.
        @{ */

    /** Information about an attached device. Set @c struct_size before use. */
    typedef struct irs_device_info
    {
        uint32_t struct_size;        /**< Set to sizeof(irs_device_info). */
        irs_device_id device_id;     /**< The device's id. */
        irs_product product;         /**< Product type. */
        const char *product_name;    /**< Marketing name. Owned by the library. */
        uint16_t usb_vendor_id;      /**< USB vendor id. */
        uint16_t usb_product_id;     /**< USB product id. */
        uint16_t usb_device_version; /**< USB bcdDevice (firmware protocol revision). */
        char serial_number[64];      /**< USB serial number, NUL terminated. */
        char usb_product_string[64]; /**< USB product string, NUL terminated. */
        int32_t screen_width;        /**< Screen width in pixels. */
        int32_t screen_height;       /**< Screen height in pixels. */

        /** Where the device is plugged in: the USB bus number, then the port
            on each hub from the computer outwards, for example "20-1.2". It
            stays the same while the device stays in the same socket.
            NUL terminated. */
        char usb_port_path[32];

        /** The device's firmware version, for example "3.7.0.42". Empty
            until the device has been opened and has reported it
            (::IRS_EVENT_DEVICE_INFO_CHANGED). NUL terminated. */
        char firmware_version[32];

        /** The device's control protocol version (see the protocol
            specification), or -1 until it has been opened and has reported it
            (::IRS_EVENT_DEVICE_INFO_CHANGED). */
        int32_t protocol_version;
    } irs_device_info;

    /** Gets information about an attached device (open or not).

        @return ::IRS_OK, ::IRS_ERROR_NOT_FOUND if the id is not attached, or
        ::IRS_ERROR_INVALID_ARGUMENT if @c struct_size is too small. */
    IRS_API irs_result IRS_CALL irs_context_get_device_info(irs_context *context,
                                                            irs_device_id device_id,
                                                            irs_device_info *info);

    /** Lists the ids of all attached devices.

        @param context  The context.
        @param ids      Array to fill, or null to only count.
        @param capacity Number of elements in @p ids.
        @return The number of attached devices (which may exceed @p capacity). */
    IRS_API size_t IRS_CALL irs_context_get_attached_devices(irs_context *context,
                                                             irs_device_id *ids,
                                                             size_t capacity);

    /** Opens a session with an attached device.

        Opening claims the device's remote screen USB interface, so only one
        application at a time can open a device. (Close the MPC or Force desktop
        software first if it is running.)

        The function returns immediately; ::IRS_EVENT_DEVICE_CONNECTED arrives when
        the session is ready.

        @param context     The context.
        @param device_id   The device, from ::IRS_EVENT_DEVICE_ATTACHED or
                           irs_context_get_attached_devices().
        @param[out] device Receives the session handle.
        @return ::IRS_OK, ::IRS_ERROR_NOT_FOUND, ::IRS_ERROR_BUSY or ::IRS_ERROR_USB. */
    IRS_API irs_result IRS_CALL irs_device_open(irs_context *context,
                                                irs_device_id device_id,
                                                irs_device **device);

    /** Closes a device session and releases the USB interface. The device stays
        in controller mode, showing its last frame. Passing null does nothing. */
    IRS_API void IRS_CALL irs_device_close(irs_device *device);

    /** Returns the id of an open device. */
    IRS_API irs_device_id IRS_CALL irs_device_get_id(irs_device *device);

    /** Returns non-zero while the session is connected. */
    IRS_API int IRS_CALL irs_device_is_connected(irs_device *device);

    /** Pixel formats accepted by irs_device_send_frame(). */
    typedef enum irs_pixel_format
    {
        IRS_PIXEL_FORMAT_RGB24 = 0,  /**< 3 bytes per pixel: R, G, B. */
        IRS_PIXEL_FORMAT_BGR24 = 1,  /**< 3 bytes per pixel: B, G, R. */
        IRS_PIXEL_FORMAT_RGBA32 = 2, /**< 4 bytes per pixel: R, G, B, A (A ignored). */
        IRS_PIXEL_FORMAT_BGRA32 = 3  /**< 4 bytes per pixel: B, G, R, A (A ignored). This is
                                          the native layout of most 32-bit framebuffers on
                                          little-endian machines. */
    } irs_pixel_format;

    /** A rectangle in screen pixels. */
    typedef struct irs_rect
    {
        int32_t x;      /**< Left edge. */
        int32_t y;      /**< Top edge. */
        int32_t width;  /**< Width; zero or negative means empty. */
        int32_t height; /**< Height; zero or negative means empty. */
    } irs_rect;

    /** Returns non-zero if the device can accept a frame right now without
        irs_device_send_frame() having to wait for the previous one to finish.

        Polling this before you render lets you skip frames instead of queueing
        them, which keeps touch-to-screen latency low. */
    IRS_API int IRS_CALL irs_device_is_ready_for_frame(irs_device *device);

    /** Sends a frame to the device screen, with your own dirty rectangles.

        See also irs_device_present_frame(), which works out the changes for
        you and never waits.

        The library copies the pixels it needs before returning; you may reuse the
        buffer immediately. Compression and transfer happen on a background
        thread. If a previous frame is still in flight the call waits for it
        (up to one second).

        @param device       The device.
        @param pixels       Top-left pixel of a buffer the size of the full screen
                            (irs_device_info::screen_width x screen_height).
        @param stride_bytes Bytes from the start of one row to the next.
        @param format       Layout of each pixel.
        @param dirty_rects  Regions that changed since the last frame, or null to
                            send the whole screen. Rectangles are clipped to the
                            screen. Sending only what changed is much faster.
        @param num_dirty_rects Number of entries in @p dirty_rects.
        @return ::IRS_OK, ::IRS_ERROR_NOT_CONNECTED, ::IRS_ERROR_TIMEOUT or
                ::IRS_ERROR_INVALID_ARGUMENT. */
    IRS_API irs_result IRS_CALL irs_device_send_frame(irs_device *device,
                                                      const void *pixels,
                                                      size_t stride_bytes,
                                                      irs_pixel_format format,
                                                      const irs_rect *dirty_rects,
                                                      size_t num_dirty_rects);

    /** Shows a complete frame on the device, sending only what changed.

        The simplest way to drive the screen: call it whenever you have drawn a
        new frame, at any rate, with the whole screen.

        - The library compares the frame with what the device shows (in 16 x 16
          pixel tiles) and sends only the tiles that changed. A frame identical
          to the last is not sent at all.
        - It never waits. If the device is still busy with an earlier frame,
          the new one is held, and the newest held frame is sent as soon as the
          device is ready; frames in between are dropped (counted in
          irs_device_stats::frames_replaced), so the screen never lags behind.
        - A frame presented while the device is disconnected is shown when it
          connects.

        The pixels are copied before it returns. Use either this function or
        irs_device_send_frame() for a device, not both: a frame sent with
        irs_device_send_frame() cancels a presented frame that is still waiting.

        @param device       The device.
        @param pixels       Top-left pixel of a full-screen buffer
                            (irs_device_info::screen_width x screen_height).
        @param stride_bytes Bytes from the start of one row to the next.
        @param format       Layout of each pixel.
        @return ::IRS_OK or ::IRS_ERROR_INVALID_ARGUMENT. */
    IRS_API irs_result IRS_CALL irs_device_present_frame(irs_device *device,
                                                         const void *pixels,
                                                         size_t stride_bytes,
                                                         irs_pixel_format format);

/** The bit for one gesture type in an irs_device_set_gestures() mask. */
#define IRS_GESTURE_BIT(type) (1u << (type))

/** Every gesture, for irs_device_set_gestures(). */
#define IRS_GESTURES_ALL 0xffffffffu

    /** Chooses which gestures the library recognises for a device and reports
        as ::IRS_EVENT_GESTURE events. None are on until you call this.

        Recognition happens in the library, from the touches the device already
        sends; raw ::IRS_EVENT_TOUCH events are always delivered as well.

        @param device       The device.
        @param gesture_mask ::IRS_GESTURE_BIT() values ORed together (for
                            example <tt>IRS_GESTURE_BIT(IRS_GESTURE_TAP) |
                            IRS_GESTURE_BIT(IRS_GESTURE_SCROLL)</tt>),
                            ::IRS_GESTURES_ALL, or 0 to turn gestures off.
        @return ::IRS_OK. */
    IRS_API irs_result IRS_CALL irs_device_set_gestures(irs_device *device, uint32_t gesture_mask);

/** Highest value accepted by irs_device_set_brightness(). */
#define IRS_MAX_BRIGHTNESS 31

    /** Sets the screen backlight brightness, from 0 (darkest) to
        ::IRS_MAX_BRIGHTNESS. The device starts at its controller-mode default. */
    IRS_API irs_result IRS_CALL irs_device_set_brightness(irs_device *device, int32_t brightness);

    /** Turns the device's screensaver (backlight dimming) on or off. */
    IRS_API irs_result IRS_CALL irs_device_set_screensaver(irs_device *device, int enabled);

    /** Asks the device to leave controller mode and restart in standalone mode.
        The device disconnects shortly afterwards. */
    IRS_API irs_result IRS_CALL irs_device_restart_standalone(irs_device *device);

    /** Asks the device to power down. */
    IRS_API irs_result IRS_CALL irs_device_power_down(irs_device *device);

    /** @} */

    /* -------------------------------------------------------------------------- */
    /* Diagnostics                                                                */
    /* -------------------------------------------------------------------------- */

    /** @defgroup diagnostics Diagnostics
        Logging and per-device statistics.
        @{ */

    /** Log message levels, from most to least severe. */
    typedef enum irs_log_level
    {
        IRS_LOG_ERROR = 0,   /**< Something failed. */
        IRS_LOG_WARNING = 1, /**< Something unexpected that the library recovered from. */
        IRS_LOG_INFO = 2,    /**< Devices arriving and leaving, sessions connecting. */
        IRS_LOG_DEBUG = 3    /**< Detail for diagnosing problems, including libusb's messages. */
    } irs_log_level;

    /** Receives log messages. See irs_set_log_callback().

        @param level     The message's level.
        @param message   The message: one line, without a trailing newline. Only
                         valid during the call.
        @param user_data The pointer given to irs_set_log_callback(). */
    typedef void(IRS_CALL *irs_log_callback)(irs_log_level level,
                                             const char *message,
                                             void *user_data);

    /** Sends the library's log messages to @p callback.

        Unlike everything else in the SDK, the callback is called on the
        library's own threads. Calls are serialised (never two at once), but
        the callback must be quick and must not call any SDK function.

        The setting applies to the whole library and may be changed at any time,
        including before irs_context_create(). Pass a null callback to stop.
        Without a callback, setting the environment variable @c IRS_LOG to
        @c error, @c warning, @c info or @c debug prints messages to stderr.

        @param callback  The callback, or null.
        @param max_level The most verbose level to deliver.
        @param user_data Passed to every call of @p callback. */
    IRS_API void IRS_CALL irs_set_log_callback(irs_log_callback callback,
                                               irs_log_level max_level,
                                               void *user_data);

    /** Statistics for an open device, from irs_device_get_stats(). Set
        @c struct_size before use. Counts start at zero when the device is
        opened and are never reset while it stays open. */
    typedef struct irs_device_stats
    {
        uint32_t struct_size;    /**< Set to sizeof(irs_device_stats). */
        uint32_t connections;    /**< Times the session has connected (reconnections included). */
        uint64_t frames_sent;     /**< Frames sent to the device (by either irs_device_send_frame() or irs_device_present_frame()). */
        uint64_t frame_timeouts;  /**< Calls to irs_device_send_frame() that timed out. */
        uint64_t frames_replaced; /**< Presented frames replaced by a newer one before the device was ready for them. */
        uint64_t touch_events;   /**< Touch events received. */
        uint64_t bytes_sent;     /**< Bytes sent to the device (all messages, before USB framing). */
        uint64_t bytes_received; /**< Bytes received from the device. */
    } irs_device_stats;

    /** Gets statistics for an open device.

        @return ::IRS_OK, or ::IRS_ERROR_INVALID_ARGUMENT if @c struct_size is
        too small. */
    IRS_API irs_result IRS_CALL irs_device_get_stats(irs_device *device, irs_device_stats *stats);

    /** @} */

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* INMUSIC_REMOTE_SCREEN_H */
