#include <orbis/libkernel.h>
#include <orbis/UserService.h>
#include <string.h>

int main(void) {
    sceUserServiceInitialize(0);

    OrbisUserServiceUserId userId = 0;
    sceUserServiceGetInitialUser(&userId);

    while (1) {
        sceKernelUsleep(16666);
    }
    return 0;
}
