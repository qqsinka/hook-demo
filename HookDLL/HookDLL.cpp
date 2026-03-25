#include <Windows.h>
#include <iostream>
#include "HookDLL.h"

// Глобальные переменные
Player g_player = { 0, 0.0f, 0.0f, 0 };
bool g_gameRunning = true;
bool g_hookActive = false;

// Указатели на оригинальные функции
UpdateFunc g_originalUpdate = nullptr;
RenderFunc g_originalRender = nullptr;

// Сохранённые оригинальные байты функций
BYTE g_originalUpdateBytes[16] = { 0 };
BYTE g_originalRenderBytes[16] = { 0 };

// Флаг для однократной установки hook'а
bool g_hookInstalled = false;

// ============================================================================
// Detour - замена первых байтов функции на JMP
// ============================================================================

// Вспомогательная функция для изменения защиты памяти
void ProtectMemory(void* addr, DWORD newProtect, PDWORD oldProtect) {
    VirtualProtect(addr, 16, newProtect, oldProtect);
}

// Установить JMP в начало функции
void InstallDetour(void* funcAddr, void* hookAddr, BYTE* originalBytes) {
    DWORD oldProtect;
    
    // Сохраняем оригинальные байты (первые 14 байт)
    memcpy(originalBytes, funcAddr, 14);
    
    // Разрешаем запись
    ProtectMemory(funcAddr, PAGE_EXECUTE_READWRITE, &oldProtect);
    
    // Создаем JMP инструкцию (E9 + относительное смещение)
    // JMP rel32: E9 xx xx xx xx
    BYTE jmpBytes[14];
    memset(jmpBytes, 0x90, 14);  // NOP для заполнения
    
    jmpBytes[0] = 0xE9;  // JMP rel32
    
    // Вычисляем относительное смещение
    // rel32 = target - (current + 5)
    DWORD relOffset = (DWORD)((BYTE*)hookAddr - (BYTE*)funcAddr - 5);
    *(DWORD*)&jmpBytes[1] = relOffset;
    
    // Записываем JMP в начало функции
    memcpy(funcAddr, jmpBytes, 14);
    
    // Восстанавливаем защиту
    ProtectMemory(funcAddr, oldProtect, &oldProtect);
    
    // Сбрасываем кэш инструкций
    FlushInstructionCache(GetCurrentProcess(), funcAddr, 14);
}

