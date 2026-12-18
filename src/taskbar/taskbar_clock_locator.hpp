#pragma once
#include <windows.h>
#include <vector>
namespace hengam {
struct ClockPlacement {
    HWND taskbarWindow = nullptr;
    RECT clock{};
    RECT monitor{};
    UINT dpi = 96;
    bool valid = false;
    bool taskbarVisible = false;
};
class TaskbarClockLocator {
public:
    void Start();
    void Stop();
    std::vector<ClockPlacement> Placements();
private:
    std::vector<ClockPlacement> cache_;
    ULONGLONG refresh_ = 0;
};
}  // namespace hengam

