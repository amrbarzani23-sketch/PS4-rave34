#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <orbis/CommonDialog.h>
#include <orbis/WebBrowserDialog.h>
#include <orbis/UserService.h>
#include <string.h>

int main(void) {
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_COMMON_DIALOG);
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_WEB_BROWSER_DIALOG);

    sceUserServiceInitialize(0);
    sceCommonDialogInitialize();
    sceWebBrowserDialogInitialize();

    OrbisUserServiceUserId userId = 0;
    sceUserServiceGetInitialUser(&userId);

    OrbisWebBrowserDialogParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.userId = userId;
    param.url = "https://rave34.com/";

    sceWebBrowserDialogOpen(&param);

    while (1) {
        sceWebBrowserDialogUpdateStatus();
        sceKernelUsleep(16666);
    }

    sceWebBrowserDialogTerminate();
    return 0;
}
