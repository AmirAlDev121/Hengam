#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <cwchar>
#include "app_messages.hpp"
#include "clock_app.hpp"
int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE previousInstance,
                    _In_ PWSTR commandLine, _In_ int showCommand) {
    UNREFERENCED_PARAMETER(previousInstance);
    UNREFERENCED_PARAMETER(commandLine);
    UNREFERENCED_PARAMETER(showCommand);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    bool revealOnStart = false;
    int trayOverride = -1;  // -1 keep the saved setting, 0 show the tray icon, 1 hide it
    int argumentCount = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (arguments != nullptr) {
        for (int i = 1; i < argumentCount; ++i) {
            if (wcscmp(arguments[i], L"--after-install") == 0) revealOnStart = true;
            if (wcscmp(arguments[i], L"--hide-tray") == 0) trayOverride = 1;
            if (wcscmp(arguments[i], L"--show-tray") == 0) trayOverride = 0;
        }
        LocalFree(static_cast<HLOCAL>(arguments));
    }
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(comResult) && comResult != RPC_E_CHANGED_MODE) return 1;
    HANDLE instanceMutex = CreateMutexW(nullptr, TRUE, hengam::kInstanceMutexName);
    if (instanceMutex == nullptr) {
        if (SUCCEEDED(comResult)) CoUninitialize();
        return 1;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(instanceMutex);
        // Hand the request to the running copy: --show-tray, --hide-tray, or (by default)
        // open its menu, which the running copy only does while its tray icon is hidden.
        HWND running = revealOnStart ? nullptr : FindWindowW(hengam::kMessageWindowClass, nullptr);
        if (running != nullptr) {
            WPARAM command = hengam::kRemoteOpenMenu;
            if (trayOverride == 0) command = hengam::kRemoteShowTray;
            if (trayOverride == 1) command = hengam::kRemoteHideTray;
            DWORD processId = 0;
            GetWindowThreadProcessId(running, &processId);
            AllowSetForegroundWindow(processId);
            PostMessageW(running, hengam::kRemoteCommandMessage, command, 0);
        }
        if (SUCCEEDED(comResult)) CoUninitialize();
        return 0;
    }
    bool initialized = false;
    int result = 1;
    {
        hengam::ClockApp app(instance);
        if (revealOnStart) app.SetRevealOnStart();
        if (trayOverride >= 0) app.OverrideTrayHidden(trayOverride != 0);
        if (app.Initialize()) {
            initialized = true;
            result = app.Run();
        } else {
            MessageBoxW(nullptr, L"راه‌اندازی هنگام ممکن نشد.", L"هنگام", MB_OK | MB_ICONERROR);
        }
    }
    CloseHandle(instanceMutex);
    if (SUCCEEDED(comResult)) CoUninitialize();
    return initialized ? result : 1;
}
