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

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    int gameState = 0; 
    int dialogLine = 0;
    int animTimer = 0;
    int fadeAlpha = 0;
    int blinkCounter = 0;
    
    // Игрок (позиция в мире)
    float px = 0.0f, pz = -5.0f; 
    float angle = 0.0f;         
    int ammo = 5;
    int score = 0;
    
    // Состояние снайперской позиции
    bool isSniping = false;
    float aimX = 0.0f; // Смещение прицела по X
    float aimY = 0.0f; // Смещение прицела по Y

    // Мишени (координаты в мире)
    float targetX[3] = {-1.5f, 0.0f, 1.5f};
    float targetZ[3] = {8.0f, 10.0f, 12.0f};
    bool targetHit[3] = {false, false, false};

    SceCtrlData pad;
    int shootFlash = 0;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);

        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000; 

        if (gameState == 0) {
            // Диалог (оставил как было)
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
            else if (dialogLine == 1) { drawText(65, 185, "CAPTAIN COER", 0xFF00FF00); drawText(65, 200, "USE THE RIFLE ON THE CRATE.", 0xFF33FF33); }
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

            // --- 3D МИР ---
            // Если мы у винтовки — камера привязана к позиции (0, 0), иначе свободная ходьба
            if (!isSniping) {
                if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
                if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
                if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
                if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 
                if (px < -3) px = -3; if (px > 3) px = 3;
                if (pz < -8) pz = -8; if (pz > 2) pz = 2;
            } else {
                // Режим прицела: стик двигает сетку по экрану
                if (pad.Lx < 100) aimX -= 1.0f;
                if (pad.Lx > 150) aimX += 1.0f;
                if (pad.Ly < 100) aimY -= 1.0f;
                if (pad.Ly > 150) aimY += 1.0f;
                if (aimX < -150) aimX = -150; if (aimX > 150) aimX = 150;
                if (aimY < -80) aimY = -80; if (aimY > 80) aimY = 80;
            }

            // Фон (пол и потолок)
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF444444);
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF222222);

            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;

            // Рисуем стены и мишени (упрощенно)
            // Стены (просто линии)
            for (int z = -8; z <= 15; z += 4) {
                float x1 = -4, x2 = 4;
                float rz1 = z - pz; if (rz1 < 0.1f) rz1 = 0.1f;
                int sx1 = cx + ((x1-px) / rz1) * fov; 
                int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                drawRect(sx1, sy1_t, 2, sy1_b - sy1_t, 0xFF555555);
            }

            // Мишени
            for (int i = 0; i < 3; i++) {
                if (targetHit[i]) continue;
                float tdx = targetX[i] - px;
                float tdz = targetZ[i] - pz;
                float trx = tdx * cosf(-angle) - tdz * sinf(-angle); 
                float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
                
                if (trz > 0.1f) {
                    int tsx = cx + (trx / trz) * fov;
                    int tsy = cy - (10.0f / trz);
                    int tsize = (int)(20.0f / trz); 
                    if (tsize < 2) tsize = 2;
                    drawRect(tsx - tsize/2, tsy - tsize/2, tsize, tsize, 0xFFFF0000);
                }
            }

            // Стол с винтовкой (если не в прицеле)
            if (!isSniping) {
                float rdx = 0.0f - px, rdz = 0.0f - pz;
                float rrx = rdx * cosf(-angle) - rdz * sinf(-angle); 
                float rrz = rdx * sinf(-angle) + rdz * cosf(-angle);
                if (rrz > 0.1f && rrz < 3.0f) {
                    int rx = cx + (rrx / rrz) * fov;
                    int ry = cy + (fov / rrz) - 20; // На уровне пола
                    int rsize = (int)(40.0f / rrz);
                    drawRect(rx - rsize, ry - 10, rsize*2, 10, 0xFF332211); // Ящик
                    drawRect(rx - rsize, ry - 15, rsize*2, 5, 0xFF221100); // Стол
                    // Винтовка на сошках
                    drawRect(rx - rsize/2, ry - 20, rsize, 4, 0xFF222222); 
                    drawText(rx - 20, ry - 30, "PRESS SQUARE", 0xFFFFFF00);

                    if (pad.Buttons & PSP_CTRL_SQUARE) {
                        isSniping = true;
                        px = 0; pz = 0; // Прилипаем к винтовке
                    }
                }
            }

            // --- РЕЖИМ ПРИЦЕЛА ---
            if (isSniping) {
                // Картинка винтовки (вид от первого лица)
                drawRect(SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT - 60, 300, 60, 0xFF111111); // Корпус
                drawRect(SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT - 40, 200, 40, 0xFF222222); // Ствол
                drawRect(SCREEN_WIDTH/2 + 50, SCREEN_HEIGHT - 100, 80, 40, 0xFF111111); // Приклад
                drawRect(SCREEN_WIDTH/2 - 80, SCREEN_HEIGHT - 120, 160, 20, 0xFF333333); // Оптика

                // Прицельная сетка (двигается)
                int ax = SCREEN_WIDTH/2 + (int)aimX;
                int ay = SCREEN_HEIGHT/2 + (int)aimY;
                
                // Виньетка (затемнение по краям)
                drawRect(0, 0, SCREEN_WIDTH, 20, 0xFF000000);
                drawRect(0, SCREEN_HEIGHT - 20, SCREEN_WIDTH, 20, 0xFF000000);
                drawRect(0, 0, 20, SCREEN_HEIGHT, 0xFF000000);
                drawRect(SCREEN_WIDTH - 20, 0, 20, SCREEN_HEIGHT, 0xFF000000);

                // Линии прицела
                drawRect(ax - 20, ay, 40, 2, 0xFF00FF00); // Горизонталь
                drawRect(ax, ay - 20, 2, 40, 0xFF00FF00); // Вертикаль
                drawRect(ax - 2, ay - 2, 4, 4, 0xFFFF0000); // Центр

                // Стрельба на R
                if ((pad.Buttons & PSP_CTRL_RTRIGGER) && ammo > 0 && shootFlash == 0) {
                    ammo--;
                    shootFlash = 10; // Длительность вспышки
                    
                    // Проверка попадания (проверяем, где находится прицел на экране)
                    for (int i = 0; i < 3; i++) {
                        if (targetHit[i]) continue;
                        float tdx = targetX[i] - px;
                        float tdz = targetZ[i] - pz;
                        float trx = tdx * cosf(-angle) - tdz * sinf(-angle); 
                        float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
                        
                        if (trz > 0.1f) {
                            int tsx = cx + (trx / trz) * fov;
                            int tsy = cy - (10.0f / trz);
                            int tsize = (int)(20.0f / trz); 
                            
                            // Если крестовина попала в мишень
                            if (ax > tsx - tsize && ax < tsx + tsize && ay > tsy - tsize && ay < tsy + tsize) {
                                targetHit[i] = true;
                                score++;
                            }
                        }
                    }
                }
                
                if (pad.Buttons & PSP_CTRL_CIRCLE) {
                    isSniping = false; // Выход из прицела
                }
            }

            // Вспышка выстрела
            if (shootFlash > 0) {
                drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0x88FFFFFF);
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
