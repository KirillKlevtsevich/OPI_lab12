#include "duck.h"
#include "screen.h"
#include <cstdlib>

void spawnDuck(Duck &duck)
{
    duck.x = 4 + std::rand() % (W - 8);
    duck.y = H - 5;
    duck.vx = 0.5f + (std::rand() % 4) * 0.1f;
    if (std::rand() % 2 == 0) duck.vx = -duck.vx;
    duck.vy = -0.35f - (std::rand() % 3) * 0.08f;
    duck.falling = false;
}

void updateDuck(Duck &duck, int &misses)
{
    duck.flapTimer++;
    duck.x += duck.vx;
    duck.y += duck.vy;

    if (!duck.falling)
    {
        if (duck.x <= 2 || duck.x >= W - 3) duck.vx = -duck.vx;
        if (std::rand() % 20 == 0) duck.vy = -0.2f - (std::rand() % 4) * 0.08f;
        if (duck.y < 0)
        {
            misses++;
            spawnDuck(duck);
        }
    }
    else
    {
        if (duck.y >= H - 4) spawnDuck(duck);
    }
}

void drawDuck(const Duck &duck)
{
    int dx = (int)duck.x;
    int dy = (int)duck.y;
    int dir = (duck.vx >= 0) ? 1 : -1;

    if (!duck.falling)
    {
        int wing = ((duck.flapTimer / 3) % 2 == 0) ? -1 : 1;
        setPixel(dx, dy, DUCK_BODY);
        setPixel(dx - dir, dy, DUCK_BODY);
        setPixel(dx, dy + wing, DUCK_BODY);
        setPixel(dx + dir, dy - 1, DUCK_HEAD);
        setPixel(dx + dir * 2, dy - 1, DUCK_BEAK);
    }
    else
    {
        setPixel(dx, dy, DUCK_BODY);
        setPixel(dx, dy - 1, DUCK_BODY);
        setPixel(dx, dy + 1, DUCK_HEAD);
    }
}

bool hitDuck(Duck &duck, int mouseX, int mouseY)
{
    if (duck.falling) return false;

    if (std::abs(mouseX - (int)duck.x) <= 3 && std::abs(mouseY - (int)duck.y) <= 2)
    {
        duck.falling = true;
        duck.vx = 0;
        duck.vy = 0.7f;
        return true;
    }
    return false;
}
