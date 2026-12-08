#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <string.h>
#include <stdio.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

unsigned int framebuffer[BUF_WIDTH * SCREEN_HEIGHT] __attribute__((aligned(16)));

// Простая функция для рисования прямоугольников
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
    SceCtrlData pad;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        // Очистка экрана (черный)
        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) {
            framebuffer[i] = 0xFF000000; 
        }

        // --- РИСУЕМ ФОН (АНГАР В СТИЛЕ COD) ---
        // Потолок (темный)
        drawRect(0, 0, SCREEN_WIDTH, 100, 0xFF111111);
        // Пол (серый)
        drawRect(0, 200, SCREEN_WIDTH, 72, 0xFF222222);
        // Стены/колонны по бокам
        drawRect(40, 0, 60, SCREEN_HEIGHT, 0xFF333333);
        drawRect(380, 0, 60, SCREEN_HEIGHT, 0xFF333333);
        // Ящики на полу
        drawRect(120, 220, 40, 30, 0xFF444444); 
        drawRect(320, 230, 50, 40, 0xFF444444); 

        if (!inPolygon) {
            // --- РЕЖИМ ДИАЛОГА ---
            // Панель для текста (полупрозрачная темная)
            drawRect(20, 180, 440, 80, 0xCC000000);
            
            // Рисуем "текст" полосками (английский)
            // В реальной игре здесь будет шрифт, но пока используем полоски для имитации
            int textY = 195;
            // Первая строка (Капитан Коэр)
            drawRect(35, textY, 200, 6, 0xFF00FF00); // Зеленая полоса (имя)
            drawRect(35, textY + 15, 380, 6, 0xFFFFFFFF); // Белая полоса (текст)
            drawRect(35, textY + 30, 250, 6, 0xFFFFFFFF); // Вторая строка
            
            // Кнопка "Далее" (Квадрат с X)
            drawRect(420, 220, 30, 30, 0xFF00FF00);
            
            // Проверка нажатия на X (Крест)
            if (pad.Buttons & PSP_CTRL_CROSS) {
                dialogLine++;
                sceKernelDelayThread(200000); // Задержка от залипания
                if (dialogLine > 2) {
                    inPolygon = true;
                }
            }
        } else {
            // --- РЕЖИМ ПОЛИГОНА (Ангар) ---
            // Прицел (зеленый крестик)
            drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, 0xFF00FF00);
            drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, 0xFF00FF00);

            // Кнопки управления
            drawRect(380, 200, 60, 40, 0x80FFFFFF); // Выстрел
            drawRect(300, 220, 60, 40, 0x80FFFFFF); // Прицел
        }

        // Вывод на экран
        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
