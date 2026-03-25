#pragma once
#include <Windows.h>

// Структура игрока из EXE
struct Player {
    int hp;
    float posX;
    float posY;
    int tickCount;
};

// Типы функций из EXE
typedef void (*UpdateFunc)();
typedef void (*RenderFunc)();

// Глобальные переменные из EXE
extern "C" Player g_player;
extern "C" bool g_gameRunning;

// Оригинальные функции (сохраняем оригинальные байты)
extern UpdateFunc g_originalUpdate;
extern RenderFunc g_originalRender;

// Наши хук-функции
void Hooked_Update();
void Hooked_Render();

// Установка hook'а
void InstallHook();

// Флаг активности hook'а
extern bool g_hookActive;
