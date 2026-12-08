#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspgum.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

// Буферы для отрисовки
static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) framebuffer[BUF_WIDTH * SCREEN_HEIGHT];
static unsigned int __attribute__((aligned(16))) zbuffer[BUF_WIDTH * SCREEN_HEIGHT];

// Структура для вершин
struct Vertex {
    float u, v;
    unsigned int color;
    float x, y, z;
};

// Простая функция для отрисовки прямоугольников (стен, пола, кнопок)
void drawRect(float x, float y, float w, float h, unsigned int color) {
    Vertex *v = (Vertex*)sceGuGetMemory(2 * sizeof(Vertex));
    v[0].x = x;     v[0].y = y;     v[0].z = 0.0f; v[0].color = color;
    v[1].x = x + w; v[1].y = y + h; v[1].z = 0.0f; v[1].color = color;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, v);
}

int main() {
    // Инициализация GU (графики PSP)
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
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_LIGHTING);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    SceCtrlData pad;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        sceGuStart(GU_DIRECT, list);
        
        // Очистка экрана (темный фон)
        sceGuClearColor(0xFF1A1A1A); // Темно-серый (бетон)
        sceGuClear(GU_COLOR_BUFFER_BIT);

        // Рисуем потолок (темнее)
        drawRect(0, 0, SCREEN_WIDTH, 100, 0xFF111111);
        // Рисуем пол (светлее)
        drawRect(0, 200, SCREEN_WIDTH, 72, 0xFF222222);
        
        // Рисуем стены (колонны) по бокам
        drawRect(50, 0, 80, SCREEN_HEIGHT, 0xFF333333);
        drawRect(350, 0, 80, SCREEN_HEIGHT, 0xFF333333);

        // Рисуем лампы на потолке
        drawRect(200, 20, 80, 10, 0xFFFFFF99); // Светлая лампа

        // Рисуем ящики на полу
        drawRect(120, 220, 40, 30, 0xFF444444); // Ящик слева
        drawRect(320, 230, 50, 40, 0xFF444444); // Ящик справа

        // Рисуем прицел (перекрестие) по центру экрана
        unsigned int crosshairColor = 0xFF00FF00; // Ярко-зеленый
        drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, crosshairColor); // Вертикаль
        drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, crosshairColor); // Горизонталь

        // Рисуем экранные кнопки
        unsigned int btnColor = 0x80FFFFFF; // Полупрозрачный белый
        drawRect(380, 200, 80, 40, btnColor); // Кнопка ВЫСТРЕЛ (справа внизу)
        drawRect(280, 220, 80, 40, btnColor); // Кнопка ПРИЦЕЛ (левее)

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
