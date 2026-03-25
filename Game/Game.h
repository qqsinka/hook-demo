#pragma once

// Структура игрока
struct Player {
    int hp;
    float posX;
    float posY;
    int tickCount;
};

// Глобальная переменная игрока (экспортируется для DLL)
extern "C" __declspec(dllexport) Player g_player;

// Функции игры (экспортируются для DLL)
extern "C" __declspec(dllexport) void Update();
extern "C" __declspec(dllexport) void Render();

// Флаг запуска
extern "C" __declspec(dllexport) bool g_gameRunning;
