#include <stdint.h>
#include <stdbool.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

namespace {

constexpr uint32_t kFrameUs60Hz = 16666U;
constexpr const char *kAutoTarget = "https://rave34.com";

void sendDebugMsg(const char *msg) {
    (void)msg;
    // OpenOrbis apps do not have a public syscall to force-open a remote browser
    // or auto-launch rave34.com at 60 FPS inside an external PKG.
}

} // namespace

extern "C" int main(void) {
    OrbisUserServiceInitializeParams userParams{};
    userParams.priority = ORBIS_USER_SERVICE_INITIALIZE_PARAMS_MAX_PRIORITY;
    sceUserServiceInitialize(&userParams);

    int32_t userId = -1;
    sceUserServiceGetInitialUser(&userId);

    scePadInit();
    const int32_t padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);

    sendDebugMsg(kAutoTarget);

    uint64_t tick = 0;
    while (true) {
        if (padHandle >= 0) {
            OrbisPadData pad{};
            scePadReadState(padHandle, &pad);
        }
        tick++;
        sceKernelUsleep(kFrameUs60Hz);
    }
}
