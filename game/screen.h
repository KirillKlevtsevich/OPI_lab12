#ifndef SCREEN_H
#define SCREEN_H

// Размеры игрового поля (в пикселях)
const int W = 48;
const int H = 30;

// Масштаб вывода: каждый пиксель поля занимает SCALE символов в ширину
const int SCALE = 2;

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
void renderFrame(int score, int misses);

#endif
