@echo off
chcp 65001 >nul

echo ╔══════════════════════════════════════════════════════════╗
echo ║          Hook Demo - Очистка проекта                     ║
echo ╚══════════════════════════════════════════════════════════╝
echo.

echo Удаление папок сборки...
echo.

if exist Game\Debug (
    echo [DEL] Game\Debug
    rmdir /s /q Game\Debug
)

if exist Game\Release (
    echo [DEL] Game\Release
    rmdir /s /q Game\Release
)

if exist HookDLL\Debug (
    echo [DEL] HookDLL\Debug
    rmdir /s /q HookDLL\Debug
)

if exist HookDLL\Release (
    echo [DEL] HookDLL\Release
    rmdir /s /q HookDLL\Release
)

if exist Injector\Debug (
    echo [DEL] Injector\Debug
    rmdir /s /q Injector\Debug
)

if exist Injector\Release (
    echo [DEL] Injector\Release
    rmdir /s /q Injector\Release
)

if exist .vs (
    echo [DEL] .vs
    rmdir /s /q .vs
)

if exist dist (
    echo [DEL] dist
    rmdir /s /q dist
)

if exist ipch (
    echo [DEL] ipch
    rmdir /s /q ipch
)

echo.
echo ═══════════════════════════════════════════════════════════
echo Очистка завершена!
echo ═══════════════════════════════════════════════════════════
echo.
pause
