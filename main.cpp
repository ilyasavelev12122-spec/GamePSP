#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspgum.h>
#include <string.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

// Выравниваем память по 16 байт (требование PSP)
static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) framebuffer[BUF_WIDTH * SCREEN_HEIGHT];
static unsigned int __attribute__((aligned(16))) zbuffer[BUF_WIDTH * SCREEN_HEIGHT];

// Структура вершины для 2D-отрисовки
struct Vertex {
    float x, y, z;
    unsigned int color;
};

// Функция для отрисовки цветного прямоугольника
void drawRect(float x, float y, float w, float h, unsigned int color) {
    // В PSP цвет хранится в формате ABGR (Альфа, Синий, Зеленый, Красный)
    Vertex *v = (Vertex*)sceGuGetMemory(2 * sizeof(Vertex));
    v[0].x = x;     v[0].y = y;     v[0].z = 0.0f; v[0].color = color;
    v[1].x = x + w; v[1].y = y + h; v[1].z = 0.0f; v[1].color = color;
    
    // GU_SPRITES рисует прямоугольник по двум противоположным углам
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, v);
}

int main() {
    // 1. Инициализация графики
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)framebuffer, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, (void*)framebuffer, BUF_WIDTH);
    sceGuDepthBuffer((void*)zbuffer, BUF_WIDTH);
    sceGuOffset(2048 - (SCREEN_WIDTH / 2), 2048 - (SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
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

    // 2. Инициализация контроллера
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    int running = 1;
    while (running) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) running = 0;

        // 3. Начало кадра
        sceGuStart(GU_DIRECT, list);
        
        // Очистка экрана (темно-серый фон)
        sceGuClearColor(0xFF1A1A1A); // В формате ABGR: A=FF, B=1A, G=1A, R=1A
        sceGuClear(GU_COLOR_BUFFER_BIT);

        // --- РИСУЕМ АНГАР ---
        // Потолок (темный)
        drawRect(0, 0, SCREEN_WIDTH, 100, 0xFF111111);
        // Пол (светло-серый)
        drawRect(0, 200, SCREEN_WIDTH, 72, 0xFF222222);
        // Стены (колонны) по бокам
        drawRect(40, 0, 60, SCREEN_HEIGHT, 0xFF333333);
        drawRect(380, 0, 60, SCREEN_HEIGHT, 0xFF333333);

        // Лампа на потолке
        drawRect(200, 20, 80, 10, 0xFFFFFF99);

        // Ящики на полу
        drawRect(120, 220, 40, 30, 0xFF444444); // Слева
        drawRect(320, 230, 50, 40, 0xFF444444); // Справа

        // --- ПРИЦЕЛ ---
        unsigned int crosshair = 0xFF00FF00; // Зеленый
        drawRect(SCREEN_WIDTH/2 - 2, SCREEN_HEIGHT/2 - 20, 4, 40, crosshair); // Вертикаль
        drawRect(SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT/2 - 2, 40, 4, crosshair); // Горизонталь

        // --- ЭКРАННЫЕ КНОПКИ ---
        unsigned int btnColor = 0x80FFFFFF; // Полупрозрачный белый
        drawRect(380, 200, 80, 40, btnColor); // Кнопка "Выстрел"
        drawRect(280, 220, 80, 40, btnColor); // Кнопка "Прицел"

        // 4. Конец кадра
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    // 5. Завершение
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
