#ifndef SCREEN_H
#define SCREEN_H

// Размеры игрового поля (в пикселях)
const int W = 48;
const int H = 30;

// Палитра цветов, используемая при отрисовке кадра
enum Color
{
    SKY = 0,
    CLOUD,
    GRASS_BACK,
    GRASS_FRONT,
    DIRT,
    DUCK_BODY,
    DUCK_HEAD,
    DUCK_BEAK,
    CROSSHAIR,
    FLASH
};

// Модуль экрана: кадровый буфер и вывод кадра в консоль
void clearScreen(int color);
void setPixel(int x, int y, int color);

// Размер поля на экране в логических пикселях (поле растянуто на всё окно)
void getFieldSize(int &outW, int &outH);

void renderFrame(int score, int misses);

#endif
