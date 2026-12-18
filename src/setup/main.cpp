#include <windows.h>
#include <objbase.h>
#include "install.hpp"
#include "splash.hpp"
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    hengam::SplashWindow splash;
    splash.Create(instance);
    splash.Show(L"در حال نصب هنگام...");
    splash.PumpMessages();
    auto result = hengam::InstallHengam();
    // The splash is topmost, so close it before it can cover the error box.
    splash.Close();
    if (!result.success) {
        MessageBoxW(nullptr, result.message.c_str(), L"هنگام", MB_OK | MB_ICONERROR);
    }
    CoUninitialize();
    return result.success ? 0 : 1;
}
