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

// Буферы для OpenGL
static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) framebuffer[BUF_WIDTH * SCREEN_HEIGHT];
static unsigned int __attribute__((aligned(16))) zbuffer[BUF_WIDTH * SCREEN_HEIGHT];

// Текстура (клетка) - создадим её в памяти
#define TEX_SIZE 64
static unsigned int texture[TEX_SIZE * TEX_SIZE] __attribute__((aligned(16)));

struct Vertex {
    float u, v;
    unsigned int color;
    float x, y, z;
};

// Функция создания текстуры "кирпич/клетка"
void createTexture() {
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            unsigned int color = 0xFF666666; // Базовый серый
            if ((x / 8) % 2 == 0 && (y / 8) % 2 == 0) color = 0xFF888888; // Светлые квадраты
            if ((x / 8) % 2 == 1 && (y / 8) % 2 == 1) color = 0xFF444444; // Темные квадраты
            texture[y * TEX_SIZE + x] = color;
        }
    }
}

void drawTexturedRect3D(float x, float y, float z, float w, float h, unsigned int color) {
    Vertex *v = (Vertex*)sceGuGetMemory(6 * sizeof(Vertex));
    float u1 = 0.0f, v1 = 0.0f;
    float u2 = (float)w / TEX_SIZE, v2 = (float)h / TEX_SIZE;

    // Треугольник 1
    v[0] = (Vertex){u1, v1, color, x, y, z};
    v[1] = (Vertex){u2, v1, color, x+w, y, z};
    v[2] = (Vertex){u1, v2, color, x, y+h, z};
    // Треугольник 2
    v[3] = (Vertex){u2, v1, color, x+w, y, z};
    v[4] = (Vertex){u2, v2, color, x+w, y+h, z};
    v[5] = (Vertex){u1, v2, color, x, y+h, z};

    sceGuDrawArray(GU_TRIANGLES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 6, 0, v);
}

int main() {
    // --- ИНИЦИАЛИЗАЦИЯ OPENGL ---
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    
    // Ключевой момент: настраиваем буферы
    sceGuDrawBuffer(GU_PSM_8888, (void*)framebuffer, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, (void*)framebuffer, BUF_WIDTH);
    sceGuDepthBuffer((void*)zbuffer, BUF_WIDTH);
    
    sceGuOffset(2048 - (SCREEN_WIDTH / 2), 2048 - (SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    
    // Включаем 3D-функции
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    // Загружаем текстуру в видеопамять
    createTexture();
    sceGuStart(GU_DIRECT, list);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, TEX_SIZE, TEX_SIZE, TEX_SIZE, texture);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuFinish();
    sceGuSync(0, 0);

    // --- ЛОГИКА ---
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    float px = 0.0f, pz = -5.0f; 
    float angle = 0.0f;         
    int score = 0;
    int ammo = 5;
    int zoomPhase = 0; 
    float zoomProgress = 0.0f;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);

        // Управление
        if (zoomPhase == 0) {
            if (pad.Ly < 100) { px += sinf(angle) * 0.05f; pz += cosf(angle) * 0.05f; }
            if (pad.Ly > 150) { px -= sinf(angle) * 0.05f; pz -= cosf(angle) * 0.05f; }
            if (pad.Buttons & PSP_CTRL_LEFT) angle -= 0.03f; 
            if (pad.Buttons & PSP_CTRL_RIGHT) angle += 0.03f; 

            // Ограничение комнаты
            if (px < -3) px = -3; if (px > 3) px = 3;
            if (pz < -5) pz = -5; if (pz > 2) pz = 2;

            // Подбор винтовки
            float dist = sqrtf(px*px + pz*pz);
            if (dist < 1.5f && (pad.Buttons & PSP_CTRL_SQUARE)) {
                zoomPhase = 1; zoomProgress = 0.0f;
                px = 0; pz = 0;
            }
        } else if (zoomPhase == 1) {
            zoomProgress += 0.02f;
            if (zoomProgress >= 1.0f) { zoomPhase = 2; }
        } else if (zoomPhase == 2) {
            if (pad.Lx < 100) angle -= 0.01f;
            if (pad.Lx > 150) angle += 0.01f;
            if (pad.Buttons & PSP_CTRL_CIRCLE) { zoomPhase = 0; px = 0; pz = -5; angle = 0; }
        }

        // Рендер
        sceGuStart(GU_DIRECT, list);
        sceGuClearColor(0xFF222222); // Темный фон (потолок)
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        // Камера
        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(75.0f, 16.0f/9.0f, 0.5f, 100.0f);
        
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        
        // Позиция камеры (при прицеливании опускаем)
        ScePspFVector3 eye = {px, 1.5f - (zoomProgress * 0.5f), pz};
        ScePspFVector3 center = {px + sinf(angle)*10, 1.5f - (zoomProgress * 0.5f), pz + cosf(angle)*10};
        ScePspFVector3 up = {0, 1, 0};
        sceGumLookAt(&eye, &center, &up);

        sceGumMatrixMode(GU_MODEL);

        // Рисуем пол (текстурированный)
        sceGumLoadIdentity();
        sceGumTranslate(&(ScePspFVector3){-10, 0, 0});
        drawTexturedRect3D(0, 0, 0, 20, 20, 0xFFFFFFFF);

        // Рисуем стены
        sceGumLoadIdentity();
        sceGumTranslate(&(ScePspFVector3){-3, 0, 0});
        drawTexturedRect3D(0, 0, 0, 20, 3, 0xFFFFFFFF); // Левая стена

        sceGumLoadIdentity();
        sceGumTranslate(&(ScePspFVector3){3, 0, 0});
        drawTexturedRect3D(0, 0, 0, 20, 3, 0xFFFFFFFF); // Правая стена

        // Рисуем мишень (красный куб)
        sceGumLoadIdentity();
        sceGumTranslate(&(ScePspFVector3){0, 1.0f, 8.0f});
        drawTexturedRect3D(-0.5f, -0.5f, 0, 1.0f, 1.0f, 0xFFFF0000);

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
