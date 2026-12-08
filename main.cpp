#include <gccore.h>
#include <stdio.h>

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;

int main(int argc, char **argv) {
    // 1. Инициализация видео (как у настоящих игр)
    VIDEO_Init();
    
    rmode = VIDEO_GetPreferredMode(NULL);
    xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    
    VIDEO_Configure(rmode);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if(rmode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

    // 2. Заливаем экран насыщенным синим цветом
    VIDEO_ClearFrameBuffer(rmode, xfb, COLOR_BLUE);
    VIDEO_Flush();
    VIDEO_WaitVSync();

    // 3. Держим игру открытой
    while(1) {
        VIDEO_WaitVSync();
    }

    return 0;
}
