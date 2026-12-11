#include "screen.h"
#include <cstdio>

static int screenBuf[H][W];

// Большой текстовый буфер для всего кадра целиком
static char outBuf[65536];
static int outPos = 0;

void clearScreen(int color)
{
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            screenBuf[y][x] = color;
}

void setPixel(int x, int y, int color)
{
    if (x >= 0 && x < W && y >= 0 && y < H)
    {
        screenBuf[y][x] = color;
    }
}

// Записываем код цвета не в консоль, а в наш массив outBuf
static void addColorToBuf(int color, bool isBg)
{
    int r = 0, g = 0, b = 0;
    switch (color)
    {
        case SKY:         r = 60;  g = 188; b = 252; break;
        case CLOUD:       r = 252; g = 252; b = 252; break;
        case GRASS_BACK:  r = 0;   g = 148; b = 0;   break;
        case GRASS_FRONT: r = 128; g = 208; b = 16;  break;
        case DIRT:        r = 172; g = 124; b = 0;   break;
        case DUCK_BODY:   r = 168; g = 16;  b = 0;   break;
        case DUCK_HEAD:   r = 0;   g = 168; b = 68;  break;
        case DUCK_BEAK:   r = 252; g = 152; b = 56;  break;
        case CROSSHAIR:   r = 255; g = 40;  b = 40;  break;
        case FLASH:       r = 255; g = 255; b = 255; break;
    }

    if (isBg) outPos += std::sprintf(outBuf + outPos, "\033[48;2;%d;%d;%dm", r, g, b);
    else      outPos += std::sprintf(outBuf + outPos, "\033[38;2;%d;%d;%dm", r, g, b);
}

// Собираем весь кадр в один массив outBuf и выводим его ОДНИМ вызовом.
// Каждый пиксель поля рисуется блоком "\xe2\x96\x88" (█) шириной SCALE символов,
// поэтому изображение на экране увеличено в SCALE раз по обеим осям.
void renderFrame(int score, int misses)
{
    outPos = 0;
    outPos += std::sprintf(outBuf + outPos, "\033[H");

    for (int y = 0; y < H; y++)
    {
        int last = -1;
        for (int x = 0; x < W; x++)
        {
            int color = screenBuf[y][x];

            // Меняем цвет только если он отличается от предыдущего пикселя
            if (color != last)
            {
                addColorToBuf(color, false);
                last = color;
            }
            for (int s = 0; s < SCALE; s++)
            {
                outPos += std::sprintf(outBuf + outPos, "\xe2\x96\x88"); // █
            }
        }
        outPos += std::sprintf(outBuf + outPos, "\033[0m\n");
    }

    outPos += std::sprintf(outBuf + outPos, "\033[0mСБИТО: %d | УЛЕТЕЛО: %d\n", score, misses);
    outPos += std::sprintf(outBuf + outPos, "[Мышь] - Прицел | [ЛКМ] - Выстрел | [ПКМ / Q] - Выход");

    std::fwrite(outBuf, 1, outPos, stdout);
    std::fflush(stdout);
}
