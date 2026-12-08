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

// ---- БАЗОВЫЕ ФУНКЦИИ ----
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_HEIGHT && j >= 0 && j < SCREEN_WIDTH) {
                framebuffer[i * BUF_WIDTH + j] = color;
            }
        }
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

// ---- ОСНОВНОЙ ЦИКЛ ----
int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    int gameState = 0; 
    int dialogLine = 0;
    int animTimer = 0;
    int fadeAlpha = 0;
    int blinkCounter = 0;
    
    // Камера/Игрок
    float px = 0.0f, pz = -5.0f; 
    float angle = 0.0f; // В режиме прицела это угол камеры
    float pitch = 0.0f; // Наклон камеры (вверх/вниз)
    
    int ammo = 5;
    int score = 0;
    
    // Снайперский режим
    int zoomPhase = 0; // 0 - ходьба, 1 - опускание камеры, 2 - прицел
    float zoomProgress = 0.0f;
    
    // Мишени (в ряд вдалеке)
    float targetZ = 15.0f;
    float targetX[3] = {-2.0f, 0.0f, 2.0f};
    bool targetHit[3] = {false, false, false};

    SceCtrlData pad;
    int shootFlash = 0;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);

        // Очистка экрана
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
            // --- ГЕЙМПЛЕЙ ---
            if (shootFlash > 0) shootFlash--;

            // ЛОГИКА КАМЕРЫ
            if (zoomPhase == 0) {
                // Свободная ходьба (только если не у винтовки)
                if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
                if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
                if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
                if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 

                if (px < -3) px = -3; if (px > 3) px = 3;
                if (pz < -8) pz = -8; if (pz > 2) pz = 2;

                // Проверка на винтовку
                float distToRifle = sqrtf((px - 0)*(px - 0) + (pz - 0)*(pz - 0));
                if (distToRifle < 2.0f) {
                    drawText(SCREEN_WIDTH/2 - 60, SCREEN_HEIGHT - 30, "PRESS SQUARE TO AIM", 0xFFFFFF00);
                    if (pad.Buttons & PSP_CTRL_SQUARE) {
                        zoomPhase = 1;
                        zoomProgress = 0.0f;
                        px = 0; pz = 0; // Прилипаем
                    }
                }
            } 
            else if (zoomPhase == 1) {
                // Плавное опускание камеры
                zoomProgress += 0.02f;
                if (zoomProgress >= 1.0f) {
                    zoomProgress = 1.0f;
                    zoomPhase = 2; // Включаем прицел
                }
            }
            else if (zoomPhase == 2) {
                // В РЕЖИМЕ ПРИЦЕЛА: Двигаем камеру стиком
                if (pad.Lx < 100) angle -= 0.02f; // Влево
                if (pad.Lx > 150) angle += 0.02f; // Вправо
                if (pad.Ly < 100) pitch -= 0.02f; // Вверх
                if (pad.Ly > 150) pitch += 0.02f; // Вниз

                if (angle < -1.0f) angle = -1.0f; if (angle > 1.0f) angle = 1.0f;
                if (pitch < -0.5f) pitch = -0.5f; if (pitch > 0.5f) pitch = 0.5f;
            }

            // Рендер 3D-мира
            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;

            // Высота камеры (при опускании она уменьшается)
            float camHeight = 1.5f - (zoomProgress * 0.5f); 
            float camPitch = pitch * (zoomProgress > 0.5f ? 1.0f : 0.0f);

            // Отрисовка пола и потолка
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF333333);
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF111111);

            // Рендер стен с текстурой (сетка/кирпичи)
            for (int z = -10; z <= 20; z += 1) {
                // Левая стена
                float x1 = -4, z1 = z; 
                float dx = x1 - px, dz = z1 - pz;
                float rx = dx * cosf(-angle) - dz * sinf(-angle); 
                float rz = dx * sinf(-angle) + dz * cosf(-angle);
                
                if (rz > 0.1f && rz < 20.0f) {
                    int sx = cx + (rx / rz) * fov;
                    int sy_t = cy - (fov / rz) - (camHeight * fov / rz) + (camPitch * fov);
                    int sy_b = cy + (fov / rz) - (camHeight * fov / rz) + (camPitch * fov);
                    
                    // Цвет стены зависит от глубины (туман)
                    unsigned int wallCol = 0xFF555555;
                    if (rz > 10.0f) wallCol = 0xFF333333;
                    if (rz > 15.0f) wallCol = 0xFF111111;

                    drawRect(sx, sy_t, 2, sy_b - sy_t, wallCol);
                    
                    // Текстура (горизонтальные полосы на стене)
                    if (z % 2 == 0) {
                        drawRect(sx, sy_t + (sy_b - sy_t) / 3, 2, 2, 0xFF888888);
                        drawRect(sx, sy_t + (sy_b - sy_t) * 2 / 3, 2, 2, 0xFF888888);
                    }
                }

                // Правая стена
                x1 = 4;
                dx = x1 - px; dz = z1 - pz;
                rx = dx * cosf(-angle) - dz * sinf(-angle); 
                rz = dx * sinf(-angle) + dz * cosf(-angle);
                
                if (rz > 0.1f && rz < 20.0f) {
                    int sx = cx + (rx / rz) * fov;
                    int sy_t = cy - (fov / rz) - (camHeight * fov / rz) + (camPitch * fov);
                    int sy_b = cy + (fov / rz) - (camHeight * fov / rz) + (camPitch * fov);
                    
                    unsigned int wallCol = 0xFF555555;
                    if (rz > 10.0f) wallCol = 0xFF333333;
                    if (rz > 15.0f) wallCol = 0xFF111111;

                    drawRect(sx, sy_t, 2, sy_b - sy_t, wallCol);
                    
                    if (z % 2 == 0) {
                        drawRect(sx, sy_t + (sy_b - sy_t) / 3, 2, 2, 0xFF888888);
                        drawRect(sx, sy_t + (sy_b - sy_t) * 2 / 3, 2, 2, 0xFF888888);
                    }
                }
            }

            // Мишени
            for (int i = 0; i < 3; i++) {
                if (targetHit[i]) continue;
                float tdx = targetX[i] - px;
                float tdz = targetZ - pz;
                float trx = tdx * cosf(-angle) - tdz * sinf(-angle); 
                float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
                
                if (trz > 0.1f && trz < 20.0f) {
                    int tsx = cx + (trx / trz) * fov;
                    int tsy = cy - (fov / trz) - ((camHeight - 1.0f) * fov / trz) + (camPitch * fov);
                    int tsize = (int)(30.0f / trz); 
                    if (tsize < 2) tsize = 2;
                    
                    // Красная мишень
                    drawRect(tsx - tsize/2, tsy - tsize/2, tsize, tsize, 0xFFFF0000);
                }
            }

            // --- ВИНТОВКА И ПРИЦЕЛ ---
            if (zoomPhase == 0) {
                // Рисуем стол с винтовкой (просто по центру)
                drawRect(cx - 40, SCREEN_HEIGHT - 60, 80, 20, 0xFF332211); // Стол
                drawRect(cx - 30, SCREEN_HEIGHT - 70, 60, 10, 0xFF222222); // Винтовка
            } 
            else if (zoomPhase == 1) {
                // Опускание камеры (винтовка приближается)
                int vx = cx - 100 + (int)(100 * zoomProgress);
                int vy = SCREEN_HEIGHT - 50 + (int)(50 * zoomProgress);
                drawRect(vx, vy, 200, 100, 0xFF222222); // Винтовка
            } 
            else if (zoomPhase == 2) {
                // ПРИЦЕЛ (крестовина всегда в центре экрана)
                // Виньетка (черные края)
                drawRect(0, 0, SCREEN_WIDTH, 50, 0xFF000000);
                drawRect(0, SCREEN_HEIGHT - 50, SCREEN_WIDTH, 50, 0xFF000000);
                drawRect(0, 0, 50, SCREEN_HEIGHT, 0xFF000000);
                drawRect(SCREEN_WIDTH - 50, 0, 50, SCREEN_HEIGHT, 0xFF000000);

                // Прицельная сетка
                drawRect(cx - 1, cy - 40, 2, 80, 0xFF000000); // Вертикаль (черная)
                drawRect(cx - 40, cy - 1, 80, 2, 0xFF000000); // Горизонталь (черная)
                drawRect(cx - 2, cy - 2, 4, 4, 0xFFFF0000);   // Красная точка в центре

                // Стрельба на R
                if ((pad.Buttons & PSP_CTRL_RTRIGGER) && ammo > 0 && shootFlash == 0) {
                    ammo--;
                    shootFlash = 10; 
                    
                    // Попадание (проверяем, что в центре)
                    for (int i = 0; i < 3; i++) {
                        if (targetHit[i]) continue;
                        float tdx = targetX[i] - px;
                        float tdz = targetZ - pz;
                        float trx = tdx * cosf(-angle) - tdz * sinf(-angle); 
                        float trz = tdx * sinf(-angle) + tdz * cosf(-angle);
                        
                        if (trz > 0.1f) {
                            int tsx = cx + (trx / trz) * fov;
                            int tsy = cy - (fov / trz) - ((camHeight - 1.0f) * fov / trz) + (camPitch * fov);
                            
                            // Если мишень близко к центру (крестовине)
                            if (abs(tsx - (int)cx) < 10 && abs(tsy - (int)cy) < 10) {
                                targetHit[i] = true;
                                score++;
                            }
                        }
                    }
                }

                // Выход из прицела на CIRCLE
                if (pad.Buttons & PSP_CTRL_CIRCLE) {
                    zoomPhase = 0;
                    zoomProgress = 0.0f;
                    pitch = 0.0f;
                    px = 0; pz = -5.0f;
                    angle = 0;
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
