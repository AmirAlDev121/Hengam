#pragma once
#include <windows.h>
#include "composition_surface.hpp"
#include "card_motion.hpp"
#include "d2d_paint.hpp"
namespace hengam {
class AboutWindow {
public:
    bool Create(GraphicsDevice& device, HINSTANCE instance);
    void Destroy();
    void Show(HWND owner, RECT anchor, RECT monitor, UINT dpi);
    void Hide();
    void SetAppearance(Theme theme, int textScalePercent) { paint_.SetAppearance(theme, textScalePercent); }
    bool ScreenRect(RECT& out) const;
    void EnsureTopMost();
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
private:
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    void Render();
    GraphicsDevice* device_ = nullptr;
    CompositionSurface surface_;
    CardMotion motion_;
    D2DPaint paint_;
    HWND window_ = nullptr;
    HINSTANCE instance_ = nullptr;
    RECT telegramRect_{};  // client pixels, set by Render
    bool visible_ = false;
    static constexpr wchar_t kClassName[] = L"HengamAboutWindow";
};
}  // namespace hengam
