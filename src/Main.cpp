#include "DiscordBotLogger.h"
#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {
    (void)hInstance;
    (void)hPrevInstance;
    (void)nCmdShow;

    // El binario es GUI (-mwindows): no hay consola que ocultar.
    DiscordBotLogger logger;
    if (logger.Initialize(lpCmdLine)) {
        logger.Run();
    }

    return 0;
}