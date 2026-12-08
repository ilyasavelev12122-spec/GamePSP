#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspgum.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) framebuffer[BUF_WIDTH * SCREEN_HEIGHT];
static unsigned int __attribute__((aligned(16))) zbuffer[BUF_WIDTH * SCREEN_HEIGHT];

#define TEX_SIZE 64
static unsigned int texFloor[TEX_SIZE * TEX_SIZE] __attribute__((aligned(16)));
static unsigned int texWall[TEX_SIZE * TEX_SIZE] __attribute__((aligned(16)));

struct Vertex {
    float u, v;
    unsigned int color;
    float x, y, z;
};

// Генерация текстуры пола (бетон)
void createFloorTexture() {
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            unsigned int color = 0xFF444444;
            if ((x / 8) % 2 == 0 && (y / 8) % 2 == 0) color = 0xFF555555;
            if ((x / 8) % 2 == 1 && (y / 8) % 2 == 1) color = 0xFF333333;
            texFloor[y * TEX_SIZE + x] = color;
        }
    }
}

// Генерация текстуры стен (кирпич)
void createWallTexture() {
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            unsigned int color = 0xFF662222; 
            if (y % 16 < 2) color = 0xFF222222; 
            if ((x / 16) % 2 == 0 && y % 32 < 16) color = 0xFF773333;
            texWall[y * TEX_SIZE + x] = color;
        }
    }
}

// Универсальная функция рисования квада
void drawQuad(float w, float h, unsigned int color) {
    Vertex *v = (Vertex*)sceGuGetMemory(6 * sizeof(Vertex));
    float u2 = w / 2.0f; // Тайлинг текстуры
    float v2 = h / 2.0f;

    v[0] = (Vertex){0.0f, 0.0f, color, 0, 0, 0};
    v[1] = (Vertex){u2, 0.0f, color, w, 0, 0};
    v[2] = (Vertex){0.0f, v2, color, 0, h, 0};
    v[3] = (Vertex){u2, 0.0f, color, w, 0, 0};
    v[4] = (Vertex){u2, v2, color, w, h, 0};
    v[5] = (Vertex){0.0f, v2, color, 0, h, 0};

    sceGuDrawArray(GU_TRIANGLES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 6, 0, v);
}

// Рисование 2D-прицела
void drawCrosshair() {
    Vertex *v = (Vertex*)sceGuGetMemory(12 * sizeof(Vertex));
    float cx = SCREEN_WIDTH / 2.0f;
    float cy = SCREEN_HEIGHT / 2.0f;
    unsigned int c = 0xFFFFFFFF; // Белый

    // Горизонтальная линия
    v[0] = (Vertex){0, 0, c, cx - 10, cy - 1, 0};
    v[1] = (Vertex){0, 0, c, cx + 10, cy - 1, 0};
    v[2] = (Vertex){0, 0, c, cx - 10, cy + 1, 0};
    v[3] = (Vertex){0, 0, c, cx + 10, cy - 1, 0};
    v[4] = (Vertex){0, 0, c, cx + 10, cy + 1, 0};
    v[5] = (Vertex){0, 0, c, cx - 10, cy + 1, 0};

    // Вертикальная линия
    v[6] = (Vertex){0, 0, c, cx - 1, cy - 10, 0};
    v[7] = (Vertex){0, 0, c, cx + 1, cy - 10, 0};
    v[8] = (Vertex){0, 0, c, cx - 1, cy + 10, 0};
    v[9] = (Vertex){0, 0, c, cx + 1, cy - 10, 0};
    v[10] = (Vertex){0, 0, c, cx + 1, cy + 10, 0};
    v[11] = (Vertex){0, 0, c, cx - 1, cy + 10, 0};

    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 12, 0, v);
}

