#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspge.h>
#include <math.h>
#include <stdlib.h>

PSP_MODULE_INFO("VORKUTA_ESCAPE", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(2048);

#define SCREEN_W 480
#define SCREEN_H 272
#define PI 3.14159265f
#define SNOW_COUNT 48

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

typedef struct {
    float x, y, speed;
} Snow;

static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned short __attribute__((aligned(16))) fb0[SCREEN_W * SCREEN_H];
static unsigned short __attribute__((aligned(16))) fb1[SCREEN_W * SCREEN_H];

static Snow snow[SNOW_COUNT];
static float progress = 0.0f;
static float side = 0.0f;
static float doorOpen = 0.0f;
static float bob = 0.0f;
static int outside = 0;
static int finished = 0;

static unsigned int rgba(int r, int g, int b, int a) {
    return GU_RGBA(r, g, b, a);
}

static void quad(float x1, float y1, float x2, float y2,
                 float x3, float y3, float x4, float y4,
                 unsigned int color) {
    Vertex v[4] = {
        {color, x1, y1, 0}, {color, x2, y2, 0},
        {color, x3, y3, 0}, {color, x4, y4, 0}
    };
    sceGuDrawArray(GU_TRIANGLE_FAN,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        4, 0, v);
}

static void rect(float x, float y, float w, float h, unsigned int color) {
    quad(x, y, x + w, y, x + w, y + h, x, y + h, color);
}

static void line(float x1, float y1, float x2, float y2,
                 float thickness, unsigned int color) {
    rect(x1, y1, x2 - x1, thickness, color);
}

static void draw_scene(void) {
    unsigned int dark = rgba(18, 22, 27, 255);
    unsigned int wall = rgba(75, 79, 78, 255);
    unsigned int wall2 = rgba(48, 54, 55, 255);
    unsigned int floor = rgba(57, 57, 53, 255);
    unsigned int metal = rgba(104, 111, 110, 255);
    unsigned int red = rgba(150, 35, 30, 255);

    if (!outside) {
        rect(0, 0, 480, 272, dark);
        /* Distant end of the prison corridor */
        quad(0, 0, 480, 0, 330, 105, 150, 105, wall);
        quad(0, 0, 150, 105, 150, 215, 0, 272, wall2);
        quad(480, 0, 330, 105, 330, 215, 480, 272, wall);
        quad(0, 272, 150, 215, 330, 215, 480, 272, floor);
        rect(150, 105, 180, 110, rgba(25, 30, 32, 255));

        /* Ceiling lights */
        rect(212, 28, 56, 5, rgba(190, 185, 150, 255));
        rect(215, 31, 50, 2, rgba(235, 225, 185, 255));

        /* Cell doors on both sides */
        for (int i = 0; i < 3; i++) {
            float y = 65.0f + i * 57.0f;
            float h = 35.0f + i * 13.0f;
            rect(22, y, 44, h, rgba(30, 34, 35, 255));
            rect(414, y, 44, h, rgba(30, 34, 35, 255));
            for (int b = 0; b < 5; b++) {
                rect(28 + b * 8, y, 3, h, metal);
                rect(420 + b * 8, y, 3, h, metal);
            }
        }

        /* Exit door gradually opens near the end */
        float dw = 100.0f * (1.0f - doorOpen * 0.72f);
        rect(240 - dw * 0.5f, 105, dw, 110, rgba(22, 27, 29, 255));
        rect(237 - dw * 0.5f, 105, 4, 110, red);
        rect(240 + dw * 0.5f - 4, 105, 4, 110, red);
        rect(230, 154, 20, 4, metal);
    } else {
        /* Snowy outdoor yard */
        rect(0, 0, 480, 272, rgba(105, 132, 148, 255));
        rect(0, 0, 480, 95, rgba(125, 151, 164, 255));
        quad(0, 95, 480, 95, 480, 272, 0, 272, rgba(190, 202, 202, 255));

        /* Distant prison buildings and watch towers */
        rect(0, 76, 480, 44, rgba(53, 63, 67, 255));
        for (int i = 0; i < 8; i++) {
            rect(i * 68, 52, 38, 24, rgba(42, 52, 57, 255));
            rect(i * 68 + 5, 60, 8, 8, rgba(185, 180, 150, 255));
        }
        rect(55, 25, 7, 75, rgba(43, 48, 49, 255));
        rect(45, 25, 28, 5, rgba(43, 48, 49, 255));
        rect(410, 25, 7, 75, rgba(43, 48, 49, 255));
        rect(400, 25, 28, 5, rgba(43, 48, 49, 255));

        /* Fence */
        for (int x = 0; x < 480; x += 18) {
            rect(x, 128, 3, 46, rgba(65, 73, 75, 255));
        }
        rect(0, 128, 480, 3, rgba(65, 73, 75, 255));
        rect(0, 171, 480, 3, rgba(65, 73, 75, 255));

        /* Escape route marker */
        rect(220, 100, 40, 4, red);
        rect(238, 100, 4, 25, red);
    }

    /* Minimal first-person hands/sleeves silhouette */
    float sway = sinf(bob) * 4.0f;
    quad(0, 272, 70, 272, 130 + sway, 238, 85 + sway, 225,
         rgba(28, 34, 38, 255));
    quad(480, 272, 410, 272, 350 - sway, 238, 395 - sway, 225,
         rgba(28, 34, 38, 255));

    /* Small center reticle */
    rect(237, 134, 6, 2, rgba(235, 235, 220, 220));
    rect(239, 132, 2, 6, rgba(235, 235, 220, 220));

    /* Progress indicator */
    rect(12, 12, 112, 5, rgba(25, 28, 30, 200));
    rect(12, 12, 112.0f * (progress / 100.0f), 5, rgba(190, 45, 35, 255));
}

static void draw_snow(void) {
    unsigned int white = rgba(245, 248, 250, 230);
    for (int i = 0; i < SNOW_COUNT; i++) {
        rect(snow[i].x, snow[i].y, 2, 2, white);
    }
}

static void init_gu(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_5650, fb0, SCREEN_W);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, fb1, SCREEN_W);
    sceGuDepthBuffer((void *)(0x110000), SCREEN_W);
    sceGuOffset(2048 - (SCREEN_W / 2), 2048 - (SCREEN_H / 2));
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void render(void) {
    sceGuStart(GU_DIRECT, list);
    sceGuClearColor(rgba(10, 12, 15, 255));
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    draw_scene();
    if (outside) draw_snow();
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

int main(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    for (int i = 0; i < SNOW_COUNT; i++) {
        snow[i].x = (float)(rand() % SCREEN_W);
        snow[i].y = (float)(rand() % SCREEN_H);
        snow[i].speed = 0.5f + (float)(rand() % 20) / 10.0f;
    }

    init_gu();

    while (1) {
        SceCtrlData pad;
        sceCtrlPeekBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_START) {
            if (finished) {
                progress = 0.0f;
                side = 0.0f;
                outside = 0;
                finished = 0;
                doorOpen = 0.0f;
            }
        }

        float move = (pad.Buttons & PSP_CTRL_CROSS) ? 0.85f : 0.42f;
        if (pad.Buttons & PSP_CTRL_UP) {
            progress += move;
            bob += 0.18f;
        }
        if (pad.Buttons & PSP_CTRL_DOWN) {
            progress -= move * 0.7f;
            bob += 0.10f;
        }
        if (pad.Buttons & PSP_CTRL_LEFT) side -= 1.2f;
        if (pad.Buttons & PSP_CTRL_RIGHT) side += 1.2f;

        if (progress < 0) progress = 0;
        if (progress > 100) progress = 100;
        if (side < -30) side = -30;
        if (side > 30) side = 30;

        if (progress > 62 && !outside) doorOpen += 0.025f;
        if (doorOpen > 1.0f) doorOpen = 1.0f;
        if (progress >= 72) outside = 1;
        if (outside && progress >= 100) finished = 1;

        if (outside) {
            for (int i = 0; i < SNOW_COUNT; i++) {
                snow[i].y += snow[i].speed;
                snow[i].x += sinf((snow[i].y + i) * 0.025f) * 0.35f;
                if (snow[i].y > SCREEN_H) {
                    snow[i].y = -2;
                    snow[i].x = (float)(rand() % SCREEN_W);
                }
                if (snow[i].x < 0) snow[i].x = SCREEN_W;
                if (snow[i].x > SCREEN_W) snow[i].x = 0;
            }
        }

        render();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
