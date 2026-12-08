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

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    int gameState = 0; 
    int dialogLine = 0;
    int animTimer = 0;
    int fadeAlpha = 0;
    int blinkCounter = 0;
    
    // Игрок
    float px = 0.0f, pz = -8.0f; 
    float angle = 0.0f;         
    int score = 0;
    int ammo = 5;
    bool hasRifle = false;
    bool isAiming = false;

    // Винтовка на ящиках
    float rifleX = 0.0f;
    float rifleZ = 5.0f;

    SceCtrlData pad;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);

        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000; 

        if (gameState == 0) {
            // --- ДИАЛОГ (как в прошлом коде) ---
            animTimer++;
            drawRect(0, 0, SCREEN_WIDTH, 150, 0xFF0055AA); 
            drawRect(0, 150, SCREEN_WIDTH, 122, 0xFF0077CC); 
            for(int y=0; y<60; y++) for(int x=0; x<60; x++) if((x-30)*(x-30)+(y-30)*(y-30) < 900 && y + 90 < 150) drawRect(380+x, 90+y, 1, 1, 0xFF00FFFF);
            
            drawRect(40, 160, 400, 100, 0xFF333333); 
            drawRect(45, 165, 390, 90, 0xFF222222);  
            drawRect(55, 175, 370, 70, 0xFF0F1A0F);  
            for (int i = 55; i < 425; i += 10) drawRect(i, 175, 1, 70, 0xFF152515);
            for (int i = 175; i < 245; i += 10) drawRect(55, i, 370, 1, 0xFF152515);

            if (dialogLine == 0) { drawText(65, 185, "CAPTAIN COER", 0xFF00FF00); drawText(65, 200, "WELCOME TO TOKYO-2.", 0xFF33FF33); }
            else if (dialogLine == 1) { drawText(65, 185, "CAPTAIN COER", 0xFF00FF00); drawText(65, 200, "GRAB THE RIFLE.", 0xFF33FF33); }
            else { drawText(65, 185, "PRIVATE CHASE", 0xFF00FF00); drawText(65, 200, "READY TO PROCEED!", 0xFF33FF33); }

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
            for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000 | (fadeAlpha << 16) | (fadeAlpha << 8) | fadeAlpha;
            if (fadeAlpha >= 255) gameState = 2; 
            sceKernelDelayThread(20000); 
        }
        else if (gameState == 2) {
            // --- 3D АНГАР ---
            // Управление (ходьба, если винтовка не в руках)
            if (!hasRifle) {
                if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
                if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
                if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
                if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 

                // Проверка на подбор винтовки (если рядом)
                float distToRifle = sqrtf((px - rifleX)*(px - rifleX) + (pz - rifleZ)*(pz - rifleZ));
                if (distToRifle < 1.5f) {
                    drawText(SCREEN_WIDTH/2 - 40, SCREEN_HEIGHT - 30, "PRESS SQUARE TO TAKE RIFLE", 0xFFFFFF00);
                    if (pad.Buttons & PSP_CTRL_SQUARE) {
                        hasRifle = true;
                        isAiming = true;
                    }
                }
            } else {
                // Если винтовка в руках, двигаться нельзя, но можно крутить прицел
                if (pad.Lx < 100) angle -= 0.02f;
                if (pad.Lx > 150) angle += 0.02f;
            }

            // Ограничения по комнате
            if (px < -4) px = -4; if (px > 4) px = 4; // Шире
            if (pz < -10) pz = -10; if (pz > 10) pz = 10;

            // Пол и потолок
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF444444);
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF222222);

            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;

            // Стены (шире)
            for (int i = -10; i <= 10; i += 2) {
                // Левая стена
                float x1 = -4, z1 = i; float x2 = -4, z2 = i+2;
                float dx1 = x1 - px, dz1 = z1 - pz; float dx2 = x2 - px, dz2 = z2 - pz;
                float rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); float rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                float rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); float rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    drawLine(sx1, sy1_t, sx1, sy1_b, 0xFF666666);
                    drawLine(sx1, sy1_t, sx2, sy2_t, 0xFF999999);
                    drawLine(sx1, sy1_b, sx2, sy2_b, 0xFF999999);
                }
                // Правая стена
                x1 = 4; z1 = i; x2 = 4; z2 = i+2;
                dx1 = x1 - px; dz1 = z1 - pz; dx2 = x2 - px; dz2 = z2 - pz;
                rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    drawLine(sx1, sy1_t, sx1, sy1_b, 0xFF666666);
                    drawLine(sx1, sy1_t, sx2, sy2_t, 0xFF999999);
                    drawLine(sx1, sy1_b, sx2, sy2_b, 0xFF999999);
                }
            }

            // Ограждение (из ящиков)
            drawRect(SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT - 60, 300, 15, 0xFF555555); // Стол
            for (int i = 0; i < 6; i++) {
                drawRect(SCREEN_WIDTH/2 - 140 + i*50, SCREEN_HEIGHT - 45, 40, 45, 0xFF665544); // Ящики
            }

            // Если винтовка еще не подобрана, рисуем её на столе
            if (!hasRifle) {
                float rdx = rifleX - px, rdz = rifleZ - pz;
                float rrx = rdx * cosf(-angle) - rdz * sinf(-angle); float rrz = rdx * sinf(-angle) + rdz * cosf(-angle);
                if (rrz > 0.1f) {
                    int rx = cx + (rrx / rrz) * fov;
                    int ry = cy - (10.0f / rrz);
                    int rsize = (int)(30.0f / rrz);
                    if (rsize < 5) rsize = 5;
                    
                    // Винтовка на сошках (просто прямоугольники)
                    drawRect(rx - rsize, ry, rsize*2, 4, 0xFF222222); // Ствол
                    drawRect(rx + rsize/2, ry - 4, rsize/2, 8, 0xFF332211); // Приклад
                    drawRect(rx - rsize/2, ry - 6, rsize/4, 6, 0xFF444444); // Оптика
                    // Сошки
                    drawRect(rx - rsize, ry + 4, 2, 10, 0xFF888888);
                    drawRect(rx + rsize, ry + 4, 2, 10, 0xFF888888);
                }
            } else {
                // Винтовка в руках (крупная)
                drawRect(SCREEN_WIDTH - 80, SCREEN_HEIGHT - 120, 30, 100, 0xFF332211); // Приклад
                drawRect(SCREEN_WIDTH - 180, SCREEN_HEIGHT - 80, 120, 12, 0xFF222222); // Ствол
                drawRect(SCREEN_WIDTH - 130, SCREEN_HEIGHT - 68, 20, 30, 0xFF111111); // Магазин
                drawRect(SCREEN_WIDTH - 150, SCREEN_HEIGHT - 100, 60, 8, 0xFF444444); // Оптика
                drawRect(SCREEN_WIDTH - 155, SCREEN_HEIGHT - 102, 6, 12, 0xFF0000FF); // Линза
            }

            // Прицел (только если взяли винтовку)
            if (hasRifle) {
                drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, 0xFF00FF00);
                drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, 0xFF00FF00);
            }

            // Стрельба на R
            if (hasRifle && (pad.Buttons & PSP_CTRL_RTRIGGER) && ammo > 0) {
                ammo--;
                // Вспышка
                drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0xAAFFFFFF);
                sceKernelDelayThread(200000);
            }

            // HUD
            drawText(10, 10, "AMMO", 0xFFFFFFFF);
            for(int i=0; i<ammo; i++) drawRect(50 + i*10, 10, 6, 10, 0xFFFFFF00);
        }

        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
