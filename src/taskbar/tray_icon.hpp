#pragma once
#include <windows.h>
#include <shellapi.h>
#include <string>
namespace hengam {
class TrayIcon {
public:
    bool Add(HWND window, HICON icon, const std::wstring& tooltip);
    void Remove();
    bool IsAdded() const { return added_; }
private:
    NOTIFYICONDATAW data_{};
    bool added_ = false;
};
}  // namespace hengam
