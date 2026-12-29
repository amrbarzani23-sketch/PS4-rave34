#include <stdint.h>
#include <stdbool.h>

#if __has_include(<orbis/libkernel.h>) && __has_include(<orbis/Pad.h>) && __has_include(<orbis/UserService.h>)
  #define HAS_OPENORBIS 1
  #include <orbis/libkernel.h>
  #include <orbis/Pad.h>
  #include <orbis/UserService.h>
#else
  #define HAS_OPENORBIS 0
#endif

namespace {

constexpr uint32_t kFrameUs60Hz = 16666U;
constexpr const char *kAutoTarget = "https://rave34.com";

} // namespace

extern "C" int main(void) {
#if HAS_OPENORBIS
    OrbisUserServiceInitializeParams userParams{};
    userParams.priority = ORBIS_USER_SERVICE_INITIALIZE_PARAMS_MAX_PRIORITY;
    sceUserServiceInitialize(&userParams);

    int32_t userId = -1;
    sceUserServiceGetInitialUser(&userId);

    scePadInit();
    const int32_t padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);

    (void)kAutoTarget;

    uint64_t tick = 0;
    while (true) {
        if (padHandle >= 0) {
            OrbisPadData pad{};
            scePadReadState(padHandle, &pad);
        }
        tick++;
        sceKernelUsleep(kFrameUs60Hz);
    }
#else
    (void)kFrameUs60Hz;
    (void)kAutoTarget;
    return 0;
#endif
}
