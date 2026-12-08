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

// Линии для стен (Брезенхэм)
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
    
    // 3D Игрок
    float px = 0.0f, pz = -5.0f; 
    float angle = 0.0f;         

    SceCtrlData pad;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_SELECT) break;

        for (int i = 0; i < BUF_WIDTH * SCREEN_HEIGHT; i++) framebuffer[i] = 0xFF000000; 

        if (gameState == 0) {
            animTimer++;
            
            // --- СТАТИЧНОЕ МОРЕ ---
            drawRect(0, 0, SCREEN_WIDTH, 150, 0xFF0077CC); // Небо
            drawRect(0, 150, SCREEN_WIDTH, 122, 0xFF004488); // Море
            
            // Пейджер
            drawRect(40, 160, 400, 100, 0xFF333333); 
            drawRect(45, 165, 390, 90, 0xFF222222);  
            drawRect(55, 175, 370, 70, 0xFF0F1A0F);  
            for (int i = 55; i < 425; i += 10) drawRect(i, 175, 1, 70, 0xFF152515);
            for (int i = 175; i < 245; i += 10) drawRect(55, i, 370, 1, 0xFF152515);

            // Текст (имитация полосками, чтобы точно был виден)
            if (dialogLine == 0) {
                drawRect(65, 185, 80, 8, 0xFF00FF00); 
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
            if (fadeAlpha >= 255) {
                gameState = 2; 
            }
            sceKernelDelayThread(20000); 
        }
        else if (gameState == 2) {
            // --- 3D КОРИДОР ---
            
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

            // Границы коридора (длиннее и уже)
            if (px < -2) px = -2; if (px > 2) px = 2;
            if (pz < -10) pz = -10; if (pz > 10) pz = 10;

            // Пол и потолок (заливка)
            drawRect(0, SCREEN_HEIGHT/2, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF444444);
            drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT/2, 0xFF222222);

            float fov = 200.0f;
            float cx = SCREEN_WIDTH / 2.0f;
            float cy = SCREEN_HEIGHT / 2.0f;

            // Рисуем стены (2 линии для каждой стены, создавая коридор)
            for (int i = -10; i <= 10; i += 5) {
                // Левая стена
                float x1 = -2, z1 = i; float x2 = -2, z2 = i+5;
                float dx1 = x1 - px, dz1 = z1 - pz; float dx2 = x2 - px, dz2 = z2 - pz;
                float rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); float rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                float rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); float rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    // Текстура: вертикальные стойки и горизонтальные балки
                    drawLine(sx1, sy1_t, sx2, sy2_t, 0xFFFFFFFF); // Верхний край (балка)
                    drawLine(sx1, sy1_b, sx2, sy2_b, 0xFFFFFFFF); // Нижний край (плинтус)
                    drawLine(sx1, sy1_t, sx1, sy1_b, 0xFF00FFFF); // Вертикальная стойка (металл)
                    // Добавим горизонтальную балку посередине
                    drawLine(sx1, (sy1_t+sy1_b)/2, sx2, (sy2_t+sy2_b)/2, 0xFF888888);
                }
                
                // Правая стена
                x1 = 2; z1 = i; x2 = 2; z2 = i+5;
                dx1 = x1 - px; dz1 = z1 - pz; dx2 = x2 - px; dz2 = z2 - pz;
                rx1 = dx1 * cosf(-angle) - dz1 * sinf(-angle); rz1 = dx1 * sinf(-angle) + dz1 * cosf(-angle);
                rx2 = dx2 * cosf(-angle) - dz2 * sinf(-angle); rz2 = dx2 * sinf(-angle) + dz2 * cosf(-angle);
                if (rz1 > 0.1f && rz2 > 0.1f) {
                    int sx1 = cx + (rx1 / rz1) * fov; int sy1_t = cy - (fov / rz1); int sy1_b = cy + (fov / rz1);
                    int sx2 = cx + (rx2 / rz2) * fov; int sy2_t = cy - (fov / rz2); int sy2_b = cy + (fov / rz2);
                    drawLine(sx1, sy1_t, sx2, sy2_t, 0xFFFFFFFF); 
                    drawLine(sx1, sy1_b, sx2, sy2_b, 0xFFFFFFFF); 
                    drawLine(sx1, sy1_t, sx1, sy1_b, 0xFF00FFFF); 
                    drawLine(sx1, (sy1_t+sy1_b)/2, sx2, (sy2_t+sy2_b)/2, 0xFF888888);
                }
            }

            // Ограждение по центру
            drawRect(SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT - 60, 200, 10, 0xFFFFFFFF);
            for(int i=0; i<5; i++) drawRect(SCREEN_WIDTH/2 - 100 + i*45, SCREEN_HEIGHT - 80, 6, 20, 0xFFAAAAAA);

            // Винтовка (справа внизу)
            drawRect(SCREEN_WIDTH - 180, SCREEN_HEIGHT - 80, 150, 15, 0xFF444444); // Ствол
            drawRect(SCREEN_WIDTH - 160, SCREEN_HEIGHT - 65, 20, 40, 0xFF333333); // Приклад
            drawRect(SCREEN_WIDTH - 100, SCREEN_HEIGHT - 85, 40, 10, 0xFF222222); // Оптика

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
