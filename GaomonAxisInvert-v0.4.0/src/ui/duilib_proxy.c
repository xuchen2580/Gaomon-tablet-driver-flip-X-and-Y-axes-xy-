#include <windows.h>

#include "yaxis_subclass.h"

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        return yaxis_subclass_init(instance);
    }
    if (reason == DLL_PROCESS_DETACH) {
        yaxis_subclass_shutdown();
    }
    return TRUE;
}
