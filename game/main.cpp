#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
HANDLE hIn, hOut;
DWORD origIn, origOut;
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
termios origTerm;
#endif

using namespace std;

const int W = 48;
const int H = 30;

const int SKY = 0;
const int CLOUD = 1;
const int GRASS_BACK = 2;
const int GRASS_FRONT = 3;
const int DIRT = 4;
const int DUCK_BODY = 5;
const int DUCK_HEAD = 6;
const int DUCK_BEAK = 7;
const int CROSSHAIR = 8;
const int FLASH = 9;

int screenBuf[H][W];
int grassBack[W];
int grassFront[W];

// Большой текстовый буфер для всего кадра целиком
char outBuf[65536];
int outPos = 0;

float duckX, duckY;
float duckVX, duckVY;
bool duckFalling = false;
int flapTimer = 0;

int mouseX = W / 2;
int mouseY = H / 2;
bool leftClick = false;
bool gameOver = false;
int score = 0;
int misses = 0;
int flashFrames = 0;

void initConsole()
{
#ifdef _WIN32
    hIn = GetStdHandle(STD_INPUT_HANDLE);
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    GetConsoleMode(hIn, &origIn);
    GetConsoleMode(hOut, &origOut);
    SetConsoleMode(hOut, origOut | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleMode(hIn, (origIn | ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    SetConsoleOutputCP(CP_UTF8);
    printf("\033[?25l\033[2J");
#else
    tcgetattr(STDIN_FILENO, &origTerm);
    termios raw = origTerm;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);
    printf("\033[?1003h\033[?1006h\033[?25l\033[2J");
    fflush(stdout);
#endif
}

void closeConsole()
{
#ifdef _WIN32
    printf("\033[?25h\033[0m\n");
    SetConsoleMode(hIn, origIn);
    SetConsoleMode(hOut, origOut);
#else
    printf("\033[?1003l\033[?1006l\033[?25h\033[0m\n");
    tcsetattr(STDIN_FILENO, TCSANOW, &origTerm);
#endif
}

void waitMs(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

void readMouse()
{
    leftClick = false;
#ifdef _WIN32
    DWORD events = 0;
    GetNumberOfConsoleInputEvents(hIn, &events);
    if (events == 0) return;

    INPUT_RECORD rec[64];
    DWORD readCount = 0;
    if (events > 64) events = 64;
    ReadConsoleInput(hIn, rec, events, &readCount);

    for (DWORD i = 0; i < readCount; i++)
    {
        if (rec[i].EventType == KEY_EVENT && rec[i].Event.KeyEvent.bKeyDown)
        {
            char c = rec[i].Event.KeyEvent.uChar.AsciiChar;
            if (c == 'q' || c == 'Q') gameOver = true;
        }
        if (rec[i].EventType == MOUSE_EVENT)
        {
            mouseX = rec[i].Event.MouseEvent.dwMousePosition.X;
            mouseY = rec[i].Event.MouseEvent.dwMousePosition.Y * 2;
            if (mouseX < 0) mouseX = 0;
            if (mouseX >= W) mouseX = W - 1;
            if (mouseY < 0) mouseY = 0;
            if (mouseY >= H) mouseY = H - 1;

            DWORD btn = rec[i].Event.MouseEvent.dwButtonState;
            DWORD flags = rec[i].Event.MouseEvent.dwEventFlags;
            if (flags == 0 && (btn & FROM_LEFT_1ST_BUTTON_PRESSED)) leftClick = true;
            if (flags == 0 && (btn & RIGHTMOST_BUTTON_PRESSED)) gameOver = true;
        }
    }
#else
    char buf[256];
    int n = read(STDIN_FILENO, buf, 255);
    if (n <= 0) return;
    buf[n] = '\0';

    for (int i = 0; i < n; i++)
    {
        if (buf[i] == 'q' || buf[i] == 'Q') gameOver = true;
        if (buf[i] == '\033' && buf[i + 1] == '[' && buf[i + 2] == '<')
        {
            int btn, x, y, len;
            char type;
            if (sscanf(&buf[i + 3], "%d;%d;%d%c%n", &btn, &x, &y, &type, &len) == 4)
            {
                mouseX = x - 1;
                mouseY = (y - 1) * 2;
                if (mouseX < 0) mouseX = 0;
                if (mouseX >= W) mouseX = W - 1;
                if (mouseY < 0) mouseY = 0;
                if (mouseY >= H) mouseY = H - 1;

                if (btn == 0 && type == 'M') leftClick = true;
                if (btn == 2 && type == 'M') gameOver = true;
                i += 2 + len;
            }
        }
    }
#endif
}

void setPixel(int x, int y, int color)
{
    if (x >= 0 && x < W && y >= 0 && y < H)
    {
        screenBuf[y][x] = color;
    }
}

void makeGrass()
{
    int h1 = 10;
    int h2 = 7;
    for (int x = 0; x < W; x++)
    {
        h1 += (rand() % 3) - 1;
        if (h1 < 8) h1 = 8;
        if (h1 > 13) h1 = 13;
        grassBack[x] = h1;

        h2 += (rand() % 3) - 1;
        if (h2 < 5) h2 = 5;
        if (h2 > 9) h2 = 9;
        grassFront[x] = h2;
    }
}

void spawnDuck()
{
    duckX = 4 + rand() % (W - 8);
    duckY = H - 5;
    duckVX = 0.5f + (rand() % 4) * 0.1f;
    if (rand() % 2 == 0) duckVX = -duckVX;
    duckVY = -0.35f - (rand() % 3) * 0.08f;
    duckFalling = false;
}

// Записываем код цвета не в консоль, а в наш массив outBuf
void addColorToBuf(int color, bool isBg)
{
    int r = 0, g = 0, b = 0;
    if (color == SKY)
    {
        r = 60;
        g = 188;
        b = 252;
    }
    if (color == CLOUD)
    {
        r = 252;
        g = 252;
        b = 252;
    }
    if (color == GRASS_BACK)
    {
        r = 0;
        g = 148;
        b = 0;
    }
    if (color == GRASS_FRONT)
    {
        r = 128;
        g = 208;
        b = 16;
    }
    if (color == DIRT)
    {
        r = 172;
        g = 124;
        b = 0;
    }
    if (color == DUCK_BODY)
    {
        r = 168;
        g = 16;
        b = 0;
    }
    if (color == DUCK_HEAD)
    {
        r = 0;
        g = 168;
        b = 68;
    }
    if (color == DUCK_BEAK)
    {
        r = 252;
        g = 152;
        b = 56;
    }
    if (color == CROSSHAIR)
    {
        r = 255;
        g = 40;
        b = 40;
    }
    if (color == FLASH)
    {
        r = 255;
        g = 255;
        b = 255;
    }

    if (isBg) outPos += sprintf(outBuf + outPos, "\033[48;2;%d;%d;%dm", r, g, b);
    else      outPos += sprintf(outBuf + outPos, "\033[38;2;%d;%d;%dm", r, g, b);
}

int main()
{
    srand(time(0));
    initConsole();
    makeGrass();
    spawnDuck();

    while (!gameOver)
    {
        // 1. Обработка мыши
        readMouse();
        if (leftClick)
        {
            flashFrames = 1;
            if (!duckFalling)
            {
                if (abs(mouseX - (int)duckX) <= 3 && abs(mouseY - (int)duckY) <= 2)
                {
                    duckFalling = true;
                    duckVX = 0;
                    duckVY = 0.7f;
                    score++;
                }
            }
        }

        // 2. Движение утки
        flapTimer++;
        duckX += duckVX;
        duckY += duckVY;

        if (!duckFalling)
        {
            if (duckX <= 2 || duckX >= W - 3) duckVX = -duckVX;
            if (rand() % 20 == 0) duckVY = -0.2f - (rand() % 4) * 0.08f;
            if (duckY < 0)
            {
                misses++;
                spawnDuck();
            }
        }
        else
        {
            if (duckY >= H - 4) spawnDuck();
        }

        // 3. Рисуем в массив screenBuf
        if (flashFrames > 0)
        {
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    screenBuf[y][x] = FLASH;
            flashFrames--;
        }
        else
        {
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    screenBuf[y][x] = SKY;

            for (int x = 7; x <= 13; x++) setPixel(x, 4, CLOUD);
            for (int x = 8; x <= 12; x++) setPixel(x, 3, CLOUD);
            for (int x = 32; x <= 39; x++) setPixel(x, 6, CLOUD);
            for (int x = 34; x <= 37; x++) setPixel(x, 5, CLOUD);

            for (int x = 0; x < W; x++)
            {
                for (int y = H - grassBack[x]; y < H; y++)
                {
                    setPixel(x, y, GRASS_BACK);
                }
            }

            int dx = (int)duckX;
            int dy = (int)duckY;
            int dir = (duckVX >= 0) ? 1 : -1;

            if (!duckFalling)
            {
                int wing = ((flapTimer / 3) % 2 == 0) ? -1 : 1;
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

            for (int x = 0; x < W; x++)
            {
                for (int y = H - grassFront[x]; y < H - 2; y++)
                {
                    setPixel(x, y, GRASS_FRONT);
                }
                setPixel(x, H - 2, DIRT);
                setPixel(x, H - 1, DIRT);
            }
        }

        // Прицел
        setPixel(mouseX - 2, mouseY, CROSSHAIR);
        setPixel(mouseX - 1, mouseY, CROSSHAIR);
        setPixel(mouseX + 1, mouseY, CROSSHAIR);
        setPixel(mouseX + 2, mouseY, CROSSHAIR);
        setPixel(mouseX, mouseY - 2, CROSSHAIR);
        setPixel(mouseX, mouseY - 1, CROSSHAIR);
        setPixel(mouseX, mouseY + 1, CROSSHAIR);
        setPixel(mouseX, mouseY + 2, CROSSHAIR);

        // 4. Собираем весь кадр в один массив outBuf
        outPos = 0;
        outPos += sprintf(outBuf + outPos, "\033[H");

        for (int y = 0; y < H; y += 2)
        {
            int lastTop = -1;
            int lastBot = -1;
            for (int x = 0; x < W; x++)
            {
                int top = screenBuf[y][x];
                int bot = screenBuf[y + 1][x];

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
                outPos += sprintf(outBuf + outPos, "▄");
            }
            outPos += sprintf(outBuf + outPos, "\033[0m\n");
        }

        outPos += sprintf(outBuf + outPos, "\033[0mСБИТО: %d | УЛЕТЕЛО: %d\n", score, misses);
        outPos += sprintf(outBuf + outPos, "[Мышь] - Прицел | [ЛКМ] - Выстрел | [ПКМ / Q] - Выход");

        // Выводим весь кадр в консоль ОДНИМ вызовом!
        fwrite(outBuf, 1, outPos, stdout);
        fflush(stdout);
        waitMs(35);
    }
    closeConsole();
    return 0;
}
