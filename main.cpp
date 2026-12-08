#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

unsigned int framebuffer[BUF_WIDTH * SCREEN_HEIGHT] __attribute__((aligned(16)));

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_HEIGHT && j >= 0 && j < SCREEN_WIDTH) {
                framebuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Шрифт 6x6
const unsigned char font6x6[26][6] = {
    {0x1E, 0x11, 0x1F, 0x11, 0x11, 0x00}, {0x1E, 0x11, 0x1E, 0x11, 0x1E, 0x00}, {0x0F, 0x10, 0x10, 0x10, 0x0F, 0x00},
    {0x1E, 0x11, 0x11, 0x11, 0x1E, 0x00}, {0x1F, 0x10, 0x1E, 0x10, 0x1F, 0x00}, {0x1F, 0x10, 0x1E, 0x10, 0x10, 0x00},
    {0x0F, 0x10, 0x17, 0x11, 0x0F, 0x00}, {0x11, 0x11, 0x1F, 0x11, 0x11, 0x00}, {0x1F, 0x04, 0x04, 0x04, 0x1F, 0x00},
    {0x07, 0x04, 0x04, 0x14, 0x0C, 0x00}, {0x11, 0x12, 0x1C, 0x12, 0x11, 0x00}, {0x10, 0x10, 0x10, 0x10, 0x1F, 0x00},
    {0x11, 0x1B, 0x15, 0x11, 0x11, 0x00}, {0x11, 0x19, 0x15, 0x13, 0x11, 0x00}, {0x0E, 0x11, 0x11, 0x11, 0x0E, 0x00},
    {0x1E, 0x11, 0x1E, 0x10, 0x10, 0x00}, {0x0E, 0x11, 0x15, 0x12, 0x0D, 0x00}, {0x1E, 0x11, 0x1E, 0x12, 0x11, 0x00},
    {0x0F, 0x10, 0x0E, 0x01, 0x1E, 0x00}, {0x1F, 0x04, 0x04, 0x04, 0x04, 0x00}, {0x11, 0x11, 0x11, 0x11, 0x0E, 0x00},
    {0x11, 0x11, 0x11, 0x0A, 0x04, 0x00}, {0x11, 0x11, 0x15, 0x1B, 0x11, 0x00}, {0x11, 0x0A, 0x04, 0x0A, 0x11, 0x00},
    {0x11, 0x0A, 0x04, 0x04, 0x04, 0x00}, {0x1F, 0x02, 0x04, 0x08, 0x1F, 0x00}
};

void drawChar(int x, int y, char c, unsigned int color) {
    if (c < 'A' || c > 'Z') return;
    int index = c - 'A';
    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 5; col++) {
            if (font6x6[index][row] & (1 << (4 - col))) {
                drawRect(x + col, y + row, 1, 1, color);
            }
        }
    }
}

void drawText(int x, int y, const char* text, unsigned int color) {
    while (*text) {
        if (*text == ' ') x += 4;
        else { drawChar(x, y, *text, color); x += 6; }
        text++;
    }
}

