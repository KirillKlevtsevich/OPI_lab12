#ifndef CONSOLE_H
#define CONSOLE_H

// Текущее состояние ввода, полученное от мыши и клавиатуры
struct InputState
{
    int mouseX;
    int mouseY;
    bool leftClick;
    bool quit;
};

// Модуль консоли: настройка терминала, задержка и чтение ввода
void initConsole();
void closeConsole();
void waitMs(int ms);
void readInput(InputState &input);

#endif
