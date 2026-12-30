#include <stdint.h>
#include <stdbool.h>

#ifdef __ORBIS__
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#endif

#define FRAME_WIDTH   1920
#define FRAME_HEIGHT  1080
#define NUM_BUFFERS   2

static volatile bool g_running = true;

#ifdef __ORBIS__
static int g_videoHandle = -1;
static OrbisKernelEqueue g_flipQueue;
static uint32_t g_frameBufferMem[NUM_BUFFERS][FRAME_WIDTH * FRAME_HEIGHT];
#endif

static inline void drawRect(uint32_t* buf, int x0, int y0, int w, int h, uint32_t color) {
    if (x0 < 0) { w += x0; x0 = 0; }
    if (y0 < 0) { h += y0; y0 = 0; }
    if (x0 + w > FRAME_WIDTH)  w = FRAME_WIDTH - x0;
    if (y0 + h > FRAME_HEIGHT) h = FRAME_HEIGHT - y0;
    if (w <= 0 || h <= 0) return;

    for (int y = y0; y < y0 + h; y++) {
        uint32_t* row = buf + (y * FRAME_WIDTH) + x0;
        for (int x = 0; x < w; x++) {
            row[x] = color;
        }
    }
}

static void renderScene(uint32_t* buf, uint32_t frame) {
    // Deep horizon gradient-like bands (fast integer fills, no per-pixel trig)
    drawRect(buf, 0, 0, FRAME_WIDTH, 260, 0xFF070A12);
    drawRect(buf, 0, 260, FRAME_WIDTH, 260, 0xFF0C1222);
    drawRect(buf, 0, 520, FRAME_WIDTH, FRAME_HEIGHT - 520, 0xFF090D16);

    // Road surface
    int roadLeft = 520;
    int roadWidth = 880;
    drawRect(buf, roadLeft, 0, roadWidth, FRAME_HEIGHT, 0xFF161B26);

    // Subtle shoulder & glowing edges
    drawRect(buf, roadLeft - 24, 0, 24, FRAME_HEIGHT, 0xFF0F172A);
    drawRect(buf, roadLeft + roadWidth, 0, 24, FRAME_HEIGHT, 0xFF0F172A);
    drawRect(buf, roadLeft - 6, 0, 6, FRAME_HEIGHT, 0xFF00E5FF);
    drawRect(buf, roadLeft + roadWidth, 0, 6, FRAME_HEIGHT, 0xFF00E5FF);

    // Two-lane dashed dividers scrolling smoothly at 60 FPS
    int dashPeriod = 150;
    int dashHeight = 76;
    int scroll = (int)((frame * 18) % dashPeriod);
    int lane1X = roadLeft + (roadWidth / 3) - 6;
    int lane2X = roadLeft + ((roadWidth * 2) / 3) - 6;

    for (int y = -dashPeriod + scroll; y < FRAME_HEIGHT; y += dashPeriod) {
        drawRect(buf, lane1X, y, 12, dashHeight, 0xFFCBD5E1);
        drawRect(buf, lane2X, y, 12, dashHeight, 0xFFCBD5E1);
    }

    // Auto-cruising car centered in lane 1 (gentle sinusoidal sway without pad input)
    int sway = (int)(((frame % 240) < 120 ? (frame % 120) : (120 - (frame % 120))) - 60);
    int carW = 96;
    int carH = 168;
    int carX = lane1X - (carW / 2) + 6 + (sway / 2);
    int carY = FRAME_HEIGHT - 250;

    drawRect(buf, carX + 8, carY + 10, carW, carH, 0xFF020617);                 // Ground shadow
    drawRect(buf, carX, carY, carW, carH, 0xFF2563EB);                         // Body
    drawRect(buf, carX + 10, carY + 32, carW - 20, 46, 0xFF0F172A);           // Windshield
    drawRect(buf, carX + 14, carY + carH - 30, carW - 28, 18, 0xFF0F172A);    // Rear glass
    drawRect(buf, carX + 8, carY + 4, 20, 10, 0xFFF8FAFC);                     // Left headlight
    drawRect(buf, carX + carW - 28, carY + 4, 20, 10, 0xFFF8FAFC);             // Right headlight
    drawRect(buf, carX + 8, carY + carH - 10, 24, 8, 0xFFEF4444);             // Left taillight
    drawRect(buf, carX + carW - 32, carY + carH - 10, 24, 8, 0xFFEF4444);     // Right taillight
}

extern "C" int _main(int argc, char** argv) {
    (void)argc;
    (void)argv;

#ifdef __ORBIS__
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
        sceVideoOutSetFlipRate(g_videoHandle, 0); // Locked 60 Hz VSync
    }

    int curBuf = 0;
    uint32_t frame = 0;

    while (g_running) {
        if (g_videoHandle >= 0) {
            renderScene(g_frameBufferMem[curBuf], frame++);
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
#endif
    return 0;
}
