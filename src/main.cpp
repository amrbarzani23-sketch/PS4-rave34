#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

#define TARGET_URL "https://rave34.com"

int main(void) {
    // Initialize UserService & DualShock 4 controller
    OrbisUserServiceInitializeParams userParams = {
        ORBIS_USER_SERVICE_INITIALIZE_PARAMS_MAX_PRIORITY
    };
    sceUserServiceInitialize(&userParams);

    int32_t userId = -1;
    sceUserServiceGetInitialUser(&userId);

    scePadInit();
    int32_t padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
    if (padHandle < 0) {
        printf("[ERROR] Controller init failed (%d)\n", padHandle);
        sceKernelSleep(3);
        return -1;
    }

    int selected = 0;
    const int itemCount = 3;
    const char *items[3] = {
        "1. Open Target URL Info (rave34.com)",
        "2. Test Controller & 60Hz Loop",
        "3. Exit to PS4 XMB"
    };

    uint32_t prevButtons = 0;
    uint64_t frameCount = 0;
    bool running = true;
    OrbisPadData padData;

    while (running) {
        int ret = scePadReadState(padHandle, &padData);
        if (ret == 0 && padData.connected) {
            uint32_t pressed = padData.buttons & ~prevButtons;
            prevButtons = padData.buttons;

            if (pressed & ORBIS_PAD_BUTTON_UP) {
                selected = (selected - 1 + itemCount) % itemCount;
            }
            if (pressed & ORBIS_PAD_BUTTON_DOWN) {
                selected = (selected + 1) % itemCount;
            }
            if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                if (selected == 0) {
                    printf("\n[LAUNCH] Target: %s\n", TARGET_URL);
                    printf("Tip: Open in Orbis Web / PS4 Browser with GoldHEN FPS Counter ON.\n");
                } else if (selected == 1) {
                    printf("\n[PAD] L-Stick:(%u,%u) R-Stick:(%u,%u) Frame:%llu\n",
                           padData.leftStick.x, padData.leftStick.y,
                           padData.rightStick.x, padData.rightStick.y,
                           (unsigned long long)frameCount);
                } else if (selected == 2) {
                    running = false;
                }
            }
            if (pressed & ORBIS_PAD_BUTTON_CIRCLE) {
                running = false;
            }

            printf("\x1b[2J\x1b[H");
            printf("=== PS4 Homebrew Launcher ===\n");
            printf("Loop: 60 Hz pacing | Frame: %llu\n\n", (unsigned long long)frameCount);
            for (int i = 0; i < itemCount; i++) {
                printf(" %s %s\n", (i == selected) ? ">" : " ", items[i]);
            }
            printf("\n[D-Pad] Move  [X] Select  [O] Exit\n");
        }

        frameCount++;
        // 60 Hz loop pacing (~16.6 ms per frame)
        sceKernelUsleep(16666);
    }

    scePadClose(padHandle);
    return 0;
}
