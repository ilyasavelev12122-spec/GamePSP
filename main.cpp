#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspgu.h>

#include <iostream>
#include <string>

// Настройка модуля PSP
PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

int main() {
    // Инициализация консоли (экран с текстом)
    pspDebugScreenInit();
    pspDebugScreenClear();
    
    // Настройка контроллера
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    pspDebugScreenSetXY(0, 2);
    pspDebugScreenPrintf("--- SNIPER: NEW AUSTRALIA ---\n");
    pspDebugScreenPrintf("CPP TEST BUILD\n\n");
    pspDebugScreenPrintf("Press CROSS to click!\n");
    pspDebugScreenPrintf("Press START to exit.\n\n");

    int score = 0;
    SceCtrlData pad;

    while (true) {
        sceCtrlPeekBufferPositive(&pad, 1);

        // Выход по кнопке START
        if (pad.Buttons & PSP_CTRL_START) {
            break;
        }

        // Клик по кнопке Крест
        if (pad.Buttons & PSP_CTRL_CROSS) {
            score++;
            pspDebugScreenSetXY(0, 7);
            pspDebugScreenPrintf("Score: %d   ", score);
            sceKernelDelayThread(200000); // Задержка, чтобы не залипало
        }

        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
