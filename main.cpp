#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspgum.h>
#include <pspdebug.h>
#include <string.h>
#include <math.h>

PSP_MODULE_INFO("Sniper New Australia", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUF_WIDTH 512

static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) framebuffer[BUF_WIDTH * SCREEN_HEIGHT];
static unsigned int __attribute__((aligned(16))) zbuffer[BUF_WIDTH * SCREEN_HEIGHT];

struct Vertex {
    float x, y, z;
    unsigned int color;
};

void drawRect3D(float x, float y, float z, float w, float h, unsigned int color) {
    Vertex *v = (Vertex*)sceGuGetMemory(6 * sizeof(Vertex));
    v[0].x = x;     v[0].y = y;     v[0].z = z; v[0].color = color;
    v[1].x = x + w; v[1].y = y;     v[1].z = z; v[1].color = color;
    v[2].x = x;     v[2].y = y + h; v[2].z = z; v[2].color = color;
    v[3].x = x + w; v[3].y = y;     v[3].z = z; v[3].color = color;
    v[4].x = x + w; v[4].y = y + h; v[4].z = z; v[4].color = color;
    v[5].x = x;     v[5].y = y + h; v[5].z = z; v[5].color = color;
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 6, 0, v);
}

int main() {
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    
    // ПРИЕМ 1: Меняем формат на 5650 (16-бит)
    sceGuDrawBuffer(GU_PSM_5650, (void*)framebuffer, BUF_WIDTH);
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

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        sceGuStart(GU_DIRECT, list);
        
        // ПРИЕМ 2: Огромный красный фон через 2D (проверка вывода)
        sceGuDisable(GU_DEPTH_TEST);
        Vertex *v2d = (Vertex*)sceGuGetMemory(2 * sizeof(Vertex));
        v2d[0].x = 0; v2d[0].y = 0; v2d[0].z = 0; v2d[0].color = 0xFF0000FF; // Красный
        v2d[1].x = SCREEN_WIDTH; v2d[1].y = SCREEN_HEIGHT; v2d[1].z = 0; v2d[1].color = 0xFF0000FF;
        sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, v2d);
        
        // Очистка (поверх красного фона)
        // sceGuClearColor(0xFF1A1A1A);
        // sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
        sceGuEnable(GU_DEPTH_TEST);

        // --- 3D СЦЕНА ---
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

        // Пол (серый)
        drawRect3D(-10.0f, 0.0f, 0.0f, 20.0f, 20.0f, 0xFF444444);
        // Стена
        drawRect3D(-10.0f, 0.0f, 15.0f, 20.0f, 10.0f, 0xFF333333);
        // Ящики
        drawRect3D(-3.0f, 0.0f, 8.0f, 2.0f, 2.0f, 0xFF555555);
        drawRect3D(2.0f, 0.0f, 9.0f, 1.5f, 1.5f, 0xFF555555);

        // Прицел
        sceGuDisable(GU_DEPTH_TEST);
        Vertex *v = (Vertex*)sceGuGetMemory(8 * sizeof(Vertex));
        unsigned int c = 0xFF00FF00;
        v[0].x = SCREEN_WIDTH/2 - 2; v[0].y = SCREEN_HEIGHT/2 - 20; v[0].z = 0.0f; v[0].color = c;
        v[1].x = SCREEN_WIDTH/2 + 2; v[1].y = SCREEN_HEIGHT/2 - 20; v[1].z = 0.0f; v[1].color = c;
        v[2].x = SCREEN_WIDTH/2 - 2; v[2].y = SCREEN_HEIGHT/2 + 20; v[2].z = 0.0f; v[2].color = c;
        v[3].x = SCREEN_WIDTH/2 + 2; v[3].y = SCREEN_HEIGHT/2 + 20; v[3].z = 0.0f; v[3].color = c;
        v[4].x = SCREEN_WIDTH/2 - 20; v[4].y = SCREEN_HEIGHT/2 - 2; v[4].z = 0.0f; v[4].color = c;
        v[5].x = SCREEN_WIDTH/2 + 20; v[5].y = SCREEN_HEIGHT/2 - 2; v[5].z = 0.0f; v[5].color = c;
        v[6].x = SCREEN_WIDTH/2 - 20; v[6].y = SCREEN_HEIGHT/2 + 2; v[6].z = 0.0f; v[6].color = c;
        v[7].x = SCREEN_WIDTH/2 + 20; v[7].y = SCREEN_HEIGHT/2 + 2; v[7].z = 0.0f; v[7].color = c;
        sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 8, 0, v);

        // ПРИЕМ 3: Текст отладки
        pspDebugScreenSetOffset((int)framebuffer);
        pspDebugScreenSetXY(2, 2);
        pspDebugScreenPrintf("Engine is running! FPS > 50");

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
