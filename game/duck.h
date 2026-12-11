#ifndef DUCK_H
#define DUCK_H

// Состояние утки
struct Duck
{
    float x, y;      // позиция
    float vx, vy;    // скорость
    bool falling;    // сбита и падает
    int flapTimer;   // таймер взмахов крыльями
};

// Модуль утки: появление, движение и отрисовка
void spawnDuck(Duck &duck);
void updateDuck(Duck &duck, int &misses);
void drawDuck(const Duck &duck);
bool hitDuck(Duck &duck, int mouseX, int mouseY);

#endif
