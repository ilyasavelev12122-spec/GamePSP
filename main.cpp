#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <string.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

// Наш собственный буфер (без OpenGL)
unsigned int framebuffer[BUF_WIDTH * SCREEN_HEIGHT] __attribute__((aligned(16)));

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while (1) {
        SceCtrlData pad;
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        // Заливаем экран вручную (прямой доступ к памяти)
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            for (int x = 0; x < BUF_WIDTH; x++) {
                // Формат: 0xAABBGGRR (Альфа, Синий, Зеленый, Красный)
                unsigned int color = 0xFF0000FF; // Красный
                
                // Рисуем желтый квадрат в центре
                if (x > 200 && x < 280 && y > 100 && y < 160) {
                    color = 0xFF00FFFF; // Желтый
                }
                
                framebuffer[y * BUF_WIDTH + x] = color;
            }
        }

        // Отправляем картинку на экран
        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