int main() {
    // 1. Инициализация GU
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    
    sceGuDrawBuffer(GU_PSM_8888, framebuffer, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, framebuffer, BUF_WIDTH);
    sceGuDepthBuffer(zbuffer, BUF_WIDTH);
    
    sceGuOffset(2048 - (SCREEN_WIDTH / 2), 2048 - (SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    // 2. Генерация текстур
    createFloorTexture();
    createWallTexture();

    // 3. Настройка контроллера
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    // Переменные состояния
    float px = 0.0f, pz = -5.0f; 
    float angle = 0.0f;         
    int zoomPhase = 0; 
    float zoomProgress = 0.0f;
    int targetHit = 0; // Флаг попадания

    // 4. Главный цикл
    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);

        // Логика движения
        if (zoomPhase == 0) {
            if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
            if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
            if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
            if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 

            if (px < -2.5f) px = -2.5f;
            if (px > 2.5f) px = 2.5f;
            if (pz < -8.0f) pz = -8.0f;
            if (pz > 6.0f) pz = 6.0f;

            if (pad.Buttons & PSP_CTRL_SQUARE) {
                zoomPhase = 1; zoomProgress = 0.0f;
            }
        } else if (zoomPhase == 1) {
            zoomProgress += 0.02f;
            if (zoomProgress >= 1.0f) { zoomPhase = 2; }
        } else if (zoomPhase == 2) {
            // В режиме прицеливания
            if (pad.Lx < 100) angle -= 0.01f;
            if (pad.Lx > 150) angle += 0.01f;
            
            // Стрельба
            if ((pad.Buttons & PSP_CTRL_CROSS) && !targetHit) {
                // Проверяем, смотрим ли мы на мишень (грубая проверка)
                // Мишень на (0, 1.5, 8). Камера смотрит по sin/cos
                float dx = 0 - px;
                float dz = 8 - pz;
                float targetAngle = atan2f(dx, dz);
                float angleDiff = fabsf(angle - targetAngle);
                
                // Если угол близок к цели (в пределах 0.2 радиан)
                if (angleDiff < 0.2f) {
                    targetHit = 1;
                }
            }

            if (pad.Buttons & PSP_CTRL_CIRCLE) { 
                zoomPhase = 0; zoomProgress = 0.0f; 
                targetHit = 0; // Сброс мишени
            }
        }

        // --- Рендер ---
        sceGuStart(GU_DIRECT, list);
        sceGuClearColor(0xFF1A1A2E); 
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        // 3D Проекция
        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(75.0f, 16.0f/9.0f, 0.5f, 100.0f);
        
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        
        ScePspFVector3 eye = {px, 1.5f - (zoomProgress * 0.5f), pz};
        ScePspFVector3 center = {px + sinf(angle)*10, 1.5f - (zoomProgress * 0.5f), pz + cosf(angle)*10};
        ScePspFVector3 up = {0, 1, 0};
        sceGumLookAt(&eye, &center, &up);

        sceGumMatrixMode(GU_MODEL);

        // 1. ПОЛ
        sceGuTexImage(0, TEX_SIZE, TEX_SIZE, TEX_SIZE, texFloor);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
        sceGuTexFilter(GU_NEAREST, GU_NEAREST);
        sceGumLoadIdentity();
        ScePspFVector3 posFloor = {0, 0, 0};
        sceGumTranslate(&posFloor);
        sceGumRotateX(-90.0f);
        drawQuad(20, 20, 0xFFFFFFFF);

        // 2. ЛЕВАЯ СТЕНА
        sceGuTexImage(0, TEX_SIZE, TEX_SIZE, TEX_SIZE, texWall);
        sceGumLoadIdentity();
        ScePspFVector3 posLeft = {-3, 0, 0};
        sceGumTranslate(&posLeft);
        sceGumRotateY(90.0f);
        drawQuad(20, 3, 0xFFAAAAAA);

        // 3. ПРАВАЯ СТЕНА
        sceGumLoadIdentity();
        ScePspFVector3 posRight = {3, 0, 0};
        sceGumTranslate(&posRight);
        sceGumRotateY(-90.0f);
        drawQuad(20, 3, 0xFFAAAAAA);

        // 4. МИШЕНЬ
        sceGumLoadIdentity();
        ScePspFVector3 posTarget = {0, 1.5f, 8.0f};
        sceGumTranslate(&posTarget);
        // Если попали - рисуем синим, иначе красным
        unsigned int targetColor = targetHit ? 0xFF0000FF : 0xFFFF0000; 
        drawQuad(1.0f, 1.0f, targetColor);

        // --- 2D HUD (Прицел) ---
        sceGuDisable(GU_DEPTH_TEST);
        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumOrtho(0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, -1, 1);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();
        sceGuDisable(GU_TEXTURE_2D); // Отключаем текстуру для прицела
        drawCrosshair();
        sceGuEnable(GU_TEXTURE_2D);
        sceGuEnable(GU_DEPTH_TEST);

        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
