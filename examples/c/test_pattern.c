/*==============================================================================
 * test_pattern.c
 * Copyright 2026 inMusic Brands.
 * SPDX-License-Identifier: MIT
 *
 * Remote Screen SDK example (C): find devices, open each one, draw a test
 * pattern on its screen and print touches. Press Ctrl+C to quit.
 *============================================================================*/

#include <inmusic/remote_screen.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DEVICES 8

static volatile sig_atomic_t quit = 0;
static irs_context *context = NULL;

static void on_signal(int sig)
{
    (void) sig;
    quit = 1;
    if (context)
        irs_context_interrupt_wait(context);
}

/* Library log messages. Called on library threads, so keep it simple. */
static void IRS_CALL on_log(irs_log_level level, const char *message, void *user_data)
{
    static const char *levels[] = {"error", "warning", "info", "debug"};
    (void) user_data;
    fprintf(stderr, "  (sdk %s) %s\n", levels[level], message);
}

/* Colour bars, with a white frame and a cross so you can check alignment. */
static void draw_test_pattern(uint8_t *pixels, int width, int height)
{
    static const uint8_t bars[8][3] = {
        {255, 255, 255},
        {255, 255,   0},
        {  0, 255, 255},
        {  0, 255,   0},
        {255,   0, 255},
        {255,   0,   0},
        {  0,   0, 255},
        {  0,   0,   0},
    };

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            uint8_t *p = pixels + ((size_t) y * (size_t) width + (size_t) x) * 3;
            const uint8_t *c = bars[(x * 8) / width];
            const int edge = x < 4 || y < 4 || x >= width - 4 || y >= height - 4;
            const int cross = abs(x - width / 2) < 2 || abs(y - height / 2) < 2;

            if (edge || cross)
                memset(p, 255, 3);
            else
                memcpy(p, c, 3);
        }
    }
}

int main(void)
{
    irs_device *devices[MAX_DEVICES] = {0};
    uint8_t *pixels = NULL;
    int width = 0, height = 0;

    if (!IRS_LIBRARY_IS_COMPATIBLE())
    {
        fprintf(stderr, "Incompatible library version %s\n", irs_get_version_string());
        return 1;
    }

    printf("inMusic Remote Screen SDK %s\n", irs_get_version_string());

    /* Show the library's warnings and errors. */
    irs_set_log_callback(on_log, IRS_LOG_WARNING, NULL);

    irs_result r = irs_context_create(&context);
    if (r != IRS_OK)
    {
        fprintf(stderr, "irs_context_create: %s\n", irs_result_string(r));
        return 1;
    }

    signal(SIGINT, on_signal);
    printf("Waiting for devices in controller mode. Press Ctrl+C to quit.\n");

    while (!quit)
    {
        irs_event event;
        if (!irs_context_wait_event(context, &event, -1))
            continue;

        switch (event.type)
        {
            case IRS_EVENT_DEVICE_ATTACHED:
            {
                irs_device_info info;
                memset(&info, 0, sizeof(info));
                info.struct_size = sizeof(info);
                irs_context_get_device_info(context, event.device_id, &info);
                printf("[%u] attached: %s, serial '%s', USB port %s, %dx%d\n",
                       event.device_id,
                       info.product_name,
                       info.serial_number,
                       info.usb_port_path,
                       info.screen_width,
                       info.screen_height);

                if (event.device_id < MAX_DEVICES)
                {
                    r = irs_device_open(context, event.device_id, &devices[event.device_id]);
                    if (r != IRS_OK)
                        printf("[%u] cannot open: %s\n", event.device_id, irs_result_string(r));
                    else
                        irs_device_set_gestures(devices[event.device_id], IRS_GESTURES_ALL);
                }

                if (!pixels)
                {
                    width = info.screen_width;
                    height = info.screen_height;
                    pixels = malloc((size_t) width * (size_t) height * 3);
                    draw_test_pattern(pixels, width, height);
                }
                break;
            }

            case IRS_EVENT_DEVICE_CONNECTED:
            {
                printf("[%u] connected\n", event.device_id);
                r = irs_device_send_frame(devices[event.device_id],
                                          pixels,
                                          (size_t) width * 3,
                                          IRS_PIXEL_FORMAT_RGB24,
                                          NULL,
                                          0);
                if (r != IRS_OK)
                    printf("[%u] send failed: %s\n", event.device_id, irs_result_string(r));
                break;
            }

            case IRS_EVENT_DEVICE_INFO_CHANGED:
            {
                irs_device_info info;
                memset(&info, 0, sizeof(info));
                info.struct_size = sizeof(info);
                if (irs_context_get_device_info(context, event.device_id, &info) == IRS_OK)
                    printf("[%u] firmware %s, control protocol %d\n",
                           event.device_id,
                           info.firmware_version,
                           info.protocol_version);
                break;
            }

            case IRS_EVENT_DEVICE_DISCONNECTED:
            {
                irs_device_stats stats;
                memset(&stats, 0, sizeof(stats));
                stats.struct_size = sizeof(stats);
                printf("[%u] disconnected\n", event.device_id);
                if (event.device_id < MAX_DEVICES && devices[event.device_id]
                    && irs_device_get_stats(devices[event.device_id], &stats) == IRS_OK)
                    printf("[%u] so far: %llu frames, %llu bytes sent, %u connections\n",
                           event.device_id,
                           (unsigned long long) stats.frames_sent,
                           (unsigned long long) stats.bytes_sent,
                           stats.connections);
                break;
            }

            case IRS_EVENT_DEVICE_DETACHED:
            {
                printf("[%u] detached\n", event.device_id);
                if (event.device_id < MAX_DEVICES)
                {
                    irs_device_close(devices[event.device_id]);
                    devices[event.device_id] = NULL;
                }
                break;
            }

            case IRS_EVENT_TOUCH:
            {
                static const char *phases[] = {"began", "moved", "ended"};
                printf("[%u] touch %d %s at (%d, %d)\n",
                       event.device_id,
                       event.touch.index,
                       phases[event.touch.phase],
                       event.touch.x,
                       event.touch.y);
                break;
            }

            case IRS_EVENT_GESTURE:
            {
                static const char *names[] = {"tap", "double tap", "long press", "drag began",
                                              "drag moved", "drag ended", "scroll", "pinch"};
                const irs_gesture *g = &event.gesture;
                printf("[%u] %s at (%d, %d)", event.device_id, names[g->type], g->x, g->y);
                if (g->type >= IRS_GESTURE_DRAG_BEGAN && g->type <= IRS_GESTURE_SCROLL)
                    printf(" moved (%.1f, %.1f)", g->dx, g->dy);
                if (g->type == IRS_GESTURE_PINCH)
                    printf(" scale %.3f", g->scale);
                printf("\n");
                break;
            }

            case IRS_EVENT_POWER_BUTTON:
            {
                printf("[%u] power button pressed\n", event.device_id);
                break;
            }

            default:
            {
                break;
            }
        }
    }

    for (int i = 0; i < MAX_DEVICES; ++i)
        irs_device_close(devices[i]);

    irs_context_destroy(context);
    free(pixels);
    return 0;
}