// Удалить Detour (восстановить оригинальные байты)
void RemoveDetour(void* funcAddr, BYTE* originalBytes) {
    DWORD oldProtect;
    
    ProtectMemory(funcAddr, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy(funcAddr, originalBytes, 14);
    ProtectMemory(funcAddr, oldProtect, &oldProtect);
    
    FlushInstructionCache(GetCurrentProcess(), funcAddr, 14);
}

// ============================================================================
// Хук-функции (наши перехваченные версии)
// ============================================================================

// Перехваченная Update - НЕ уменьшаем HP, всегда восстанавливаем до 100
void Hooked_Update() {
    // Меняем поведение: HP не уменьшается, а восстанавливается
    g_player.hp = 100;        // God mode - всегда полное HP
    g_player.posX += 0.5f;    // Движение остаётся
    g_player.posY += 0.3f;
    g_player.tickCount++;
}

// Перехваченная Render - добавляем текст "HACKED"
void Hooked_Render() {
    system("cls");
    
    std::cout << "=== MINI GAME [HACKED] ===" << std::endl;
    std::cout << "*** GOD MODE ACTIVE ***" << std::endl;
    std::cout << "HP: " << g_player.hp << std::endl;
    std::cout << "Position X: " << g_player.posX << std::endl;
    std::cout << "Position Y: " << g_player.posY << std::endl;
    std::cout << "Tick Count: " << g_player.tickCount << std::endl;
    std::cout << "=========================" << std::endl;
    
    if (g_player.hp <= 0) {
        std::cout << "GAME OVER!" << std::endl;
        g_gameRunning = false;
    }
}

// ============================================================================
// Поиск адресов функций в памяти
// ============================================================================

// Получаем адрес экспортируемой функции из модуля
void* GetExportedFunctionAddress(HMODULE hModule, const char* funcName) {
    if (!hModule) return nullptr;
    
    PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
    PIMAGE_NT_HEADERS ntHeader = (PIMAGE_NT_HEADERS)((BYTE*)hModule + dosHeader->e_lfanew);
    PIMAGE_OPTIONAL_HEADER optionalHeader = &ntHeader->OptionalHeader;
    
    DWORD exportDirRVA = optionalHeader->DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
    if (exportDirRVA == 0) return nullptr;
    
    PIMAGE_EXPORT_DIRECTORY exportDir = (PIMAGE_EXPORT_DIRECTORY)((BYTE*)hModule + exportDirRVA);
    DWORD* names = (DWORD*)((BYTE*)hModule + exportDir->AddressOfNames);
    WORD* ordinals = (WORD*)((BYTE*)hModule + exportDir->AddressOfNameOrdinals);
    DWORD* functions = (DWORD*)((BYTE*)hModule + exportDir->AddressOfFunctions);
    
    for (DWORD i = 0; i < exportDir->NumberOfNames; i++) {
        const char* name = (const char*)((BYTE*)hModule + names[i]);
        if (strcmp(name, funcName) == 0) {
            DWORD funcRVA = functions[ordinals[i]];
            return (BYTE*)hModule + funcRVA;
        }
    }
    
    return nullptr;
}

// ============================================================================
// Установка hook'ов
// ============================================================================

void InstallHook() {
    if (g_hookInstalled) return;
    
    // Ждём, пока модуль Game.dll загрузится
    HMODULE hGame = nullptr;
    int waitCount = 0;
    
    std::cout << "[DLL] Waiting for Game module..." << std::endl;
    
    while (waitCount < 100) {  // Ждём до 10 секунд
        hGame = GetModuleHandleA("Game.exe");
        if (hGame != nullptr) break;
        
        Sleep(100);
        waitCount++;
    }
    
    if (hGame == nullptr) {
        std::cout << "[DLL] Game module not found!" << std::endl;
        return;
    }
    
    std::cout << "[DLL] Game module found at: " << hGame << std::endl;
    
    // Получаем адреса экспортируемых функций
    g_originalUpdate = (UpdateFunc)GetExportedFunctionAddress(hGame, "Update");
    g_originalRender = (RenderFunc)GetExportedFunctionAddress(hGame, "Render");
    
    if (g_originalUpdate == nullptr || g_originalRender == nullptr) {
        std::cout << "[DLL] Failed to find exported functions!" << std::endl;
        return;
    }
    
    std::cout << "[DLL] Update function at: " << g_originalUpdate << std::endl;
    std::cout << "[DLL] Render function at: " << g_originalRender << std::endl;
    
    // Устанавливаем hook'и
    std::cout << "[DLL] Installing hooks..." << std::endl;
    
    InstallDetour(g_originalUpdate, Hooked_Update, g_originalUpdateBytes);
    InstallDetour(g_originalRender, Hooked_Render, g_originalRenderBytes);
    
    g_hookInstalled = true;
    g_hookActive = true;
    
    std::cout << "[DLL] Hooks installed successfully!" << std::endl;
    std::cout << "[DLL] GOD MODE ACTIVATED!" << std::endl;
}

// ============================================================================
// Точка входа DLL
// ============================================================================

DWORD WINAPI DllMainThread(LPVOID lpParam) {
    std::cout << "[DLL] DLL injected! Starting hook thread..." << std::endl;
    
    // Небольшая задержка, чтобы процесс успел инициализироваться
    Sleep(500);
    
    // Устанавливаем hook'и
    InstallHook();
    
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        // Создаём отдельный поток для установки hook'ов
        CreateThread(nullptr, 0, DllMainThread, hModule, 0, nullptr);
        break;
    case DLL_PROCESS_DETACH:
        // Восстанавливаем оригинальные функции при выгрузке
        if (g_hookInstalled && g_originalUpdate && g_originalRender) {
            std::cout << "[DLL] Removing hooks..." << std::endl;
            RemoveDetour(g_originalUpdate, g_originalUpdateBytes);
            RemoveDetour(g_originalRender, g_originalRenderBytes);
        }
        break;
    }
    return TRUE;
}
