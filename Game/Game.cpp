#include <iostream>
#include <Windows.h>
#include "Game.h"

// Глобальный игрок
Player g_player = { 100, 0.0f, 0.0f, 0 };
bool g_gameRunning = true;

// Обработчик Ctrl+C
BOOL WINAPI CtrlHandler(DWORD fdwCtrlType) {
    if (fdwCtrlType == CTRL_C_EVENT) {
        g_gameRunning = false;
        return TRUE;
    }
    return FALSE;
}

// Функция Update - уменьшает HP, двигает позицию
extern "C" void Update() {
    g_player.hp -= 1;           // Уменьшаем HP на 1
    g_player.posX += 0.5f;      // Двигаем по X
    g_player.posY += 0.3f;      // Двигаем по Y
    g_player.tickCount++;       // Увеличиваем счётчик тиков
    
    // Ограничиваем HP снизу
    if (g_player.hp < 0) {
        g_player.hp = 0;
    }
}

// Функция Render - вывод в консоль
extern "C" void Render() {
    // Очищаем консоль и перемещаем курсор в начало
    system("cls");
    
    std::cout << "=== MINI GAME ===" << std::endl;
    std::cout << "HP: " << g_player.hp << std::endl;
    std::cout << "Position X: " << g_player.posX << std::endl;
    std::cout << "Position Y: " << g_player.posY << std::endl;
    std::cout << "Tick Count: " << g_player.tickCount << std::endl;
    std::cout << "=================" << std::endl;
    
    if (g_player.hp <= 0) {
        std::cout << "GAME OVER!" << std::endl;
        g_gameRunning = false;
    }
}

int main() {
    SetConsoleCtrlHandler(CtrlHandler, TRUE);
    
    std::cout << "Game starting... Press Ctrl+C to exit" << std::endl;
    Sleep(1000);
    
    // Игровой цикл
    while (g_gameRunning) {
        Update();
        Render();
        Sleep(100);  // ~10 FPS (100 мс)
    }
    
    std::cout << "Game ended." << std::endl;
    return 0;
}
