#pragma once
#include <windows.h>
#include <vector>
#include "about_window.hpp"
#include "calendar_service.hpp"
#include "graphics_device.hpp"
#include "native_calendar.hpp"
#include "settings.hpp"
#include "settings_window.hpp"
#include "taskbar_clock_locator.hpp"
#include "tooltip_window.hpp"
#include "tray_icon.hpp"
namespace hengam {
class ClockApp {
public:
    explicit ClockApp(HINSTANCE instance);
    ~ClockApp();
    ClockApp(const ClockApp&) = delete;
    ClockApp& operator=(const ClockApp&) = delete;
    bool Initialize();
    int Run();
    void SetRevealOnStart() { revealOnStart_ = true; }
    void OverrideTrayHidden(bool hidden) { trayOverride_ = hidden ? 1 : 0; }
private:
    // Where the cursor is while it is over the clock; used to find its native tooltip.
    struct NativeGuard {
        bool active = false;
        RECT clock{};
        DWORD processId = 0;
        UINT dpi = 96;
    };
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK MouseHookProc(int code, WPARAM wParam, LPARAM lParam);
    static void CALLBACK WinEventProc(HWINEVENTHOOK hook, DWORD event, HWND window, LONG objectId,
                                      LONG childId, DWORD threadId, DWORD eventTime);
    LRESULT HandleMessage(HWND, UINT, WPARAM, LPARAM);
    bool CreateMessageWindow();
    void Shutdown();
    void OnPoll();
    void OnTrayEvent(LPARAM lParam);
    void ShowTrayMenu();
    void ShowAbout();
    void ShowSettings();
    void OnSettingsAction(SettingsAction action);
    void ApplySettings();
    SettingsView CurrentSettingsView() const;
    void AddTrayIcon();
    void LoadTrayHidden();
    void ApplyTrayVisibility();
    void SetTrayHidden(bool hidden);
    void OnRemoteCommand(WPARAM command);
    void ResetHover();
    void RecreateGraphics();
    void DismissForOutsideClick(POINT screenPoint);
    void SetNativeGuard(const ClockPlacement& placement);
    bool MatchesNativeTooltip(HWND window, bool nearClockOnly) const;
    void HideNativeClockTooltips();
    void RefreshPopoverContent(const CalendarSnapshot& snapshot);
    const ClockPlacement& PreferredPlacement() const;
    static bool CursorOverClock(const ClockPlacement& placement, POINT cursor);
    static bool TaskbarIsUnderClock(const ClockPlacement& placement);
    static ClockApp* mouseHookOwner_;
    HHOOK mouseHook_ = nullptr;
    HWINEVENTHOOK showHook_ = nullptr;
    HWINEVENTHOOK uncloakHook_ = nullptr;
    NativeGuard nativeGuard_;
    bool trayHidden_ = false;
    bool hotkeyRegistered_ = false;
    int trayOverride_ = -1;
    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HICON icon_ = nullptr;
    UINT taskbarCreatedMessage_ = 0;
    UINT_PTR pollTimerId_ = 0;
    GraphicsDevice graphics_;
    TrayIcon tray_;
    TaskbarClockLocator locator_;
    CalendarService calendar_;
    TooltipWindow tooltip_;
    AboutWindow about_;
    SettingsWindow settingsWindow_;
    Settings settings_;
    std::vector<ClockPlacement> placements_;
    ClockPlacement placement_;
    PopoverContent popoverContent_;
    PopoverContent shownContent_;
    CalendarSnapshot contentSnapshot_{};
    Date contentDay_{};
    bool contentDayValid_ = false;
    bool shuttingDown_ = false;
    bool hovering_ = false;
    bool clickSuppressed_ = false;
    bool hasShownContent_ = false;
    bool menuOpen_ = false;
    bool revealOnStart_ = false;
    ULONGLONG lastTrayRetryTick_ = 0;
    ULONGLONG lastTopMostTick_ = 0;
    ULONGLONG hoverSinceTick_ = 0;
    ULONGLONG lastGraphicsRetryTick_ = 0;
};
}  // namespace hengam
