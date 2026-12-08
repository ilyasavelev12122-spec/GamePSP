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

// Отрисовка линии (алгоритм Брезенхэма для стен)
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

    int gameState = 0; // 0 - Диалог/Полет, 1 - Затемнение, 2 - Ангар
    int dialogLine = 0;
    int animTimer = 0;
    int fadeAlpha = 0;
    
    // 3D Переменные
    float px = 0.0f, pz = 0.0f; // Позиция игрока
    float angle = 0.0f;         // Угол поворота

    SceCtrlData pad;
    int blinkCounter = 0;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_SELECT) break;

        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000; 

        if (gameState == 0) {
            animTimer++;
            
            // --- ФОН: МОРЕ И ОСТРОВ (ЭФФЕКТ ПОЛЕТА) ---
            // Небо
            for (int y = 0; y < 150; y++) {
                unsigned int skyColor = 0xFF000000 | ((y * 2) << 16) | ((y * 3) << 8) | 255; 
                drawRect(0, y, SCREEN_WIDTH, 1, skyColor);
            }
            
            // Море (двигается)
            drawRect(0, 150, SCREEN_WIDTH, 122, 0xFF0055AA);
            int waveOffset = (animTimer / 2) % 40;
            for (int i = 0; i < SCREEN_WIDTH; i += 40) {
                drawRect(i - waveOffset, 180, 20, 2, 0xFF0077CC);
                drawRect(i - waveOffset + 20, 220, 15, 2, 0xFF0077CC);
            }

            // Остров (двигается влево, создавая ощущение полета)
            int islandX = 150 - (animTimer / 3);
            if (islandX > -200) {
                for(int i = 0; i < 100; i++) drawRect(islandX - i, 200 + i/2, 200 + i*2, 1, 0xFF00AACC);
                // Пальма
                drawRect(islandX + 30, 150, 6, 50, 0xFF221100);
                for(int i = 0; i < 40; i++) { 
                    drawRect(islandX + 33 - i/2, 150 - i/2, 4, 4, 0xFF006600); 
                    drawRect(islandX + 33 + i/2, 150 - i/2, 4, 4, 0xFF006600); 
                }
            }

            // Пейджер
            drawRect(40, 160, 400, 100, 0xFF333333); 
            drawRect(45, 165, 390, 90, 0xFF222222);  
            drawRect(55, 175, 370, 70, 0xFF0F1A0F);  
            for (int i = 55; i < 425; i += 10) drawRect(i, 175, 1, 70, 0xFF152515);
            for (int i = 175; i < 245; i += 10) drawRect(55, i, 370, 1, 0xFF152515);

            // Текст
            if (dialogLine == 0) {
                drawRect(65, 185, 80, 8, 0xFF00FF00); // Заглушка вместо текста
                drawRect(65, 200, 250, 8, 0xFF33FF33);
            } else if (dialogLine == 1) {
                drawRect(65, 185, 80, 8, 0xFF00FF00);
                drawRect(65, 200, 200, 8, 0xFF33FF33);
            } else {
                drawRect(65, 185, 90, 8, 0xFF00FF00);
                drawRect(65, 200, 150, 8, 0xFF33FF33);
                drawRect(65, 215, 120, 8, 0xFF33FF33);
            }

            blinkCounter++;
            if ((blinkCounter / 30) % 2 == 0) drawRect(380, 230, 6, 6, 0xFF00FF00);

            // Условие перехода (по X)
            if ((pad.Buttons & PSP_CTRL_CROSS) && animTimer > 60) {
                dialogLine++;
                animTimer = 0;
                sceKernelDelayThread(200000); 
                if (dialogLine > 2) gameState = 1; // Переход к затемнению
            }
        } 
        else if (gameState == 1) {
            // --- ЗАТЕМНЕНИЕ ---
            fadeAlpha += 5;
            if (fadeAlpha > 255) fadeAlpha = 255;
            
            // Рисуем черный квадрат с прозрачностью (альфа)
            unsigned int fadeColor = ((fadeAlpha & 0xFF) << 24) | 0x000000;
            // Заливаем весь экран (упрощенно, без блендинга, просто уменьшаем яркость)
            int darkness = fadeAlpha;
            if (darkness > 255) darkness = 255;
            
            // Имитация затемнения через темный прямоугольник
            for (int y = 0; y < SCREEN_HEIGHT; y++) {
                for (int x = 0; x < SCREEN_WIDTH; x++) {
                    framebuffer[y * BUF_WIDTH + x] = 0xFF000000 | (darkness << 16) | (darkness << 8) | darkness;
                }
            }

            if (fadeAlpha >= 255) {
                gameState = 2; // Переход в 3D
                px = 0; pz = 0; angle = 0;
            }
            sceKernelDelayThread(20000); // Чуть замедляем затемнение
        }
        else if (gameState == 2) {
            // --- 3D АНГАР (Прямая проекция) ---
            
            // Управление
            if (pad.Buttons & PSP_CTRL_UP || pad.Ly < 100) {
                px += sinf(angle) * 0.1f;
                pz += cosf(angle) * 0.1f;
            }
            if (pad.Buttons & PSP_CTRL_DOWN || pad.Ly > 150) {
                px -= sinf(angle) * 0.1f;
                pz -= cosf(angle) * 0.1f;
            }
            if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.05f;
            if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.05f;

            // Не выходим за пределы комнаты (10х10)
            if (px < -4) px = -4; if (px > 4) px = 4;
            if (pz < -4) pz = -4; if (pz > 4) pz = 4;

            // Рисуем пол (заливка)
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF333333);
            // Рисуем потолок
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF111111);

            // Простая проекция стен (4 стены куба)
            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;

            // Координаты 4 углов комнаты в 3D
            float corners[4][2] = {{-5, -5}, {5, -5}, {5, 5}, {-5, 5}};
            
            for (int i = 0; i < 4; i++) {
                // Берем текущий и следующий угол
                float x1 = corners[i][0], z1 = corners[i][1];
                float x2 = corners[(i+1)%4][0], z2 = corners[(i+1)%4][1];

                // Переводим в локальные координаты игрока
                float dx1 = x1 - px, dz1 = z1 - pz;
                float dx2 = x2 - px, dz2 = z2 - pz;

                // Поворот камеры
                float rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle);
                float rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                float rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle);
                float rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);

                // Проекция на экран (если стена перед нами)
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov;
                    int sy1_top = cy - (fov / rz1); // Верхняя точка
                    int sy1_bot = cy + (fov / rz1); // Нижняя точка

                    int sx2 = cx + (rx2 / rz2) * fov;
                    int sy2_top = cy - (fov / rz2);
                    int sy2_bot = cy + (fov / rz2);

                    // Рисуем стену (линии от пола до потолка)
                    drawLine(sx1, sy1_top, sx2, sy2_top, 0xFFFF0000); // Верхний край
                    drawLine(sx1, sy1_bot, sx2, sy2_bot, 0xFFFF0000); // Нижний край
                    drawLine(sx1, sy1_top, sx1, sy1_bot, 0xFFFF0000); // Левая стойка
                    drawLine(sx2, sy2_top, sx2, sy2_bot, 0xFFFF0000); // Правая стойка
                }
            }

            // Прицел
            drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, 0xFF00FF00);
            drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, 0xFF00FF00);
        }

        sceDisplaySetFrameBuf(framebuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
