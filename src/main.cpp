#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#ifdef __ORBIS__
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/UserService.h>
#include <orbis/Pad.h>
#include <orbis/Sysmodule.h>
#endif

#define FRAME_WIDTH   1920
#define FRAME_HEIGHT  1080
#define NUM_BUFFERS   2

static volatile bool g_running = true;

#ifdef __ORBIS__
struct FrameBuffer {
    uint32_t* pixels;
    size_t size;
};

static int g_videoHandle = -1;
static int g_padHandle = -1;
static OrbisKernelEqueue g_flipQueue;
static uint32_t g_frameBufferMem[NUM_BUFFERS][FRAME_WIDTH * FRAME_HEIGHT];
#endif

static void drawUI(uint32_t* buf, uint32_t frame, uint32_t color) {
    // Fast native 32-bit ARGB fill (replace with your own sprite/menu/HUD renderer)
    // Keeping work under 16.6 ms per frame locks the app to a smooth 60 FPS.
    for (int y = 0; y < FRAME_HEIGHT; y += 2) {
        uint32_t* row = buf + (y * FRAME_WIDTH);
        for (int x = 0; x < FRAME_WIDTH; x++) {
            row[x] = color;
        }
    }
    // Simple animated loading/FPS bar across the bottom of the TV screen
    int barX = (int)((frame * 12) % (FRAME_WIDTH - 240));
    for (int y = FRAME_HEIGHT - 80; y < FRAME_HEIGHT - 56; y++) {
        uint32_t* row = buf + (y * FRAME_WIDTH);
        for (int x = barX; x < barX + 240; x++) {
            row[x] = 0xFF00E5FF; // Cyan bar
        }
    }
}

extern "C" int _main(int argc, char** argv) {
    (void)argc;
    (void)argv;

#ifdef __ORBIS__
    sceUserServiceInitialize(NULL);
    scePadInit();

    OrbisUserServiceUserId userId = 0;
    sceUserServiceGetInitialUser(&userId);
    g_padHandle = scePadOpen(userId, 0, 0, NULL);

    g_videoHandle = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, 0);
    if (g_videoHandle >= 0) {
        sceKernelCreateEqueue(&g_flipQueue, "flip_queue");
        sceVideoOutAddFlipEvent(g_flipQueue, g_videoHandle, 0);

        OrbisVideoOutBufferAttribute attr;
        sceVideoOutSetBufferAttribute(
            &attr,
            ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8R8G8B8_SRGB,
            ORBIS_VIDEO_OUT_TILING_MODE_LINEAR,
            ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
            FRAME_WIDTH,
            FRAME_HEIGHT,
            FRAME_WIDTH
        );

        void* addrs[NUM_BUFFERS] = { g_frameBufferMem[0], g_frameBufferMem[1] };
        sceVideoOutRegisterBuffers(g_videoHandle, 0, addrs, NUM_BUFFERS, &attr);
        sceVideoOutSetFlipRate(g_videoHandle, 0); // 0 = 60 Hz locked (VSync)
    }

    int curBuf = 0;
    uint32_t frame = 0;
    uint32_t bgColor = 0xFF0B0E17; // Dark void background

    while (g_running) {
        OrbisPadData padData;
        if (g_padHandle >= 0 && scePadReadState(g_padHandle, &padData) == 0) {
            // Press X to switch accent color, OPTIONS to exit cleanly
            if (padData.buttons & ORBIS_PAD_BUTTON_CROSS) {
                bgColor = 0xFF102030;
            } else {
                bgColor = 0xFF0B0E17;
            }
            if (padData.buttons & ORBIS_PAD_BUTTON_OPTIONS) {
                g_running = false;
            }
        }

        if (g_videoHandle >= 0) {
            drawUI(g_frameBufferMem[curBuf], frame++, bgColor);
            sceVideoOutSubmitFlip(g_videoHandle, curBuf, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0);

            OrbisKernelEvent ev;
            int num = 0;
            sceKernelWaitEqueue(g_flipQueue, &ev, 1, &num, NULL);
            curBuf = (curBuf + 1) % NUM_BUFFERS;
        }
    }

    if (g_videoHandle >= 0) {
        sceVideoOutClose(g_videoHandle);
    }
    if (g_padHandle >= 0) {
        scePadClose(g_padHandle);
    }
#else
    volatile uint32_t frame = 0;
    while (g_running) {
        frame++;
    }
#endif
    return 0;
}
