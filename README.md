# 🔧 Hook Demo: DLL Injection и API Hooking

> **Обучающий проект** по работе с DLL, инжектом и перехватом функций в Windows

[![Platform](https://img.shields.io/badge/platform-Windows-blue)](https://www.microsoft.com/windows)
[![Language](https://img.shields.io/badge/language-C++-blue)](https://isocpp.org/)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)
[![Build](https://img.shields.io/badge/build-MSBuild-orange)](https://docs.microsoft.com/visualstudio/msbuild/)

---

## 📖 О проекте

Этот проект демонстрирует **на практике** как работают:
- 🔹 **DLL Injection** — внедрение кода в чужой процесс
- 🔹 **API Hooking** — перехват и изменение поведения функций
- 🔹 **Detour** — перенаправление выполнения через JMP инструкции
- 🔹 **Memory Protection** — работа с защитой памяти (VirtualProtect)

Проект состоит из трёх компонентов:
1. **Game.exe** — простая "игра" с игровым циклом
2. **HookDLL.dll** — DLL с hook'ами функций
3. **Injector.exe** — утилита для загрузки DLL в процесс

---

## 🎯 Чему вы научитесь

| Тема | Что узнаете |
|------|-------------|
| 🧠 **Память процесса** | Как функции и данные располагаются в памяти |
| 🔗 **Указатели на функции** | Функции как адреса для перехода |
| ⚙️ **Машинные инструкции** | Как работает JMP и другие инструкции x86 |
| 💉 **DLL Injection** | Загрузка кода в другой процесс через LoadLibrary |
| 🎣 **API Hooking** | Перехват и изменение поведения функций |
| 🧵 **Remote Thread** | Выполнение кода в контексте чужого процесса |
| 🛡️ **Защита памяти** | Изменение прав доступа к страницам памяти |

---

## 📁 Структура проекта

```
TESTHOOK/
├── 📄 README.md              # Этот файл
├── 📄 LICENSE                # Лицензия MIT
├── 📄 TESTHOOK.sln           # Решение Visual Studio 2022
├── 📄 build.bat              # Скрипт сборки
│
├── 📂 Game/                  # Основная программа (EXE)
│   ├── Game.cpp              # Исходный код игры
│   ├── Game.h                # Заголовок с экспортом функций
│   └── Game.vcxproj          # Проект Visual Studio
│
├── 📂 HookDLL/               # DLL с hook'ами
│   ├── HookDLL.cpp           # Реализация перехвата
│   ├── HookDLL.h             # Заголовок DLL
│   └── HookDLL.vcxproj       # Проект Visual Studio
│
└── 📂 Injector/              # Утилита для инжекта
    ├── Injector.cpp          # Внедрение DLL в процесс
    └── Injector.vcxproj      # Проект Visual Studio
```

---

## 🚀 Быстрый старт

### Требования

- **Windows 10/11**
- **Visual Studio 2022** (с компонентом "Разработка классических приложений на C++")
- **MSBuild** (входит в состав Visual Studio Build Tools)

### Сборка

#### Вариант 1: Через Visual Studio

```
1. Откройте TESTHOOK.sln в Visual Studio
2. Выберите конфигурацию Debug или Release
3. Сборка → Сборка решения (Ctrl+Shift+B)
```

#### Вариант 2: Через скрипт

```cmd
build.bat Debug
```

или

```cmd
build.bat Release
```

#### Вариант 3: Через MSBuild вручную

```cmd
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe" TESTHOOK.sln /p:Configuration=Release
```

---

## 📖 Инструкция по использованию

### Шаг 1: Запуск игры

```cmd
Game\Debug\Game.exe
```

**Что происходит:**
- Запускается игровой цикл
- Каждые 100 мс вызывается `Update()` (уменьшает HP на 1)
- Затем вызывается `Render()` (выводит состояние в консоль)
- HP постепенно уменьшается: 100 → 99 → 98 → ...

![До инжекта](docs/images/before_hook.png)

### Шаг 2: Инжект DLL

Запустите инжектор от имени администратора:

```cmd
Injector\Debug\Injector.exe
```

В интерактивном режиме:
1. Введите имя процесса: `Game.exe`
2. Введите полный путь к DLL: `D:\TESTHOOK\HookDLL\Debug\HookDLL.dll`

**ИЛИ** в режиме командной строки:

```cmd
Injector\Debug\Injector.exe D:\TESTHOOK\HookDLL\Debug\HookDLL.dll
```

### Шаг 3: Наблюдайте изменения!

После успешного инжекта:
- ✅ HP больше **не уменьшается** (GOD MODE)
- ✅ В заголовке появляется **[HACKED]**
- ✅ Добавляется надпись **\*\*\* GOD MODE ACTIVE \*\*\***

![После инжекта](docs/images/after_hook.png)

---

## 🔬 Как это работает

### 1. Игра (Game.exe)

```cpp
// Экспортируемая структура игрока
extern "C" __declspec(dllexport) Player g_player;

// Экспортируемые функции
extern "C" __declspec(dllexport) void Update();
extern "C" __declspec(dllexport) void Render();

// Игровой цикл
while (g_gameRunning) {
    Update();      // Уменьшает HP на 1
    Render();      // Выводит на экран
    Sleep(100);    // 10 FPS
}
```

### 2. DLL (HookDLL.dll)

#### Точка входа

```cpp
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        // Создаём отдельный поток для установки hook'ов
        CreateThread(nullptr, 0, DllMainThread, hModule, 0, nullptr);
        break;
    }
    return TRUE;
}
```

#### Поиск адресов функций

```cpp
// Ждём появления модуля Game.exe
HMODULE hGame = GetModuleHandleA("Game.exe");

// Получаем адреса экспортируемых функций
UpdateFunc originalUpdate = (UpdateFunc)GetExportedFunctionAddress(hGame, "Update");
RenderFunc originalRender = (RenderFunc)GetExportedFunctionAddress(hGame, "Render");
```

#### Установка Detour (перехвата)

```cpp
// Сохраняем оригинальные байты
memcpy(originalBytes, funcAddr, 14);

// Разрешаем запись в память
VirtualProtect(funcAddr, 16, PAGE_EXECUTE_READWRITE, &oldProtect);

// Создаём JMP инструкцию: E9 + относительное смещение
BYTE jmpBytes[14];
jmpBytes[0] = 0xE9;  // JMP rel32
DWORD relOffset = (DWORD)((BYTE*)hookAddr - (BYTE*)funcAddr - 5);
*(DWORD*)&jmpBytes[1] = relOffset;

// Записываем JMP в начало функции
memcpy(funcAddr, jmpBytes, 14);

// Восстанавливаем защиту
VirtualProtect(funcAddr, oldProtect, &oldProtect);
```

#### Хук-функции

```cpp
// Перехваченная Update - НЕ уменьшаем HP
void Hooked_Update() {
    g_player.hp = 100;        // God mode!
    g_player.posX += 0.5f;
    g_player.posY += 0.3f;
    g_player.tickCount++;
}

// Перехваченная Render - добавляем текст
void Hooked_Render() {
    system("cls");
    std::cout << "=== MINI GAME [HACKED] ===" << std::endl;
    std::cout << "*** GOD MODE ACTIVE ***" << std::endl;
    // ...
}
```

### 3. Injector (Injector.exe)

```cpp
// 1. Находим процесс по имени
DWORD processId = FindProcessByName(L"Game.exe");

// 2. Открываем процесс
HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);

// 3. Выделяем память в процессе
LPVOID remoteMemory = VirtualAllocEx(hProcess, NULL, dllPathSize, 
                                      MEM_COMMIT | MEM_RESERVE, 
                                      PAGE_READWRITE);

// 4. Записываем путь к DLL
WriteProcessMemory(hProcess, remoteMemory, dllPath.c_str(), dllPathSize, NULL);

// 5. Получаем адрес LoadLibraryW
LPVOID loadLibraryAddr = GetProcAddress(hKernel32, "LoadLibraryW");

// 6. Создаём удалённый поток
CreateRemoteThread(hProcess, NULL, 0, 
                   (LPTHREAD_START_ROUTINE)loadLibraryAddr, 
                   remoteMemory, 0, NULL);
```

---

## 🧪 Технические детали

### Detour: как работает перехват

```
Оригинальная функция Update:
┌─────────────────────────┐
│ 48 89 5C 24 10    mov   │
│ 48 89 74 24 18    mov   │
│ 48 83 EC 20       sub   │
│ ...                     │
└─────────────────────────┘

После установки hook'а:
┌─────────────────────────┐
│ E9 1A 2B 3C 4D    jmp   │  ← Переход на Hooked_Update
│ 90 90 90 90       nop   │  ← Заполнение
│ 90 90 90 90       nop   │
└─────────────────────────┘
```

**Формула расчёта смещения:**
```
rel32 = адрес_хука - (адрес_функции + 5)
```

### Защита памяти

| Флаг | Описание |
|------|----------|
| `PAGE_READONLY` | Только чтение |
| `PAGE_READWRITE` | Чтение и запись |
| `PAGE_EXECUTE` | Только выполнение |
| `PAGE_EXECUTE_READ` | Чтение и выполнение |
| `PAGE_EXECUTE_READWRITE` | Чтение, запись и выполнение ⚠️ |

> ⚠️ **Важно:** `PAGE_EXECUTE_READWRITE` опасен и не должен использоваться в продакшене!

### Временная диаграмма работы

```
┌─────────────┐     ┌─────────────┐     ┌─────────────┐
│   Game.exe  │     │ HookDLL.dll │     │ Injector.exe│
└──────┬──────┘     └──────┬──────┘     └──────┬──────┘
       │                   │                   │
       │ Запуск            │                   │
       │──────────────────>│                   │
       │                   │                   │
       │ Игровой цикл      │                   │
       │ Update/Render     │                   │
       │                   │                   │
       │                   │                   │ Инжект
       │                   │                   │──────────>
       │                   │                   │
       │                   │ Загрузка DLL      │
       │<──────────────────────────────────────│
       │                   │                   │
       │                   │ Поиск функций     │
       │                   │─────────┐         │
       │                   │         │         │
       │                   │<────────┘         │
       │                   │                   │
       │                   │ Установка hook'ов │
       │                   │─────────┐         │
       │                   │         │         │
       │<────────────────────────────┘         │
       │                   │                   │
       │ Hooked_Update!    │                   │
       │ Hooked_Render!    │                   │
       │                   │                   │
```

---

## 🛠️ Устранение проблем

### Ошибка: "MSBuild не найден"

```
Установите Visual Studio 2022 с компонентом 
"Разработка классических приложений на C++"
```

Или скачайте [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022)

### Ошибка: "Не удалось открыть процесс"

**Решение:** Запустите Injector от имени администратора

### Ошибка: "Process not found"

**Решение:** Убедитесь, что Game.exe запущен перед инжектом

### Hook не работает

Проверьте:
1. DLL той же разрядности (x86/x64), что и игра
2. Функции экспортируются правильно (проверьте через **Dependency Walker**)
3. Антивирус не блокирует инжект

### Проверка экспорта функций

```cmd
dumpbin /exports Game\Debug\Game.exe
```

Должны быть видны:
```
ordinal hint RVA      name
      1    0 00001000 Update
      2    1 00001050 Render
      3    2 00002000 g_player
```

---

## 🔹 Возможные улучшения

Хотите усложнить проект? Вот идеи:

| Улучшение | Описание |
|-----------|----------|
| 🎹 **Toggle hook'а** | Включение/выключение по клавише (F1) |
| 📊 **Несколько функций** | Перехват дополнительных функций |
| 🎨 **GUI интерфейс** | Отображение статуса через ImGui |
| 💾 **Сохранение оригиналов** | Возможность восстановления функций |
| 🚀 **Автоматический запуск** | Инжект при старте игры |
| 🌐 **Сетевая игра** | Демонстрация на реальном проекте |
| 📦 **MinHook** | Использование готовой библиотеки hook'ов |

---

## 📚 Дополнительные ресурсы

### Книги
- 📖 **"Windows Internals"** — Партос, Расселович
- 📖 **"Game Hacking: Developing Autonomous Bots for Online Games"** — Nick Cano

### Статьи
- [API Hooking Explained](https://www.codeproject.com/Articles/2082/API-Hooking-Revealed)
- [DLL Injection Techniques](https://www.codeproject.com/Articles/4632/DLL-Injection-Techniques)
- [MinHook Library](https://github.com/TsudaKageyu/minhook)

### Инструменты
- [Process Hacker](https://processhacker.sourceforge.io/) — просмотр процессов
- [Cheat Engine](https://www.cheatengine.org/) — анализ памяти
- [x64dbg](https://x64dbg.com/) — отладчик
- [Dependency Walker](http://www.dependencywalker.com/) — просмотр экспорта DLL

---

## ⚠️ Дисклеймер

> Этот проект предназначен **только для образовательных целей**.

Использование hook'ов и инжекта в:
- ❌ Онлайн-играх может нарушать пользовательское соглашение
- ❌ Продакшен-коде без понимания последствий опасно
- ❌ Вредоносных целях незаконно

Используйте знания ответственно! 🙏

---

## 📄 Лицензия

MIT License — см. файл [LICENSE](LICENSE)

---

## 🤝 Вклад в проект

Pull Request'ы приветствуются! Вот как можно помочь:

1. Fork проекта
2. Создайте ветку (`git checkout -b feature/AmazingFeature`)
3. Commit изменений (`git commit -m 'Add AmazingFeature'`)
4. Push в ветку (`git push origin feature/AmazingFeature`)
5. Откройте Pull Request

---

## 📬 Контакты

- **Вопросы?** Создайте [Issue](https://github.com/yourusername/hook-demo/issues)
- **Предложения?** Откройте [Discussion](https://github.com/yourusername/hook-demo/discussions)

---

<div align="center">

**⭐ Если проект полезен — поставьте звезду!**

_Сделано с 🖤 для обучения_

</div>
