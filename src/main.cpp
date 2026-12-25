#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <orbis/CommonDialog.h>
#include <orbis/WebBrowserDialog.h>
#include <orbis/UserService.h>
#include <string.h>

int main() {
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_COMMON_DIALOG);
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_WEB_BROWSER_DIALOG);

    sceUserServiceInitialize(nullptr);
    sceCommonDialogInitialize();
    sceWebBrowserDialogInitialize();

    OrbisUserServiceUserId userId = 0;
    sceUserServiceGetInitialUser(&userId);

    OrbisWebBrowserDialogParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.userId = userId;
    param.mode = ORBIS_WEB_BROWSER_DIALOG_MODE_CUSTOM;
    param.url = "https://rave34.com/";
    param.option.ime = ORBIS_WEB_BROWSER_DIALOG_OPTION_IME_DEFAULT;
    param.option.parts = ORBIS_WEB_BROWSER_DIALOG_PARTS_NONE; // hides browser UI/address bar

    sceWebBrowserDialogOpen(&param);

    while (true) {
        OrbisCommonDialogStatus status = sceWebBrowserDialogUpdateStatus();
        if (status == ORBIS_COMMON_DIALOG_STATUS_FINISHED) {
            break;
        }
        sceKernelUsleep(16666); // ~60Hz poll
    }

    sceWebBrowserDialogTerminate();
    return 0;
}
