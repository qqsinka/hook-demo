#include <Windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>

// Включить отладочные привилегии
bool EnableDebugPrivileges() {
    HANDLE hToken;
    TOKEN_PRIVILEGES tp;
    LUID luid;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken)) {
        std::cerr << "Failed to open process token" << std::endl;
        return false;
    }

    if (!LookupPrivilegeValue(NULL, SE_DEBUG_NAME, &luid)) {
        std::cerr << "Failed to lookup privilege value" << std::endl;
        CloseHandle(hToken);
        return false;
    }

    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    if (!AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(TOKEN_PRIVILEGES), NULL, NULL)) {
        std::cerr << "Failed to adjust token privileges" << std::endl;
        CloseHandle(hToken);
        return false;
    }

    CloseHandle(hToken);
    return true;
}

// Найти процесс по имени
DWORD FindProcessByName(const std::wstring& processName) {
    DWORD processId = 0;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (hSnapshot == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to create snapshot" << std::endl;
        return 0;
    }

    PROCESSENTRY32W processEntry;
    processEntry.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &processEntry)) {
        do {
            if (processName == processEntry.szExeFile) {
                processId = processEntry.th32ProcessID;
                break;
            }
        } while (Process32NextW(hSnapshot, &processEntry));
    }

    CloseHandle(hSnapshot);
    return processId;
}

// Инжект DLL в процесс
bool InjectDLL(DWORD processId, const std::wstring& dllPath) {
    // Открываем процесс
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
    if (hProcess == NULL) {
        std::cerr << "Failed to open process. Error: " << GetLastError() << std::endl;
        return false;
    }

    std::cout << "Process opened successfully" << std::endl;

    // Выделяем память в процессе для пути к DLL
    SIZE_T dllPathSize = (dllPath.length() + 1) * sizeof(wchar_t);
    LPVOID remoteMemory = VirtualAllocEx(hProcess, NULL, dllPathSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (remoteMemory == NULL) {
        std::cerr << "Failed to allocate memory in remote process. Error: " << GetLastError() << std::endl;
        CloseHandle(hProcess);
        return false;
    }

    std::cout << "Memory allocated in remote process: " << remoteMemory << std::endl;

    // Записываем путь к DLL в выделенную память
    if (!WriteProcessMemory(hProcess, remoteMemory, dllPath.c_str(), dllPathSize, NULL)) {
        std::cerr << "Failed to write to process memory. Error: " << GetLastError() << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    std::cout << "DLL path written to remote memory" << std::endl;

    // Получаем адрес LoadLibraryW
    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    if (hKernel32 == NULL) {
        std::cerr << "Failed to get kernel32 module handle" << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    LPVOID loadLibraryAddr = (LPVOID)GetProcAddress(hKernel32, "LoadLibraryW");
    if (loadLibraryAddr == NULL) {
        std::cerr << "Failed to get LoadLibraryW address" << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    std::cout << "LoadLibraryW address: " << loadLibraryAddr << std::endl;

    // Создаём поток в удалённом процессе, который вызовет LoadLibraryW
    HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)loadLibraryAddr, remoteMemory, 0, NULL);
    if (hThread == NULL) {
        std::cerr << "Failed to create remote thread. Error: " << GetLastError() << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    std::cout << "Remote thread created. Loading DLL..." << std::endl;

    // Ждём завершения потока
    WaitForSingleObject(hThread, INFINITE);

    // Проверяем, успешно ли загрузилась DLL
    DWORD exitCode;
    GetExitCodeThread(hThread, &exitCode);
    
    CloseHandle(hThread);
    VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
    CloseHandle(hProcess);

    if (exitCode == 0) {
        std::cerr << "LoadLibraryW returned NULL - DLL may have failed to load" << std::endl;
        return false;
    }

    std::cout << "DLL loaded successfully at address: " << (LPVOID)exitCode << std::endl;
    return true;
}

int main(int argc, char* argv[]) {
    std::wcout.imbue(std::locale("rus"));
    
    std::cout << "=== DLL Injector ===" << std::endl;

    // Проверяем аргументы командной строки
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <dll_path>" << std::endl;
        std::cout << "Example: Injector.exe D:\\TESTHOOK\\HookDLL\\Debug\\HookDLL.dll" << std::endl;
        
        // Интерактивный режим
        std::cout << "\nEnter target process name (e.g., Game.exe): ";
        std::wstring processName;
        std::wcin >> processName;

        std::cout << "Enter full path to DLL: ";
        std::wstring dllPath;
        std::wcin >> dllPath;

        // Включаем отладочные привилегии
        if (!EnableDebugPrivileges()) {
            std::cerr << "Warning: Could not enable debug privileges" << std::endl;
        }

        // Находим процесс
        DWORD processId = FindProcessByName(processName);
        if (processId == 0) {
            std::wcerr << L"Process '" << processName << L"' not found!" << std::endl;
            std::wcout << L"Make sure the game is running." << std::endl;
            return 1;
        }

        std::wcout << L"Found process '" << processName << L"' with PID: " << processId << std::endl;

        // Инжектим DLL
        if (InjectDLL(processId, dllPath)) {
            std::wcout << L"\n*** INJECTION SUCCESSFUL ***" << std::endl;
        } else {
            std::wcerr << L"\n*** INJECTION FAILED ***" << std::endl;
            return 1;
        }
    } else {
        // Режим командной строки: Injector.exe <dll_path>
        // Инжектим в процесс Game.exe
        std::wstring processName = L"Game.exe";
        std::wstring dllPath;

        // Конвертируем argv[1] в wstring
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, NULL, 0);
        dllPath.resize(size_needed);
        MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, &dllPath[0], size_needed);

        // Включаем отладочные привилегии
        if (!EnableDebugPrivileges()) {
            std::wcerr << L"Warning: Could not enable debug privileges" << std::endl;
        }

        // Находим процесс
        DWORD processId = FindProcessByName(processName);
        if (processId == 0) {
            std::wcerr << L"Process 'Game.exe' not found!" << std::endl;
            std::wcout << L"Make sure the game is running." << std::endl;
            return 1;
        }

        std::wcout << L"Found process 'Game.exe' with PID: " << processId << std::endl;

        // Инжектим DLL
        if (InjectDLL(processId, dllPath)) {
            std::wcout << L"\n*** INJECTION SUCCESSFUL ***" << std::endl;
        } else {
            std::wcerr << L"\n*** INJECTION FAILED ***" << std::endl;
            return 1;
        }
    }

    return 0;
}
