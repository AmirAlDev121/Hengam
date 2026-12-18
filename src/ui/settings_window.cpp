#include "settings_window.hpp"
#include "jalali.hpp"
#include "window_proc.hpp"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <string>
namespace hengam {
using Microsoft::WRL::ComPtr;
using D2D1::ColorF;
namespace {
constexpr float kWidth = 300.f;
constexpr float kHeight = 262.f;
RECT Position(RECT anchor, RECT monitor, int width, int height, int gap) {
    MONITORINFO info{sizeof(info)};
    if (GetMonitorInfoW(MonitorFromRect(&anchor, MONITOR_DEFAULTTONEAREST), &info)) monitor = info.rcWork;
    LONG x = std::max(monitor.left + gap, std::min(anchor.right, monitor.right - gap) - width);
    LONG y = anchor.top - height - gap;
    if (y < monitor.top) y = anchor.bottom + gap;
    y = std::max(monitor.top, std::min(y, monitor.bottom - height));
    return {x, y, x + width, y + height};
}
}  // namespace
LRESULT CALLBACK SettingsWindow::WindowProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    return WindowProcDispatch(w, m, a, b, &SettingsWindow::HandleMessage);
}
bool SettingsWindow::Create(GraphicsDevice& d, HINSTANCE h) {
    instance_ = h;
    device_ = &d;
    WNDCLASSW cls{};
    cls.hInstance = h;
    cls.lpszClassName = kClassName;
    cls.lpfnWndProc = WindowProc;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    window_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kClassName, L"هنگام", WS_POPUP, -32000, -32000, 1, 1, nullptr, nullptr, h, this);
    if (!window_ || !SetLayeredWindowAttributes(window_, 0, 255, LWA_ALPHA) || !paint_.Initialize(d, h) ||
        !surface_.Initialize(d) || !surface_.BindWindow(window_)) return false;
    motion_.Attach(d.CompositionDevice(), surface_.Visual(), surface_.EffectGroup());
    return true;
}
void SettingsWindow::Destroy() {
    motion_.Attach(nullptr, nullptr, nullptr);
    surface_.Shutdown();
    paint_.Shutdown();
    if (window_) DestroyWindow(window_);
    window_ = nullptr;
    visible_ = false;
}
void SettingsWindow::EnsureTopMost() {
    if (visible_) SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
bool SettingsWindow::HitTest(POINT point, SettingsAction& action) const {
    for (const Hit& hit : hits_) {
        if (PtInRect(&hit.rect, point)) {
            action = hit.action;
            return true;
        }
    }
    return false;
}
LRESULT SettingsWindow::HandleMessage(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_NCHITTEST: return HTCLIENT;
    case WM_ERASEBKGND: return 1;
    case WM_TIMER:
        if (motion_.Tick()) {
            KillTimer(w, 1);
            if (!motion_.IsVisible()) {
                ShowWindow(w, SW_HIDE);
                visible_ = false;
            }
        }
        return 0;
    case WM_LBUTTONUP: {
        POINT p{GET_X_LPARAM(b), GET_Y_LPARAM(b)};
        SettingsAction action = SettingsAction::ToggleOccasions;
        if (HitTest(p, action) && actionHandler_) actionHandler_(action);
        return 0;
    }
    case WM_SETCURSOR: {
        POINT p{};
        GetCursorPos(&p);
        ScreenToClient(w, &p);
        SettingsAction action = SettingsAction::ToggleOccasions;
        if (HitTest(p, action)) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    }
    }
    return DefWindowProcW(w, m, a, b);
}
void SettingsWindow::Show(RECT a, RECT m, UINT dpi, const SettingsView& view) {
    view_ = view;
    paint_.SetAppearance(view.settings.theme, kTextScaleDefault);
    const float k = dpi / 96.f;
    int w = int(std::lround(kWidth * k)), h = int(std::lround(kHeight * k));
    RECT r = Position(a, m, w, h, MulDiv(8, dpi, 96));
    if (!surface_.EnsureSurface(w, h)) return;
    Draw();
    int arc = int(std::lround(24 * k));
    HRGN bounds = CreateRoundRectRgn(0, 0, w + 1, h + 1, arc, arc);
    if (bounds && !SetWindowRgn(window_, bounds, FALSE)) DeleteObject(bounds);
    SetWindowPos(window_, HWND_TOPMOST, r.left, r.top, w, h, SWP_NOACTIVATE);
    visible_ = true;
    motion_.BeginShow(6, r.top < a.top ? 1 : -1);
    ShowWindow(window_, SW_SHOWNOACTIVATE);
    SetTimer(window_, 1, 16, nullptr);
}
void SettingsWindow::Update(const SettingsView& view) {
    view_ = view;
    paint_.SetAppearance(view.settings.theme, kTextScaleDefault);
    if (visible_ && window_) Draw();
}
void SettingsWindow::Draw() {
    auto ctx = surface_.Context();
    ctx->BeginDraw();
    Render();
    if (FAILED(ctx->EndDraw())) return;
    surface_.Present();
}
void SettingsWindow::Hide() {
    if (!visible_) return;
    KillTimer(window_, 1);
    motion_.HideNow();
    ShowWindow(window_, SW_HIDE);
    visible_ = false;
}
bool SettingsWindow::ScreenRect(RECT& out) const { return visible_ && GetWindowRect(window_, &out); }
void SettingsWindow::Render() {
    auto ctx = surface_.Context();
    const float s = surface_.Width() / kWidth;
    const Palette& pal = paint_.Colors();
    const Settings& cfg = view_.settings;
    hits_.clear();
    ctx->Clear(ColorF(0u, 0.f));
    auto box = D2D1::RectF(s, s, (kWidth - 1) * s, (kHeight - 1) * s);
    paint_.FillRoundedRect(ctx, box, 12 * s, ColorF(pal.background));
    paint_.DrawRoundedRect(ctx, box, 12 * s, ColorF(pal.border), s);

    auto text = [&](const std::wstring& str, float size, UINT color, float l, float t, float r, float b,
                    DWRITE_TEXT_ALIGNMENT align) {
        ComPtr<IDWriteTextFormat> f;
        f.Attach(paint_.CreateFormat(size * s, DWRITE_FONT_WEIGHT_NORMAL, align, DWRITE_PARAGRAPH_ALIGNMENT_CENTER));
        paint_.DrawText(ctx, str, f.Get(), {l * s, t * s, r * s, b * s}, ColorF(color));
    };
    auto add = [&](float l, float t, float r, float b, SettingsAction action) {
        RECT rect{LONG(std::lround(l * s)), LONG(std::lround(t * s)), LONG(std::lround(r * s)), LONG(std::lround(b * s))};
        hits_.push_back({rect, action});
    };
    // Labels sit on the right (RTL); controls on the left.
    auto label = [&](float top, float left, const wchar_t* str) {
        text(str, 13, pal.ink, left, top, 280, top + 40, DWRITE_TEXT_ALIGNMENT_LEADING);
    };
    auto checkbox = [&](float cy, bool on) {
        auto r = D2D1::RectF(20 * s, (cy - 11) * s, 42 * s, (cy + 11) * s);
        if (on) {
            paint_.FillRoundedRect(ctx, r, 5 * s, ColorF(pal.link));
            paint_.DrawLine(ctx, {25 * s, cy * s}, {30 * s, (cy + 5) * s}, ColorF(pal.background), 2 * s);
            paint_.DrawLine(ctx, {30 * s, (cy + 5) * s}, {38 * s, (cy - 5) * s}, ColorF(pal.background), 2 * s);
        } else {
            paint_.FillRoundedRect(ctx, r, 5 * s, ColorF(pal.control));
            paint_.DrawRoundedRect(ctx, r, 5 * s, ColorF(pal.label), s);
        }
    };
    auto segment = [&](float l, float r, float cy, const wchar_t* str, bool selected, SettingsAction action) {
        paint_.FillRoundedRect(ctx, D2D1::RectF(l * s, (cy - 14) * s, r * s, (cy + 14) * s), 7 * s,
                               ColorF(selected ? pal.link : pal.control));
        text(str, 12, selected ? pal.background : pal.ink, l, cy - 14, r, cy + 14, DWRITE_TEXT_ALIGNMENT_CENTER);
        add(l, cy - 14, r, cy + 14, action);
    };
    auto button = [&](float l, float r, float cy, const wchar_t* str, bool enabled, SettingsAction action) {
        paint_.FillRoundedRect(ctx, D2D1::RectF(l * s, (cy - 14) * s, r * s, (cy + 14) * s), 7 * s, ColorF(pal.control));
        text(str, 15, enabled ? pal.ink : pal.label, l, cy - 14, r, cy + 14, DWRITE_TEXT_ALIGNMENT_CENTER);
        if (enabled) add(l, cy - 14, r, cy + 14, action);
    };
    auto wide = [&](float l, float r, const wchar_t* str, SettingsAction action) {
        paint_.FillRoundedRect(ctx, D2D1::RectF(l * s, 214 * s, r * s, 250 * s), 8 * s, ColorF(pal.control));
        text(str, 13, pal.ink, l, 214, r, 250, DWRITE_TEXT_ALIGNMENT_CENTER);
        add(l, 214, r, 250, action);
    };

    text(L"تنظیمات", 16, pal.ink, 10, 4, 290, 42, DWRITE_TEXT_ALIGNMENT_CENTER);

    float top = 44;  // row 1: show occasions
    label(top, 100, L"نمایش مناسبت‌ها");
    checkbox(top + 20, cfg.showOccasions);
    add(10, top, 290, top + 40, SettingsAction::ToggleOccasions);

    top = 84;  // row 2: theme
    label(top, 150, L"تم");
    const bool light = cfg.theme == Theme::Light;
    segment(80, 136, top + 20, L"روشن", light, SettingsAction::ThemeLight);
    segment(20, 76, top + 20, L"تاریک", !light, SettingsAction::ThemeDark);

    top = 124;  // row 3: text size
    label(top, 150, L"اندازه متن");
    button(20, 50, top + 20, L"\u2212", cfg.textScale > kTextScaleMin, SettingsAction::TextSmaller);
    text(ToPersianDigits(std::to_wstring(cfg.textScale)) + L"\u066A", 13, pal.ink, 52, top + 6, 106, top + 34,
         DWRITE_TEXT_ALIGNMENT_CENTER);
    button(108, 138, top + 20, L"+", cfg.textScale < kTextScaleMax, SettingsAction::TextLarger);

    top = 164;  // row 4: start with Windows
    label(top, 100, L"شروع با ویندوز");
    checkbox(top + 20, view_.startWithWindows);
    add(10, top, 290, top + 40, SettingsAction::ToggleStartup);

    paint_.DrawLine(ctx, {22 * s, 208 * s}, {278 * s, 208 * s}, ColorF(pal.separator), s);
    wide(150, 280, L"درباره هنگام", SettingsAction::About);
    wide(20, 142, L"خروج", SettingsAction::Exit);
}
}  // namespace hengam
