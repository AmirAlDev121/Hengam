#pragma once
#include <windows.h>
namespace hengam {
constexpr UINT kTrayCallbackMessage = WM_APP + 1;
constexpr UINT_PTR kPollTimerId = 1;
constexpr UINT kPollIntervalMs = 50;
constexpr ULONGLONG kTrayRetryIntervalMs = 5000;
constexpr ULONGLONG kPopoverDataWaitMs = 1200;
constexpr ULONGLONG kPopoverHoverDelayMs = 500;
constexpr ULONGLONG kTopMostReassertIntervalMs = 500;
constexpr UINT kTrayStartupCommand = 40002;
constexpr UINT kTrayExitCommand = 40003;
constexpr UINT kTrayToggleCommand = 40005;
constexpr UINT kTraySettingsCommand = 40006;
constexpr UINT kRemoteCommandMessage = WM_APP + 3;  // sent by a second launch of hengam.exe
constexpr UINT kContextMenuMessage = WM_APP + 4;    // right-click on the popover card
constexpr WPARAM kRemoteOpenMenu = 1;
constexpr WPARAM kRemoteShowTray = 2;
constexpr WPARAM kRemoteHideTray = 3;
constexpr int kHotkeyId = 1;  // Ctrl+Alt+H while the tray icon is hidden
constexpr wchar_t kMessageWindowClass[] = L"HengamMessageWindow";
constexpr UINT kTrayAboutCommand = 40004;
constexpr wchar_t kInstanceMutexName[] = L"Local\\Hengam.Instance";
}  // namespace hengam
