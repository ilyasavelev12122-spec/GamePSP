#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspgum.h>
#include <string.h>
#include <math.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

// Буферы для 3D
static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) framebuffer[BUF_WIDTH * SCREEN_HEIGHT];
static unsigned int __attribute__((aligned(16))) zbuffer[BUF_WIDTH * SCREEN_HEIGHT];

// Вершина для 2D и 3D
struct Vertex {
    float u, v;
    unsigned int color;
    float x, y, z;
};

// Режимы игры
enum GameState {
    STATE_CUTSCENE,
    STATE_LOADING,
    STATE_POLYGON
};

GameState currentState = STATE_CUTSCENE;
int cutsceneLine = 0;
float transitionTimer = 0.0f;

// 2D отрисовка
void drawRect2D(float x, float y, float w, float h, unsigned int color) {
    Vertex *v = (Vertex*)sceGuGetMemory(2 * sizeof(Vertex));
    v[0].x = x;     v[0].y = y;     v[0].z = 0.0f; v[0].color = color;
    v[1].x = x + w; v[1].y = y + h; v[1].z = 0.0f; v[1].color = color;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, v);
}

// 3D отрисовка (квадрат)
void drawRect3D(float x, float y, float z, float w, float h, unsigned int color) {
    Vertex *v = (Vertex*)sceGuGetMemory(4 * sizeof(Vertex));
    
    // Треугольник 1
    v[0].x = x;     v[0].y = y;     v[0].z = z; v[0].color = color;
    v[1].x = x + w; v[1].y = y;     v[1].z = z; v[1].color = color;
    v[2].x = x;     v[2].y = y + h; v[2].z = z; v[2].color = color;
    
    // Треугольник 2
    v[3].x = x + w; v[3].y = y;     v[3].z = z; v[3].color = color;
    v[4].x = x + w; v[4].y = y + h; v[4].z = z; v[4].color = color;
    v[5].x = x;     v[5].y = y + h; v[5].z = z; v[5].color = color;

    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 6, 0, v);
}

void initGU() {
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)framebuffer, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, (void*)framebuffer, BUF_WIDTH);
    sceGuDepthBuffer((void*)zbuffer, BUF_WIDTH);
    sceGuOffset(2048 - (SCREEN_WIDTH / 2), 2048 - (SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_CULL_FACE);
    sceGuFrontFace(GU_CW);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

int main() {
    initGU();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        sceGuStart(GU_DIRECT, list);
        
        // Очистка экрана
        sceGuClearColor(0xFF1A1A1A);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        if (currentState == STATE_CUTSCENE) {
            // --- РЕЖИМ 2D ДИАЛОГА ---
            sceGuDisable(GU_DEPTH_TEST); // Выключаем 3D-глубину
            
            // Рисуем черный фон
            drawRect2D(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0xFF000000);
            
            // Рисуем нижнюю панель (как в визуальных новеллах)
            drawRect2D(20, 180, SCREEN_WIDTH - 40, 80, 0xFF222222);

            // Имитация текста (полоски вместо букв)
            float textY = 195;
            for (int i = 0; i < 3; i++) {
                drawRect2D(35, textY, 300 + (i * 20), 6, 0xFFFFFFFF);
                textY += 15;
            }

            // Кнопка "Далее"
            drawRect2D(SCREEN_WIDTH - 80, 230, 40, 20, 0xFF00FF00);

            // Переход к полигону по нажатию "Крест"
            if (pad.Buttons & PSP_CTRL_CROSS) {
                cutsceneLine++;
                sceKernelDelayThread(200000); // Задержка от залипания
                if (cutsceneLine > 2) {
                    currentState = STATE_LOADING;
                    transitionTimer = 0.0f;
                }
            }

            sceGuEnable(GU_DEPTH_TEST); // Включаем обратно
            
        } else if (currentState == STATE_LOADING) {
            // --- ЭКРАН ЗАГРУЗКИ ---
            transitionTimer += 0.016f;
            
            // Рисуем полосу загрузки
            drawRect2D(100, SCREEN_HEIGHT/2, 280, 20, 0xFF333333);
            float progress = transitionTimer / 1.5f; // 1.5 секунды загрузка
            if (progress > 1.0f) progress = 1.0f;
            drawRect2D(100, SCREEN_HEIGHT/2, 280 * progress, 20, 0xFF00FF00);

            // Переход в 3D, когда полоса заполнится
            if (transitionTimer > 1.5f) {
                currentState = STATE_POLYGON;
            }
            
        } else if (currentState == STATE_POLYGON) {
            // --- РЕЖИМ 3D ПОЛИГОНА ---
            sceGuEnable(GU_DEPTH_TEST);

            // Настройка камеры (смотрим чуть вниз)
            ScePspFVector3 eye = {0.0f, 1.5f, 0.0f};
            ScePspFVector3 center = {0.0f, 1.5f, 5.0f};
            ScePspFVector3 up = {0.0f, 1.0f, 0.0f};
            sceGumMatrixMode(GU_PROJECTION);
            sceGumLoadIdentity();
            sceGumPerspective(75.0f, 16.0f/9.0f, 0.5f, 100.0f);
            sceGumMatrixMode(GU_VIEW);
            sceGumLoadIdentity();
            sceGumLookAt(&eye, &center, &up);
            sceGumMatrixMode(GU_MODEL);
            sceGumLoadIdentity();

            // Рисуем ПОЛ (большой 3D-квадрат)
            drawRect3D(-10.0f, 0.0f, 0.0f, 20.0f, 20.0f, 0xFF444444);
            
            // Рисуем ЗАДНЮЮ СТЕНУ
            drawRect3D(-10.0f, 0.0f, 15.0f, 20.0f, 10.0f, 0xFF333333);
            
            // Рисуем ЯЩИК вдалеке
            drawRect3D(-2.0f, 0.0f, 8.0f, 4.0f, 3.0f, 0xFF555555);

            // Рисуем ПРИЦЕЛ (2D поверх 3D)
            sceGuDisable(GU_DEPTH_TEST);
            unsigned int crosshair = 0xFF00FF00;
            drawRect2D(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, crosshair);
            drawRect2D(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, crosshair);
            
            // Кнопки управления
            drawRect2D(380, 200, 80, 40, 0x80FFFFFF);
            drawRect2D(280, 220, 80, 40, 0x80FFFFFF);
        }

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