void drawLine(int x0, int y0, int x1, int y1, unsigned int color) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1; 
    int err = dx + dy, e2;
    while (1) {
        if (x0 >= 0 && x0 < SCREEN_WIDTH && y0 >= 0 && y0 < SCREEN_HEIGHT) {
            framebuffer[y0 * BUF_WIDTH + x0] = color;
        }
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

// Полигон (треугольник) для оружия
void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2, unsigned int color) {
    // Ограничивающий прямоугольник
    int minX = x0 < x1 ? (x0 < x2 ? x0 : x2) : (x1 < x2 ? x1 : x2);
    int maxX = x0 > x1 ? (x0 > x2 ? x0 : x2) : (x1 > x2 ? x1 : x2);
    int minY = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
    int maxY = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            // Барицентрические координаты
            float d1 = (x - x1) * (y0 - y1) - (x0 - x1) * (y - y1);
            float d2 = (x - x2) * (y1 - y2) - (x1 - x2) * (y - y2);
            float d3 = (x - x0) * (y2 - y0) - (x2 - x0) * (y - y0);
            bool has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
            bool has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
            if (!(has_neg && has_pos) && x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
                framebuffer[y * BUF_WIDTH + x] = color;
            }
        }
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    int gameState = 0; 
    int dialogLine = 0;
    int animTimer = 0;
    int fadeAlpha = 0;
    int blinkCounter = 0;
    
    float px = 0.0f, pz = -8.0f; 
    float angle = 0.0f;         
    int score = 0;

    SceCtrlData pad;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);

        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000; 

        if (gameState == 0) {
            animTimer++;
            
            // Закат, море и половина солнца
            drawRect(0, 0, SCREEN_WIDTH, 150, 0xFF0055AA); 
            drawRect(0, 150, SCREEN_WIDTH, 122, 0xFF0077CC); 
            for(int y=0; y<60; y++) {
                for(int x=0; x<60; x++) {
                    if((x-30)*(x-30)+(y-30)*(y-30) < 900 && y + 90 < 150) {
                        drawRect(380+x, 90+y, 1, 1, 0xFF00FFFF);
                    }
                }
            }
            
            // Пейджер
            drawRect(40, 160, 400, 100, 0xFF333333); 
            drawRect(45, 165, 390, 90, 0xFF222222);  
            drawRect(55, 175, 370, 70, 0xFF0F1A0F);  
            for (int i = 55; i < 425; i += 10) drawRect(i, 175, 1, 70, 0xFF152515);
            for (int i = 175; i < 245; i += 10) drawRect(55, i, 370, 1, 0xFF152515);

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

            blinkCounter++;
            if ((blinkCounter / 30) % 2 == 0) drawRect(380, 230, 6, 6, 0xFF00FF00);

            if ((pad.Buttons & PSP_CTRL_CROSS) && animTimer > 60) {
                dialogLine++;
                animTimer = 0;
                sceKernelDelayThread(200000); 
                if (dialogLine > 2) gameState = 1; 
            }
        } 
        else if (gameState == 1) {
            fadeAlpha += 5;
            if (fadeAlpha > 255) fadeAlpha = 255;
            for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) {
                framebuffer[i] = 0xFF000000 | (fadeAlpha << 16) | (fadeAlpha << 8) | fadeAlpha;
            }
            if (fadeAlpha >= 255) gameState = 2; 
            sceKernelDelayThread(20000); 
        }
        else if (gameState == 2) {
            // --- УПРАВЛЕНИЕ КАК В ШУТЕРАХ ---
            // Стик - ходьба (медленнее)
            if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
            if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
            // Крестовина - поворот камеры
            if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
            if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 

            if (px < -2) px = -2; if (px > 2) px = 2;
            if (pz < -10) pz = -10; if (pz > 10) pz = 10;

            // Пол и потолок
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF444444);
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF222222);

            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;

            // Стены
            for (int i = -10; i <= 10; i += 2) {
                float x1 = -2, z1 = i; float x2 = -2, z2 = i+2;
                float dx1 = x1 - px, dz1 = z1 - pz; float dx2 = x2 - px, dz2 = z2 - pz;
                float rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); float rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                float rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); float rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    drawLine(sx1, sy1_t, sx1, sy1_b, 0xFF555555);
                    drawLine(sx1, sy1_t, sx2, sy2_t, 0xFF888888);
                    drawLine(sx1, sy1_b, sx2, sy2_b, 0xFF888888);
                }
                x1 = 2; z1 = i; x2 = 2; z2 = i+2;
                dx1 = x1 - px; dz1 = z1 - pz; dx2 = x2 - px; dz2 = z2 - pz;
                rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    drawLine(sx1, sy1_t, sx1, sy1_b, 0xFF555555);
                    drawLine(sx1, sy1_t, sx2, sy2_t, 0xFF888888);
                    drawLine(sx1, sy1_b, sx2, sy2_b, 0xFF888888);
                }
            }

            // Ограда
            drawRect(SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT - 80, 200, 10, 0xFFFFFFFF);
            for(int i=0; i<5; i++) drawRect(SCREEN_WIDTH/2 - 100 + i*45, SCREEN_HEIGHT - 100, 6, 20, 0xFFAAAAAA);

            // Мишень
            float targetX = 0.0f, targetZ = 5.0f;
            float tdx = targetX - px, tdz = targetZ - pz;
            float trx = tdx * cosf(-angle) - tdz * sinf(-angle); float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
            if (trz > 0.1f) {
                int tsx = cx + (trx / trz) * fov;
                int tsy = cy - (10.0f / trz);
                int tsize = (int)(20.0f / trz); 
                if (tsize < 2) tsize = 2;
                drawRect(tsx - tsize/2, tsy - tsize/2, tsize, tsize, 0xFFFF0000);
            }

            // --- НОВАЯ ВИНТОВКА (Только видимая часть) ---
            // Приклад (справа)
            drawTriangle(SCREEN_WIDTH - 100, SCREEN_HEIGHT, SCREEN_WIDTH - 20, SCREEN_HEIGHT, SCREEN_WIDTH - 60, SCREEN_HEIGHT - 60, 0xFF222222);
            // Ствол (уходит влево-вверх)
            drawTriangle(SCREEN_WIDTH - 80, SCREEN_HEIGHT - 40, SCREEN_WIDTH - 150, SCREEN_HEIGHT - 80, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 30, 0xFF333333);
            // Оптика (сверху ствола)
            drawRect(SCREEN_WIDTH - 140, SCREEN_HEIGHT - 100, 50, 10, 0xFF222222);
            drawRect(SCREEN_WIDTH - 145, SCREEN_HEIGHT - 105, 10, 20, 0xFF111111); // Линза

            // Прицел
            drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, 0xFF00FF00);
            drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, 0xFF00FF00);
            
            if (pad.Buttons & PSP_CTRL_CROSS) {
                if (trz > 0.1f) {
                    float crossDist = abs(trx / trz) * fov;
                    if (crossDist < 10.0f) {
                        score++;
                        // Вспышка (вместо звука)
                        drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0xAAFFFFFF);
                    }
                }
                sceKernelDelayThread(200000);
            }
        }

        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
