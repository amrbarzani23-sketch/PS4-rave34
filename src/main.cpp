#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

namespace {

constexpr const char *kTargetUrl = "https://rave34.com";
constexpr uint64_t kFrameUs60Hz = 16666ULL;

enum class ProfileId {
    TvBalanced = 0,
    DesktopUserAgent,
    LowMemorySafe
};

struct LauncherState {
    int selected = 0;
    ProfileId profile = ProfileId::TvBalanced;
    uint64_t frames = 0;
    uint64_t lastTickUs = 0;
    uint64_t lastDeltaUs = kFrameUs60Hz;
    bool showTelemetry = true;
    char statusLine[128] = "Ready on PS4 DualShock 4";
};

const char *profileName(ProfileId p) {
    switch (p) {
        case ProfileId::TvBalanced:     return "TV Balanced (1080p fit)";
        case ProfileId::DesktopUserAgent: return "Desktop UA Hint (header only)";
        case ProfileId::LowMemorySafe:  return "Low-RAM Safe (fewer tabs)";
    }
    return "Unknown";
}

void setStatus(LauncherState &s, const char *msg) {
    std::snprintf(s.statusLine, sizeof(s.statusLine), "%s", msg);
}

void renderScreen(const LauncherState &s, const OrbisPadData &pad) {
    const char *menu[4] = {
        "Launch Target Info (rave34.com)",
        "Cycle Launch Profile",
        "Toggle Telemetry Readout",
        "Exit to XMB"
    };

    double approxLoopHz = (s.lastDeltaUs > 0) ? (1000000.0 / static_cast<double>(s.lastDeltaUs)) : 0.0;

    std::printf("\x1b[2J\x1b[H");
    std::printf("==============================================\n");
    std::printf("  PS4 Homebrew Launcher (src/main.cpp)       \n");
    std::printf("==============================================\n");
    std::printf("Target  : %s\n", kTargetUrl);
    std::printf("Profile : %s\n", profileName(s.profile));
    std::printf("Status  : %s\n\n", s.statusLine);

    for (int i = 0; i < 4; ++i) {
        std::printf(" %s %d. %s\n", (i == s.selected) ? ">" : " ", i + 1, menu[i]);
    }

    if (s.showTelemetry) {
        std::printf("\n--- Telemetry ---\n");
        std::printf("Frames: %llu | Loop Pace: %.1f Hz (dt=%llu us)\n",
                    static_cast<unsigned long long>(s.frames),
                    approxLoopHz,
                    static_cast<unsigned long long>(s.lastDeltaUs));
        std::printf("Pad: %s | L-Stick(%u,%u) R-Stick(%u,%u)\n",
                    pad.connected ? "Connected" : "Disconnected",
                    pad.leftStick.x, pad.leftStick.y,
                    pad.rightStick.x, pad.rightStick.y);
    }

    std::printf("\n[D-Pad] Move  [L1/R1] Profile  [X] Select  [O] Exit\n");
}

} // namespace

int main() {
    OrbisUserServiceInitializeParams userParams{};
    userParams.priority = ORBIS_USER_SERVICE_INITIALIZE_PARAMS_MAX_PRIORITY;
    sceUserServiceInitialize(&userParams);

    int32_t userId = -1;
    sceUserServiceGetInitialUser(&userId);

    scePadInit();
    const int32_t padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    if (padHandle < 0) {
        std::printf("[ERROR] scePadOpen failed: %d\n", padHandle);
        sceKernelSleep(3);
        return -1;
    }

    LauncherState state{};
    state.lastTickUs = sceKernelGetProcessTime();

    uint32_t prevButtons = 0;
    bool running = true;

    while (running) {
        const uint64_t nowUs = sceKernelGetProcessTime();
        state.lastDeltaUs = (nowUs >= state.lastTickUs) ? (nowUs - state.lastTickUs) : kFrameUs60Hz;
        state.lastTickUs = nowUs;

        OrbisPadData pad{};
        const int ret = scePadReadState(padHandle, &pad);
        if (ret == 0 && pad.connected) {
            const uint32_t pressed = pad.buttons & ~prevButtons;
            prevButtons = pad.buttons;

            // Quick exit combo: L1 + R1 + OPTIONS
            const uint32_t quickExitMask =
                ORBIS_PAD_BUTTON_L1 | ORBIS_PAD_BUTTON_R1 | ORBIS_PAD_BUTTON_OPTIONS;
            if ((pad.buttons & quickExitMask) == quickExitMask) {
                running = false;
                break;
            }

            if (pressed & ORBIS_PAD_BUTTON_UP) {
                state.selected = (state.selected + 3) % 4;
            }
            if (pressed & ORBIS_PAD_BUTTON_DOWN) {
                state.selected = (state.selected + 1) % 4;
            }
            if (pressed & (ORBIS_PAD_BUTTON_L1 | ORBIS_PAD_BUTTON_R1)) {
                int next = (static_cast<int>(state.profile) + 1) % 3;
                state.profile = static_cast<ProfileId>(next);
                setStatus(state, "Switched launch profile");
            }
            if (pressed & ORBIS_PAD_BUTTON_TRIANGLE) {
                state.showTelemetry = !state.showTelemetry;
                setStatus(state, state.showTelemetry ? "Telemetry ON" : "Telemetry OFF");
            }
            if (pressed & ORBIS_PAD_BUTTON_CIRCLE) {
                running = false;
            }
            if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                switch (state.selected) {
                    case 0:
                        setStatus(state, "Use OrbisWeb / GoldHEN FPS overlay for live page");
                        break;
                    case 1: {
                        int next = (static_cast<int>(state.profile) + 1) % 3;
                        state.profile = static_cast<ProfileId>(next);
                        setStatus(state, "Profile updated");
                        break;
                    }
                    case 2:
                        state.showTelemetry = !state.showTelemetry;
                        setStatus(state, "Toggled telemetry");
                        break;
                    case 3:
                        running = false;
                        break;
                }
            }

            renderScreen(state, pad);
        }

        state.frames++;
        sceKernelUsleep(static_cast<uint32_t>(kFrameUs60Hz));
    }

    scePadClose(padHandle);
    return 0;
}
