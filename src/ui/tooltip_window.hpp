#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include "composition_surface.hpp"
#include "card_motion.hpp"
#include "d2d_paint.hpp"
#include "native_calendar.hpp"
namespace hengam {
class TooltipWindow {
public:
    bool Create(GraphicsDevice& device, HINSTANCE instance);
    void Destroy();
    bool Show(const PopoverContent& content, RECT anchor, RECT monitor, UINT dpi);
    bool Update(const PopoverContent& content, RECT anchor, RECT monitor, UINT dpi);
    void Hide();
    void HideNow();
    bool IsVisible() const;
    bool ContainsPoint(POINT pt, int proximity = 0) const;
    void EnsureTopMost();
    void SetAppearance(Theme theme, int textScalePercent, bool showOccasions) {
        paint_.SetAppearance(theme, textScalePercent);
        showOccasions_ = showOccasions;
    }
    void SetAboutHandler(std::function<void()> handler) { aboutHandler_ = std::move(handler); }
    void SetContextMenuHandler(std::function<void()> handler) { contextMenuHandler_ = std::move(handler); }
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
private:
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    void Render(const PopoverContent& content, int width, int height);
    float LayoutScale() const;
    int Px(float logical) const;
    GraphicsDevice* device_ = nullptr;
    CompositionSurface surface_;
    CardMotion motion_;
    D2DPaint paint_;
    HWND window_ = nullptr;
    HINSTANCE instance_ = nullptr;
    RECT anchor_{};
    RECT monitor_{};
    UINT dpi_ = 96;
    PopoverContent content_;
    std::function<void()> aboutHandler_;
    std::function<void()> contextMenuHandler_;
    bool showOccasions_ = true;
    bool visible_ = false;
    bool animatingOut_ = false;
    static constexpr wchar_t kClassName[] = L"HengamTooltipWindow";
};
}  // namespace hengam
