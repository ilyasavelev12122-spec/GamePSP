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

// Рисование прямоугольников
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_HEIGHT && j >= 0 && j < SCREEN_WIDTH) {
                framebuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Шрифт 8x8
const unsigned char font8x8[26][8] = {
    {0x00, 0x00, 0x3C, 0x66, 0x66, 0x7E, 0x66, 0x00}, // A
    {0x00, 0x00, 0x7C, 0x66, 0x7C, 0x66, 0x7C, 0x00}, // B
    {0x00, 0x00, 0x3C, 0x66, 0x60, 0x66, 0x3C, 0x00}, // C
    {0x00, 0x00, 0x78, 0x6C, 0x66, 0x6C, 0x78, 0x00}, // D
    {0x00, 0x00, 0x7E, 0x60, 0x7C, 0x60, 0x7E, 0x00}, // E
    {0x00, 0x00, 0x7E, 0x60, 0x7C, 0x60, 0x60, 0x00}, // F
    {0x00, 0x00, 0x3C, 0x66, 0x60, 0x6E, 0x3C, 0x00}, // G
    {0x00, 0x00, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x00}, // H
    {0x00, 0x00, 0x3C, 0x18, 0x18, 0x18, 0x3C, 0x00}, // I
    {0x00, 0x00, 0x1E, 0x0C, 0x0C, 0x6C, 0x38, 0x00}, // J
    {0x00, 0x00, 0x66, 0x6C, 0x78, 0x6C, 0x66, 0x00}, // K
    {0x00, 0x00, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00}, // L
    {0x00, 0x00, 0x63, 0x77, 0x7F, 0x6B, 0x63, 0x00}, // M
    {0x00, 0x00, 0x66, 0x76, 0x7E, 0x6E, 0x66, 0x00}, // N
    {0x00, 0x00, 0x3C, 0x66, 0x66, 0x66, 0x3C, 0x00}, // O
    {0x00, 0x00, 0x7C, 0x66, 0x7C, 0x60, 0x60, 0x00}, // P
    {0x00, 0x00, 0x3C, 0x66, 0x66, 0x6C, 0x36, 0x00}, // Q
    {0x00, 0x00, 0x7C, 0x66, 0x7C, 0x6C, 0x66, 0x00}, // R
    {0x00, 0x00, 0x3C, 0x60, 0x3C, 0x06, 0x3C, 0x00}, // S
    {0x00, 0x00, 0x7E, 0x18, 0x18, 0x18, 0x18, 0x00}, // T
    {0x00, 0x00, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00}, // U
    {0x00, 0x00, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x00}, // V
    {0x00, 0x00, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}, // W
    {0x00, 0x00, 0x66, 0x3C, 0x18, 0x3C, 0x66, 0x00}, // X
    {0x00, 0x00, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x00}, // Y
    {0x00, 0x00, 0x7E, 0x0C, 0x18, 0x30, 0x7E, 0x00}, // Z
};

void drawChar(int x, int y, char c, unsigned int color) {
    if (c < 'A' || c > 'Z') return;
    int index = c - 'A';
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (font8x8[index][row] & (1 << (7 - col))) {
                drawRect(x + col, y + row, 1, 1, color);
            }
        }
    }
}

void drawText(int x, int y, const char* text, unsigned int color) {
    while (*text) {
        if (*text == ' ') {
            x += 6;
        } else {
            drawChar(x, y, *text, color);
            x += 8;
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
    int blinkCounter = 0;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_SELECT) break;

        // Очистка экрана
        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) {
            framebuffer[i] = 0xFF000000; 
        }

        // Фон ангара (затемненный)
        drawRect(0, 0, SCREEN_WIDTH, 100, 0xFF111111); 
        drawRect(0, 200, SCREEN_WIDTH, 72, 0xFF222222); 
        drawRect(40, 0, 60, SCREEN_HEIGHT, 0xFF333333); 
        drawRect(380, 0, 60, SCREEN_HEIGHT, 0xFF333333); 

        if (!inPolygon) {
            // --- СТИЛИЗАЦИЯ ПОД ПЕЙДЖЕР / РАЦИЮ ---
            
            // Корпус устройства (темно-серый, с отступами)
            drawRect(40, 160, 400, 100, 0xFF333333); 
            // Внутренняя рамка (для объема)
            drawRect(45, 165, 390, 90, 0xFF222222);
            
            // Экран пейджера (зеленоватый/янтарный фон)
            drawRect(55, 175, 370, 70, 0xFF0F1A0F); 

            // Имитация сетки на экране (как на старых ЖК-дисплеях)
            for (int i = 55; i < 425; i += 10) {
                drawRect(i, 175, 1, 70, 0xFF152515); // Вертикальные линии
            }
            for (int i = 175; i < 245; i += 10) {
                drawRect(55, i, 370, 1, 0xFF152515); // Горизонтальные линии
            }

            // Текст диалога (Зеленоватый, как на монохромном экране)
            unsigned int textColor = 0xFF00FF00; // Ярко-зеленый
            
            if (dialogLine == 0) {
                drawText(65, 185, "CAPTAIN COER", 0xFF00FF00);
                drawText(65, 200, "WELCOME TO TOKYO-2.", 0xFF33FF33);
            } else if (dialogLine == 1) {
                drawText(65, 185, "CAPTAIN COER", 0xFF00FF00);
                drawText(65, 200, "THIS IS YOUR TRAINING.", 0xFF33FF33);
            } else {
                drawText(65, 185, "PRIVATE CHASE", 0xFF00FF00);
                drawText(65, 200, "READY TO PROCEED!", 0xFF33FF33);
            }

            // Мигающий курсор (как на пейджере)
            blinkCounter++;
            if ((blinkCounter / 30) % 2 == 0) { // Мигает примерно раз в полсекунды
                drawRect(380, 230, 6, 6, 0xFF00FF00); 
            }

            // Подсказка внизу корпуса
            drawText(60, 250, "PRESS X TO CONTINUE", 0xFF888888);

            // Переход по нажатию на X
            if (pad.Buttons & PSP_CTRL_CROSS) {
                dialogLine++;
                sceKernelDelayThread(200000); 
                if (dialogLine > 2) inPolygon = true;
            }
        } else {
            // Режим стрельбы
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
