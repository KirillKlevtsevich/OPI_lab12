#include "screen.h"
#include "console.h"
#include <cstdio>
#include <vector>

static int screenBuf[H][W];

// Динамический буфер для всего кадра целиком (размер зависит от масштаба)
static std::vector<char> outStorage;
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

    if (isBg) outPos += std::sprintf(outStorage.data() + outPos, "\033[48;2;%d;%d;%dm", r, g, b);
    else      outPos += std::sprintf(outStorage.data() + outPos, "\033[38;2;%d;%d;%dm", r, g, b);
}

// Поле растягивается на всё окно консоли, кроме двух нижних строк
// (строка счёта и строка подсказки). Каждая текстовая строка вмещает
// 2 логических пикселя по вертикали.
void getFieldSize(int &outW, int &outH)
{
    int cols = getConsoleCols();
    int rows = getConsoleRows();

    outW = cols > 0 ? cols : W;
    int textRows = rows - 2;
    if (textRows < 1) textRows = 1;
    outH = textRows * 2;
}

// Собираем весь кадр в один массив outStorage и выводим его ОДНИМ вызовом.
// Поле растягивается на весь экран: каждый символ кадра берётся из
// ближайшего пикселя поля (масштабирование методом ближайшего соседа).
void renderFrame(int score, int misses)
{
    int outW, outH;
    getFieldSize(outW, outH);
    int textRows = outH / 2;

    // Запас: на каждую ячейку максимум два цветовых кода и сам символ
    size_t need = (size_t)outW * textRows * 48 + 512;
    if (outStorage.size() < need) outStorage.resize(need);

    outPos = 0;
    outPos += std::sprintf(outStorage.data() + outPos, "\033[H");

    for (int oy = 0; oy < outH; oy += 2)
    {
        int srcTop = oy * H / outH;
        int srcBot = (oy + 1) * H / outH;
        if (srcTop >= H) srcTop = H - 1;
        if (srcBot >= H) srcBot = H - 1;

        int lastTop = -1;
        int lastBot = -1;
        for (int ox = 0; ox < outW; ox++)
        {
            int srcX = ox * W / outW;
            int top = screenBuf[srcTop][srcX];
            int bot = screenBuf[srcBot][srcX];

            // Меняем цвет только если он отличается от предыдущего пикселя
            if (top != lastTop)
            {
                addColorToBuf(top, true);
                lastTop = top;
            }
            if (bot != lastBot)
            {
                addColorToBuf(bot, false);
                lastBot = bot;
            }
            outPos += std::sprintf(outStorage.data() + outPos, "\xe2\x96\x84"); // ▄
        }
        outPos += std::sprintf(outStorage.data() + outPos, "\033[0m\n");
    }

    outPos += std::sprintf(outStorage.data() + outPos, "\033[0mСБИТО: %d | УЛЕТЕЛО: %d\n", score, misses);
    outPos += std::sprintf(outStorage.data() + outPos, "[Мышь] - Прицел | [ЛКМ] - Выстрел | [ПКМ / Q] - Выход");

    std::fwrite(outStorage.data(), 1, outPos, stdout);
    std::fflush(stdout);
}
