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

// --- ФУНКЦИЯ ДЛЯ РИСОВАНИЯ ТРАПЕЦИИ (СТЕН) ---
void drawTrapezoid(int x_top_left, int y_top_left, int x_top_right, int y_top_right,
                   int x_bot_left, int y_bot_left, int x_bot_right, int y_bot_right,
                   unsigned int color) {
    for (int y = y_top_left; y <= y_bot_left; y++) {
        if (y < 0 || y >= SCREEN_HEIGHT) continue;
        
        // Интерполяция X для текущей строки
        float t = (float)(y - y_top_left) / (y_bot_left - y_top_left);
        int x1 = x_top_left + (int)((x_bot_left - x_top_left) * t);
        int x2 = x_top_right + (int)((x_bot_right - x_top_right) * t);
        
        for (int x = x1; x <= x2; x++) {
            if (x >= 0 && x < SCREEN_WIDTH) {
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
    
    int ammo = 5;
    int score = 0;
    
    int zoomPhase = 0; 
    float zoomProgress = 0.0f;
    
    float targetZ = 15.0f;
    float targetX[3] = {-2.0f, 0.0f, 2.0f};
    bool targetHit[3] = {false, false, false};

    SceCtrlData pad;
    int shootFlash = 0;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000; 

        if (gameState == 0) {
            // --- ДИАЛОГ ---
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
            else if (dialogLine == 1) { drawText(65, 185, "CAPTAIN COER", 0xFF00FF00); drawText(65, 200, "TAKE THE RIFLE.", 0xFF33FF33); }
            else { drawText(65, 185, "PRIVATE CHASE", 0xFF00FF00); drawText(65, 200, "READY TO PROCEED!", 0xFF33FF33); }

            blinkCounter++;
            if ((blinkCounter / 30) % 2 == 0) drawRect(380, 230, 6, 6, 0xFF00FF00);

            if ((pad.Buttons & PSP_CTRL_CROSS) && animTimer > 60) {
                dialogLine++; animTimer = 0; sceKernelDelayThread(200000); 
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
            if (shootFlash > 0) shootFlash--;

            // Управление (ходьба, если не в прицеле)
            if (zoomPhase == 0) {
                if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
                if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
                if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
                if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 

                if (px < -3) px = -3; if (px > 3) px = 3;
                if (pz < -8) pz = -8; if (pz > 2) pz = 2;

                float distToRifle = sqrtf((px - 0)*(px - 0) + (pz - 0)*(pz - 0));
                if (distToRifle < 2.0f) {
                    drawText(SCREEN_WIDTH/2 - 60, SCREEN_HEIGHT - 30, "PRESS SQUARE TO AIM", 0xFFFFFF00);
                    if (pad.Buttons & PSP_CTRL_SQUARE) { zoomPhase = 1; zoomProgress = 0.0f; px = 0; pz = 0; }
                }
            } 
            else if (zoomPhase == 1) {
                zoomProgress += 0.02f;
                if (zoomProgress >= 1.0f) { zoomProgress = 1.0f; zoomPhase = 2; }
            }
            else if (zoomPhase == 2) {
                if (pad.Lx < 100) angle -= 0.02f; 
                if (pad.Lx > 150) angle += 0.02f; 
                if (angle < -1.0f) angle = -1.0f; if (angle > 1.0f) angle = 1.0f;
            }

            // --- ГРАФИКА 3D (Пол, потолок, стены) ---
            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;
            float camHeight = 1.5f;

            // Потолок (верхняя половина)
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF222222);
            // Пол (нижняя половина)
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF444444);

            // Отрисовка стен и пола через трапеции
            for (int i = -10; i <= 15; i += 1) {
                float z1 = i, z2 = i + 1;
                
                // Точки левой стены
                float x1_l = -3, x2_l = -3;
                float dx1 = x1_l - px, dz1 = z1 - pz; float dx2 = x2_l - px, dz2 = z2 - pz;
                float rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); float rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                float rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); float rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);

                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    
                    // Текстура стены (чередование цветов для имитации кирпича)
                    unsigned int wc = (i % 2 == 0) ? 0xFF555555 : 0xFF444444;
                    if (rz1 > 8) wc = 0xFF333333; // Туман
                    
                    drawTrapezoid(sx1, sy1_t, sx2, sy2_t, sx1, sy1_b, sx2, sy2_b, wc);
                }

                // Точки правой стены
                float x1_r = 3, x2_r = 3;
                dx1 = x1_r - px; dz1 = z1 - pz; dx2 = x2_r - px; dz2 = z2 - pz;
                rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);

                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    
                    unsigned int wc = (i % 2 == 0) ? 0xFF555555 : 0xFF444444;
                    if (rz1 > 8) wc = 0xFF333333;
                    
                    drawTrapezoid(sx1, sy1_t, sx2, sy2_t, sx1, sy1_b, sx2, sy2_b, wc);
                }
            }

            // Мишени
            for (int i = 0; i < 3; i++) {
                if (targetHit[i]) continue;
                float tdx = targetX[i] - px; float tdz = targetZ - pz;
                float trx = tdx * cosf(-angle) - tdz * sinf(-angle); float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
                
                if (trz > 0.1f) {
                    int tsx = cx + (trx / trz) * fov;
                    int tsy = cy - (fov / trz) + (fov / trz) * 0.2f; // Смещение вниз
                    int tsize = (int)(30.0f / trz); 
                    if (tsize < 2) tsize = 2;
                    drawRect(tsx - tsize/2, tsy - tsize/2, tsize, tsize, 0xFFFF0000);
                }
            }

            // Винтовка/Прицел
            if (zoomPhase == 0) {
                drawRect(cx - 40, SCREEN_HEIGHT - 60, 80, 20, 0xFF332211);
                drawRect(cx - 30, SCREEN_HEIGHT - 70, 60, 10, 0xFF222222);
            } 
            else if (zoomPhase == 1) {
                int vx = cx - 100 + (int)(100 * zoomProgress);
                int vy = SCREEN_HEIGHT - 50 + (int)(50 * zoomProgress);
                drawRect(vx, vy, 200, 100, 0xFF222222);
            } 
            else if (zoomPhase == 2) {
                // Виньетка
                drawRect(0, 0, SCREEN_WIDTH, 30, 0xFF000000);
                drawRect(0, SCREEN_HEIGHT - 30, SCREEN_WIDTH, 30, 0xFF000000);
                drawRect(0, 0, 30, SCREEN_HEIGHT, 0xFF000000);
                drawRect(SCREEN_WIDTH - 30, 0, 30, SCREEN_HEIGHT, 0xFF000000);

                // Крестовина
                drawRect(cx - 1, cy - 40, 2, 80, 0xFF000000);
                drawRect(cx - 40, cy - 1, 80, 2, 0xFF000000);
                drawRect(cx - 2, cy - 2, 4, 4, 0xFFFF0000);

                if ((pad.Buttons & PSP_CTRL_RTRIGGER) && ammo > 0 && shootFlash == 0) {
                    ammo--; shootFlash = 10; 
                    for (int i = 0; i < 3; i++) {
                        if (targetHit[i]) continue;
                        float tdx = targetX[i] - px; float tdz = targetZ - pz;
                        float trx = tdx * cosf(-angle) - tdz * sinf(-angle); float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
                        if (trz > 0.1f) {
                            int tsx = cx + (trx / trz) * fov;
                            int tsy = cy - (fov / trz) + (fov / trz) * 0.2f;
                            if (abs(tsx - (int)cx) < 10 && abs(tsy - (int)cy) < 10) { targetHit[i] = true; score++; }
                        }
                    }
                }
                if (pad.Buttons & PSP_CTRL_CIRCLE) { zoomPhase = 0; zoomProgress = 0.0f; px = 0; pz = -5.0f; angle = 0; }
            }

            if (shootFlash > 0) drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0x88FFFFFF);

            drawText(10, 10, "AMMO", 0xFFFFFFFF);
            for(int i=0; i<ammo; i++) drawRect(50 + i*10, 10, 6, 10, 0xFFFFFF00);
        }

        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
