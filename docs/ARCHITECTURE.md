# 📚 Документация проекта Hook Demo

## Содержание

1. [Архитектура](#архитектура)
2. [Детали реализации](#детали-реализации)
3. [Диаграммы](#диаграммы)
4. [FAQ](#faq)

---

## Архитектура

### Компоненты системы

```
┌─────────────────────────────────────────────────────────────────┐
│                         PROCESS: Game.exe                       │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────────────┐ │
│  │   main()    │  │  Update()   │  │      Render()           │ │
│  │             │  │  (hooked)   │  │      (hooked)           │ │
│  │  Game Loop  │  │  - HP=100   │  │  - [HACKED] заголовок   │ │
│  │             │  │  - движение │  │  - GOD MODE надпись     │ │
│  └──────┬──────┘  └──────▲──────┘  └──────────▲──────────────┘ │
│         │                │                    │                │
│         │                │                    │                │
│         └────────────────┼────────────────────┘                │
│                          │                                     │
│  ┌───────────────────────┴─────────────────────────────────┐   │
│  │                    HookDLL.dll                          │   │
│  │  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐  │   │
│  │  │  DllMain()   │  │ Hooked_      │  │ Hooked_      │  │   │
│  │  │  (entry pt)  │  │ Update()     │  │ Render()     │  │   │
│  │  └──────┬───────┘  └──────────────┘  └──────────────┘  │   │
│  │         │                                               │   │
│  │         └─> CreateThread ──> InstallHook()              │   │
│  └─────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
                           ▲
                           │ InjectDLL()
                           │
                  ┌────────┴────────┐
                  │  Injector.exe   │
                  │                 │
                  │  - FindProcess  │
                  │  - OpenProcess  │
                  │  - VirtualAlloc │
                  │  - CreateRemote │
                  └─────────────────┘
```

---

## Детали реализации

### 1. Экспорт функций из EXE

Для того чтобы DLL могла найти функции игры, они должны быть **экспортированы**:

```cpp
// Game.h
#pragma once

struct Player {
    int hp;
    float posX;
    float posY;
    int tickCount;
};

// Глобальная переменная игрока (экспортируется)
extern "C" __declspec(dllexport) Player g_player;

// Функции игры (экспортируются)
extern "C" __declspec(dllexport) void Update();
extern "C" __declspec(dllexport) void Render();

// Флаг запуска
extern "C" __declspec(dllexport) bool g_gameRunning;
```

**Почему `extern "C"`?**
- Предотвращает name mangling (искажение имён компилятором C++)
- Функции получают простые имена для поиска через `GetProcAddress`

**Почему `__declspec(dllexport)`?**
- Добавляет функции в таблиц экспорта PE-файла
- Делает функции видимыми для других модулей

### 2. Поиск экспортируемых функций

```cpp
void* GetExportedFunctionAddress(HMODULE hModule, const char* funcName) {
    // Получаем заголовки PE
    PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
    PIMAGE_NT_HEADERS ntHeader = (PIMAGE_NT_HEADERS)((BYTE*)hModule + dosHeader->e_lfanew);
    PIMAGE_OPTIONAL_HEADER optionalHeader = &ntHeader->OptionalHeader;
    
    // Получаем директорию экспорта
    DWORD exportDirRVA = optionalHeader->DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
    PIMAGE_EXPORT_DIRECTORY exportDir = (PIMAGE_EXPORT_DIRECTORY)((BYTE*)hModule + exportDirRVA);
    
    // Получаем массивы имён, ординалов и адресов функций
    DWORD* names = (DWORD*)((BYTE*)hModule + exportDir->AddressOfNames);
    WORD* ordinals = (WORD*)((BYTE*)hModule + exportDir->AddressOfNameOrdinals);
    DWORD* functions = (DWORD*)((BYTE*)hModule + exportDir->AddressOfFunctions);
    
    // Ищем функцию по имени
    for (DWORD i = 0; i < exportDir->NumberOfNames; i++) {
        const char* name = (const char*)((BYTE*)hModule + names[i]);
        if (strcmp(name, funcName) == 0) {
            DWORD funcRVA = functions[ordinals[i]];
            return (BYTE*)hModule + funcRVA;
        }
    }
    
    return nullptr;
}
```

### 3. Установка Detour (перехвата)

#### 3.1. Структура JMP инструкции

```
JMP rel32: E9 xx xx xx xx

Где:
- E9 - opcode JMP (relative 32-bit)
- xx xx xx xx - 4 байта относительного смещения

Смещение вычисляется:
rel32 = target_address - (current_address + 5)

+5 потому что:
- 1 байт на opcode (E9)
- 4 байта на само смещение
```

#### 3.2. Код установки перехвата

```cpp
void InstallDetour(void* funcAddr, void* hookAddr, BYTE* originalBytes) {
    DWORD oldProtect;
    
    // 1. Сохраняем оригинальные байты (первые 14 байт)
    memcpy(originalBytes, funcAddr, 14);
    
    // 2. Разрешаем запись (память обычно PAGE_EXECUTE_READ)
    VirtualProtect(funcAddr, 16, PAGE_EXECUTE_READWRITE, &oldProtect);
    
    // 3. Создаём JMP инструкцию
    BYTE jmpBytes[14];
    memset(jmpBytes, 0x90, 14);  // Заполняем NOP для безопасности
    
    jmpBytes[0] = 0xE9;  // JMP rel32
    
    // 4. Вычисляем относительное смещение
    DWORD relOffset = (DWORD)((BYTE*)hookAddr - (BYTE*)funcAddr - 5);
    *(DWORD*)&jmpBytes[1] = relOffset;
    
    // 5. Записываем JMP в начало функции
    memcpy(funcAddr, jmpBytes, 14);
    
    // 6. Восстанавливаем защиту памяти
    VirtualProtect(funcAddr, oldProtect, &oldProtect);
    
    // 7. Сбрасываем кэш инструкций CPU
    FlushInstructionCache(GetCurrentProcess(), funcAddr, 14);
}
```

#### 3.3. Почему 14 байт?

```
JMP инструкция занимает 5 байт:
┌─────┬───────────────┐
│ E9  │ xx xx xx xx   │
│ 1B  │    4 байта    │
└─────┴───────────────┘

Сохраняем 14 байт для безопасности:
- 5 байт на JMP
- 9 байт резерв (на случай если оригинальная функция короткая)
```

### 4. Injector: внедрение DLL

#### 4.1. Алгоритм инжекта

```
1. Найти процесс по имени
   └─> CreateToolhelp32Snapshot + Process32First/Next

2. Открыть процесс
   └─> OpenProcess(PROCESS_ALL_ACCESS)

3. Выделить память в процессе
   └─> VirtualAllocEx(...)

4. Записать путь к DLL в память
   └─> WriteProcessMemory(...)

5. Получить адрес LoadLibraryW
   └─> GetProcAddress(kernel32, "LoadLibraryW")

6. Создать удалённый поток
   └─> CreateRemoteThread(..., LoadLibraryW, dllPath)

7. Дождаться загрузки DLL
   └─> WaitForSingleObject(thread)
```

#### 4.2. Полный код инжекта

```cpp
bool InjectDLL(DWORD processId, const std::wstring& dllPath) {
    // 1. Открываем процесс
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
    if (hProcess == NULL) {
        std::wcerr << L"Failed to open process. Error: " << GetLastError() << std::endl;
        return false;
    }

    // 2. Выделяем память для пути к DLL
    SIZE_T dllPathSize = (dllPath.length() + 1) * sizeof(wchar_t);
    LPVOID remoteMemory = VirtualAllocEx(
        hProcess, 
        NULL, 
        dllPathSize, 
        MEM_COMMIT | MEM_RESERVE, 
        PAGE_READWRITE
    );

    // 3. Записываем путь к DLL
    WriteProcessMemory(hProcess, remoteMemory, dllPath.c_str(), dllPathSize, NULL);

    // 4. Получаем адрес LoadLibraryW
    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    LPVOID loadLibraryAddr = (LPVOID)GetProcAddress(hKernel32, "LoadLibraryW");

    // 5. Создаём удалённый поток
    HANDLE hThread = CreateRemoteThread(
        hProcess, 
        NULL, 
        0, 
        (LPTHREAD_START_ROUTINE)loadLibraryAddr, 
        remoteMemory, 
        0, 
        NULL
    );

    // 6. Ждём завершения
    WaitForSingleObject(hThread, INFINITE);

    // 7. Проверяем результат
    DWORD exitCode;
    GetExitCodeThread(hThread, &exitCode);
    
    // Очистка
    CloseHandle(hThread);
    VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
    CloseHandle(hProcess);

    return exitCode != 0;  // NULL = ошибка загрузки
}
```

---

## Диаграммы

### Диаграмма последовательности

```
┌──────────┐     ┌──────────┐     ┌──────────┐     ┌──────────┐
│  User    │     │ Injector │     │  Game    │     │ HookDLL  │
└────┬─────┘     └────┬─────┘     └────┬─────┘     └────┬─────┘
     │                │                │                │
     │ 1. Запуск      │                │                │
     │───────────────>│                │                │
     │                │                │                │
     │                │ 2. Запуск      │                │
     │                │───────────────>│                │
     │                │                │                │
     │                │                │ 3. Game Loop   │
     │                │                │ Update/Render  │
     │                │                │                │
     │ 4. Инжект      │                │                │
     │───────────────>│                │                │
     │                │                │                │
     │                │ 5. OpenProcess │                │
     │                │───────────────>│                │
     │                │                │                │
     │                │ 6. VirtualAllocEx                │
     │                │───────────────>│                │
     │                │                │                │
     │                │ 7. WriteProcessMemory            │
     │                │───────────────>│                │
     │                │                │                │
     │                │ 8. CreateRemoteThread            │
     │                │─────────────────────────────────>│
     │                │                │                │
     │                │                │ 9. DllMain()   │
     │                │                │ DLL_PROCESS_   │
     │                │                │ ATTACH         │
     │                │                │                │
     │                │                │ 10. CreateThread
     │                │                │ (hook thread)  │
     │                │                │                │
     │                │                │ 11. InstallHook()
     │                │                │ GetModuleHandle
     │                │                │ GetExportedFunc
     │                │                │                │
     │                │                │ 12. InstallDetour
     │                │                │ Update → JMP   │
     │                │                │ Render → JMP   │
     │                │                │                │
     │                │                │ 13. Hook активен!
     │                │                │                │
     │                │                │ Hooked_Update  │
     │                │                │ HP = 100       │
     │                │                │                │
     │                │                │ Hooked_Render  │
     │                │                │ [HACKED]       │
     │                │                │                │
```

### Карта памяти процесса

```
До инжекта:
┌────────────────────────────────────────────────┐
│ 0x00400000  Game.exe image                    │
│             .text (код)                        │
│             .data (данные)                     │
│             .rdata (константы)                 │
├────────────────────────────────────────────────┤
│ 0x10000000  Heap (куча)                        │
├────────────────────────────────────────────────┤
│ 0x7FFE0000  KUSER_SHARED_DATA                  │
├────────────────────────────────────────────────┤
│ 0x77000000  kernel32.dll                       │
├────────────────────────────────────────────────┤
│ 0x76000000  ntdll.dll                          │
└────────────────────────────────────────────────┘

После инжекта:
┌────────────────────────────────────────────────┐
│ 0x00400000  Game.exe image                    │
│             .text (код)                        │
│               Update: JMP 0x20000000  ◄──────┐ │
│               Render: JMP 0x20000100  ◄────┐ │ │
│             .data (данные)                   │ │ │
│               g_player                       │ │ │
├───────────────────────────────────────────────│─│─┤
│ 0x20000000  HookDLL.dll image               │ │ │
│             .text                            │ │ │
│               Hooked_Update ◄────────────────┘ │ │
│               Hooked_Render ◄──────────────────┘ │
├──────────────────────────────────────────────────┤
│ 0x7FFE0000  KUSER_SHARED_DATA                    │
├──────────────────────────────────────────────────┤
│ 0x77000000  kernel32.dll                         │
└──────────────────────────────────────────────────┘
```

---

## FAQ

### ❓ Почему именно C++?

**Ответ:** C++ позволяет работать с памятью напрямую, что необходимо для:
- Изменения защиты памяти (`VirtualProtect`)
- Записи в память процесса (`WriteProcessMemory`)
- Работы с указателями на функции

### ❓ Можно ли использовать это в онлайн-играх?

**Ответ:** Технически — да. Но:
- ❌ Это нарушает пользовательское соглашение большинства игр
- ❌ Античиты (EasyAntiCheat, BattlEye, VAC) легко обнаруживают такие hook'и
- ❌ Можно получить бан аккаунта

Используйте **только** для обучения на своих проектах!

### ❓ Почему HookDLL не работает с x64 играми?

**Ответ:** Проект собран для **x86 (Win32)**. Для x64:
1. Измените платформу в Visual Studio на x64
2. Пересоберите все три проекта
3. Injector и DLL должны быть той же разрядности, что и целевой процесс

### ❓ Как отладить hook?

**Ответ:** Используйте отладчик (x64dbg):
1. Запустите Game.exe
2. В отладчике: File → Attach к процессу
3. Поставьте breakpoint на адрес Update
4. Запустите Injector
5. Наблюдайте выполнение JMP инструкции

### ❓ Что такое name mangling и почему его нужно избегать?

**Ответ:** Name mangling — это кодирование имён функций компилятором C++ для поддержки:
- Перегрузки функций
- Пространств имён
- Классов

Пример:
```cpp
// Исходный код
void Update(int x, float y);

// После компиляции (MSVC)
?Update@@YAXHMM@Z  ← искажённое имя

// С extern "C"
Update  ← простое имя
```

Для поиска функции через `GetProcAddress` нужно простое имя!

---

<div align="center">

**📖 Продолжайте изучать материалы и экспериментируйте!**

_Документация создана для образовательных целей_

</div>
