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

// Простая функция рисования прямоугольников
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_HEIGHT && j >= 0 && j < SCREEN_WIDTH) {
                framebuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Пиксельный шрифт 5x5 (только заглавные буквы и цифры)
const unsigned char font5x5[][5] = {
    {0x1F, 0x11, 0x11, 0x11, 0x1F}, // A
    {0x1F, 0x15, 0x15, 0x15, 0x0A}, // B (упрощенно)
    {0x1F, 0x10, 0x10, 0x10, 0x10}, // C
    {0x1E, 0x11, 0x11, 0x11, 0x1E}, // D
    {0x1F, 0x15, 0x15, 0x15, 0x15}, // E
    {0x1F, 0x14, 0x14, 0x14, 0x14}, // F
    {0x1F, 0x11, 0x15, 0x15, 0x1F}, // G
    {0x11, 0x11, 0x1F, 0x11, 0x11}, // H
    {0x1F, 0x04, 0x04, 0x04, 0x1F}, // I
    {0x01, 0x01, 0x01, 0x11, 0x1F}, // J
    {0x11, 0x12, 0x1C, 0x12, 0x11}, // K
    {0x10, 0x10, 0x10, 0x10, 0x1F}, // L
    {0x11, 0x1B, 0x15, 0x11, 0x11}, // M
    {0x11, 0x19, 0x15, 0x13, 0x11}, // N
    {0x1F, 0x11, 0x11, 0x11, 0x1F}, // O
    {0x1F, 0x11, 0x1F, 0x10, 0x10}, // P
    {0x1F, 0x11, 0x15, 0x12, 0x1D}, // Q
    {0x1F, 0x11, 0x1F, 0x12, 0x11}, // R
    {0x0F, 0x10, 0x0E, 0x01, 0x1E}, // S
    {0x1F, 0x04, 0x04, 0x04, 0x04}, // T
    {0x11, 0x11, 0x11, 0x11, 0x1F}, // U
    {0x11, 0x11, 0x11, 0x0A, 0x04}, // V
    {0x11, 0x11, 0x15, 0x1B, 0x11}, // W
    {0x11, 0x0A, 0x04, 0x0A, 0x11}, // X
    {0x11, 0x0A, 0x04, 0x04, 0x04}, // Y
    {0x1F, 0x02, 0x04, 0x08, 0x1F}, // Z
    {0x00, 0x00, 0x00, 0x00, 0x00}, // Space (пусто)
};

// Функция отрисовки символа (масштаб 2)
void drawChar(int x, int y, char c, unsigned int color) {
    if (c < 'A' || c > 'Z') return;
    int index = c - 'A';
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 5; col++) {
            if (font5x5[index][row] & (1 << (4 - col))) {
                drawRect(x + col * 2, y + row * 2, 2, 2, color);
            }
        }
    }
}

// Функция отрисовки строки текста
void drawText(int x, int y, const char* text, unsigned int color) {
    int startX = x;
    while (*text) {
        if (*text == ' ') {
            x += 8;
        } else {
            drawChar(x, y, *text, color);
            x += 12;
        }
        text++;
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
        // Выход по SELECT
        if (pad.Buttons & PSP_CTRL_SELECT) break;

        // Очистка экрана
        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) {
            framebuffer[i] = 0xFF000000; 
        }

        // Фон ангара
        drawRect(0, 0, SCREEN_WIDTH, 100, 0xFF111111); // Потолок
        drawRect(0, 200, SCREEN_WIDTH, 72, 0xFF222222); // Пол
        drawRect(40, 0, 60, SCREEN_HEIGHT, 0xFF333333); // Колонна
        drawRect(380, 0, 60, SCREEN_HEIGHT, 0xFF333333); // Колонна

        if (!inPolygon) {
            // Панель диалога
            drawRect(20, 180, 440, 80, 0xCC000000);
            
            // Отрисовка текста
            if (dialogLine == 0) {
                drawText(35, 190, "CAPTAIN COER:", 0xFF00FF00);
                drawText(35, 210, "WELCOME TO TOKYO-2.", 0xFFFFFFFF);
            } else if (dialogLine == 1) {
                drawText(35, 190, "CAPTAIN COER:", 0xFF00FF00);
                drawText(35, 210, "THIS IS YOUR TRAINING.", 0xFFFFFFFF);
            } else {
                drawText(35, 190, "PRIVATE CHASE:", 0xFF00FF00);
                drawText(35, 210, "READY TO PROCEED!", 0xFFFFFFFF);
            }

            // Кнопка X (Далее)
            drawRect(420, 220, 30, 30, 0xFF00FF00);
            
            // Переход по нажатию на X
            if (pad.Buttons & PSP_CTRL_CROSS) {
                dialogLine++;
                sceKernelDelayThread(200000); // Антизалипание
                if (dialogLine > 2) {
                    inPolygon = true;
                }
            }
        } else {
            // 3D Прицел
            drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, 0xFF00FF00);
            drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, 0xFF00FF00);
            
            drawText(10, 10, "TRAINING GROUND", 0xFFFFFFFF);
        }

        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
