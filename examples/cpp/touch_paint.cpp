//==============================================================================
// touch_paint.cpp
// Copyright 2026 inMusic Brands.
// SPDX-License-Identifier: MIT
//
// Remote Screen SDK example (C++): finger painting. Opens the first device
// that appears, and paints a coloured dot under every finger. Double-tap (or
// touch the top-left corner) to clear the screen.
//
// It draws into its own buffer and hands the whole buffer to PresentFrame()
// after every change: the library works out what changed, sends only that, and
// never makes the app wait or fall behind.
//==============================================================================

#include <inmusic/remote_screen.hpp>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <map>
#include <vector>

namespace irs = inmusic::remote_screen;

namespace
{
    constexpr int brushRadius = 12;

    struct Canvas
    {
        int width = 0, height = 0;
        std::vector<uint8_t> pixels; // BGRA32

        void Resize(int w, int h)
        {
            width = w;
            height = h;
            pixels.assign(size_t(w) * size_t(h) * 4, 0);
            Clear();
        }

        void Clear()
        {
            for (size_t i = 0; i < pixels.size(); i += 4)
            {
                pixels[i + 0] = 40; // B
                pixels[i + 1] = 24; // G
                pixels[i + 2] = 16; // R
                pixels[i + 3] = 255;
            }
        }

        void Dot(int cx, int cy, uint8_t r, uint8_t g, uint8_t b)
        {
            const int x0 = std::max(0, cx - brushRadius), x1 = std::min(width, cx + brushRadius);
            const int y0 = std::max(0, cy - brushRadius), y1 = std::min(height, cy + brushRadius);

            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x)
                    if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= brushRadius * brushRadius)
                    {
                        uint8_t *p = &pixels[(size_t(y) * size_t(width) + size_t(x)) * 4];
                        p[0] = b;
                        p[1] = g;
                        p[2] = r;
                    }
        }

        size_t Stride() const { return size_t(width) * 4; }
    };

    void FingerColour(int index, uint8_t &r, uint8_t &g, uint8_t &b)
    {
        static const uint8_t colours[][3] = {
            {255,  80,  80},
            { 80, 255,  80},
            { 80, 160, 255},
            {255, 220,  60},
            {220,  80, 255},
        };
        const auto &c = colours[size_t(index) % (sizeof(colours) / sizeof(colours[0]))];
        r = c[0];
        g = c[1];
        b = c[2];
    }
} // namespace

int main()
{
    try
    {
        std::cout << "inMusic Remote Screen SDK " << irs_get_version_string() << "\n"
                  << "Waiting for a device in controller mode...\n";

        irs::Context context;
        irs::Device device;
        Canvas canvas;

        for (;;)
        {
            auto event = context.Wait(std::chrono::milliseconds(100));
            bool changed = false;

            if (event)
            {
                switch (event->type)
                {
                    case IRS_EVENT_DEVICE_ATTACHED:
                        if (!device)
                        {
                            const irs::DeviceInfo info = context.Info(event->device_id);
                            std::cout << "Opening " << info.productName << "\n";
                            canvas.Resize(info.width, info.height);
                            device = context.Open(event->device_id);
                            changed = true; // Shown as soon as the device connects
                            // The library recognises gestures from the touches.
                            device.SetGestures(IRS_GESTURE_BIT(IRS_GESTURE_DOUBLE_TAP));
                        }
                        break;


                    case IRS_EVENT_DEVICE_DETACHED:
                        if (device && event->device_id == device.Id())
                        {
                            std::cout << "Device unplugged\n";
                            device = irs::Device();
                        }
                        break;

                    case IRS_EVENT_TOUCH:
                        if (device && event->device_id == device.Id()
                            && event->touch.phase != IRS_TOUCH_ENDED)
                        {
                            if (event->touch.x < 60 && event->touch.y < 60)
                            {
                                canvas.Clear();
                            }
                            else
                            {
                                uint8_t r, g, b;
                                FingerColour(event->touch.index, r, g, b);
                                canvas.Dot(event->touch.x, event->touch.y, r, g, b);
                            }
                            changed = true;
                        }
                        break;

                    case IRS_EVENT_GESTURE:
                        if (device && event->device_id == device.Id()
                            && event->gesture.type == IRS_GESTURE_DOUBLE_TAP)
                        {
                            canvas.Clear();
                            changed = true;
                        }
                        break;

                    case IRS_EVENT_POWER_BUTTON:
                        std::cout << "Power button: quitting\n";
                        return 0;

                    default:
                        break;
                }
            }

            // Hand over the whole canvas; the library sends only what changed.
            if (device && changed)
                device.PresentFrame(canvas.pixels.data(), canvas.Stride(), IRS_PIXEL_FORMAT_BGRA32);
        }
    }
    catch (const irs::Error &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
