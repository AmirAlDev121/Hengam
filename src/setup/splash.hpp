#pragma once
#include <windows.h>
namespace hengam {
class SplashWindow {
public:
    bool Create(HINSTANCE instance);
    void Show(const wchar_t* message);
    void Close();
    void PumpMessages();
private:
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    HWND window_ = nullptr;
    HINSTANCE instance_ = nullptr;
};
}  // namespace hengam
