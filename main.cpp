#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <string.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

unsigned int framebuffer[BUF_WIDTH * SCREEN_HEIGHT] __attribute__((aligned(16)));

// Простая функция для рисования прямоугольников напрямую в память
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_HEIGHT && j >= 0 && j < SCREEN_WIDTH) {
                framebuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    int dialogLine = 0;
    bool inPolygon = false;

    while (1) {
        SceCtrlData pad;
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        // Очистка экрана (черный фон для диалога)
        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) {
            framebuffer[i] = 0xFF000000; 
        }

        if (!inPolygon) {
            // --- РЕЖИМ ДИАЛОГА ---
            // Рисуем нижнюю панель (темно-серый)
            drawRect(20, 180, 440, 80, 0xFF222222);
            
            // Рисуем "текст" полосками (имитация)
            int textY = 195;
            for (int i = 0; i < 3; i++) {
                drawRect(35, textY, 250 + (i * 40), 6, 0xFFFFFFFF);
                textY += 15;
            }

            // Рисуем зеленую кнопку "Далее" (квадрат 30x30)
            drawRect(420, 220, 30, 30, 0xFF00FF00);

            // Переход по кнопке Крест
            if (pad.Buttons & PSP_CTRL_CROSS) {
                dialogLine++;
                sceKernelDelayThread(200000); // Задержка от залипания
                if (dialogLine > 2) {
                    inPolygon = true;
                }
            }
        } else {
            // --- РЕЖИМ ПОЛИГОНА (Ангар) ---
            // Заливаем пол (низ экрана)
            drawRect(0, 150, SCREEN_WIDTH, 122, 0xFF444444);
            
            // Рисуем стены по бокам
            drawRect(0, 0, 80, SCREEN_HEIGHT, 0xFF333333);
            drawRect(400, 0, 80, SCREEN_HEIGHT, 0xFF333333);

            // Рисуем потолок
            drawRect(0, 0, SCREEN_WIDTH, 50, 0xFF111111);

            // Рисуем ящики
            drawRect(120, 200, 40, 30, 0xFF555555);
            drawRect(300, 210, 50, 40, 0xFF555555);

            // Рисуем прицел (зеленый крестик)
            drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, 0xFF00FF00);
            drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, 0xFF00FF00);

            // Кнопки управления (полупрозрачные белые)
            drawRect(380, 200, 60, 40, 0x80FFFFFF); // Выстрел
            drawRect(300, 220, 60, 40, 0x80FFFFFF); // Прицел
        }

        // Отправляем кадр на экран
        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
