@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo ╔══════════════════════════════════════════════════════════╗
echo ║          Hook Demo - Скрипт сборки                       ║
echo ╚══════════════════════════════════════════════════════════╝
echo.

REM Проверка аргументов
set CONFIG=%1
if "%CONFIG%"=="" set CONFIG=Debug
if /i "%CONFIG%"=="debug" set CONFIG=Debug
if /i "%CONFIG%"=="release" set CONFIG=Release

set PLATFORM=%2
if "%PLATFORM%"=="" set PLATFORM=Win32
if /i "%PLATFORM%"=="win32" set PLATFORM=Win32
if /i "%PLATFORM%"=="x64" set PLATFORM=x64
if /i "%PLATFORM%"=="x86" set PLATFORM=Win32

echo Конфигурация: %CONFIG%
echo Платформа: %PLATFORM%
echo.

REM Поиск MSBuild
set MSBUILD=
for %%i in (
    "C:\Program Files\Microsoft Visual Studio\2022\*\MSBuild\Current\Bin\MSBuild.exe"
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\*\MSBuild\Current\Bin\MSBuild.exe"
    "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
) do (
    if exist %%i (
        set MSBUILD=%%i
        goto :found
    )
)

echo [ERROR] MSBuild не найден!
echo.
echo Установите Visual Studio 2022 или Build Tools:
echo https://visualstudio.microsoft.com/downloads/
echo.
pause
exit /b 1

:found
echo [OK] MSBuild найден: %MSBUILD%
echo.

REM Очистка перед сборкой
echo ═══════════════════════════════════════════════════════════
echo [1/4] Очистка предыдущих сборок...
echo ═══════════════════════════════════════════════════════════
if exist Game\%CONFIG%\ rmdir /s /q Game\%CONFIG%\
if exist HookDLL\%CONFIG%\ rmdir /s /q HookDLL\%CONFIG%\
if exist Injector\%CONFIG%\ rmdir /s /q Injector\%CONFIG%\
echo [OK] Очистка завершена
echo.

REM Сборка решения
echo ═══════════════════════════════════════════════════════════
echo [2/4] Сборка решения...
echo ═══════════════════════════════════════════════════════════
call %MSBUILD% TESTHOOK.sln /p:Configuration=%CONFIG% /p:Platform=%PLATFORM% /v:minimal /nologo /m
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] Ошибка сборки!
    echo.
    pause
    exit /b 1
)
echo [OK] Сборка завершена
echo.

REM Проверка результатов
echo ═══════════════════════════════════════════════════════════
echo [3/4] Проверка результатов...
echo ═══════════════════════════════════════════════════════════

set FILES_OK=1

if not exist Game\%CONFIG%\Game.exe (
    echo [ERROR] Game.exe не найден!
    set FILES_OK=0
) else (
    echo [OK] Game.exe собран
    for %%A in (Game\%CONFIG%\Game.exe) do echo      Размер: %%~zA байт
)

if not exist HookDLL\%CONFIG%\HookDLL.dll (
    echo [ERROR] HookDLL.dll не найдена!
    set FILES_OK=0
) else (
    echo [OK] HookDLL.dll собрана
    for %%A in (HookDLL\%CONFIG%\HookDLL.dll) do echo      Размер: %%~zA байт
)

if not exist Injector\%CONFIG%\Injector.exe (
    echo [ERROR] Injector.exe не найден!
    set FILES_OK=0
) else (
    echo [OK] Injector.exe собран
    for %%A in (Injector\%CONFIG%\Injector.exe) do echo      Размер: %%~zA байт
)

if "%FILES_OK%"=="0" (
    echo.
    echo [ERROR] Не все файлы собраны!
    echo.
    pause
    exit /b 1
)

echo.

REM Копирование в dist
echo ═══════════════════════════════════════════════════════════
echo [4/4] Копирование в dist...
echo ═══════════════════════════════════════════════════════════
if not exist dist mkdir dist
if not exist dist\%CONFIG% mkdir dist\%CONFIG%

copy /Y Game\%CONFIG%\Game.exe dist\%CONFIG%\ >nul
copy /Y HookDLL\%CONFIG%\HookDLL.dll dist\%CONFIG%\ >nul
copy /Y Injector\%CONFIG%\Injector.exe dist\%CONFIG%\ >nul
copy /Y README.md dist\%CONFIG%\ >nul

echo [OK] Файлы скопированы в dist\%CONFIG%\
echo.

REM Итог
echo ═══════════════════════════════════════════════════════════
echo ║                  СБОРКА ЗАВЕРШЕНА                        ║
echo ═══════════════════════════════════════════════════════════
echo.
echo Файлы в папке: dist\%CONFIG%\
echo   - Game.exe
echo   - HookDLL.dll
echo   - Injector.exe
echo   - README.md
echo.
echo ═══════════════════════════════════════════════════════════
echo.
echo Как использовать:
echo   1. Запустите Game.exe
echo   2. Запустите Injector.exe
echo   3. Укажите путь к HookDLL.dll
echo.
echo Или через командную строку:
echo   Injector.exe ^<path_to_HookDLL.dll^>
echo.
pause
