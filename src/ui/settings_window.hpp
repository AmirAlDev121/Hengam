#pragma once
#include <windows.h>
#include <functional>
#include <vector>
#include "composition_surface.hpp"
#include "card_motion.hpp"
#include "d2d_paint.hpp"
#include "settings.hpp"
namespace hengam {
enum class SettingsAction {
    ToggleOccasions,
    ThemeLight,
    ThemeDark,
    TextSmaller,
    TextLarger,
    ToggleStartup,
    About,
    Exit
};
// What the card shows. "Start with Windows" lives in the Run key, not in Settings.
struct SettingsView {
    Settings settings;
    bool startWithWindows = false;
};
// Small card (same look as the About card) with the settings controls.
// It keeps its own fixed size; only the colours follow the theme.
class SettingsWindow {
public:
    bool Create(GraphicsDevice& device, HINSTANCE instance);
    void Destroy();
    void Show(RECT anchor, RECT monitor, UINT dpi, const SettingsView& view);
    void Update(const SettingsView& view);  // redraw while visible
    void Hide();
    bool ScreenRect(RECT& out) const;
    void EnsureTopMost();
    void SetActionHandler(std::function<void(SettingsAction)> handler) { actionHandler_ = std::move(handler); }
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
private:
    struct Hit {
        RECT rect;
        SettingsAction action;
    };
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    void Draw();
    void Render();
    bool HitTest(POINT point, SettingsAction& action) const;
    GraphicsDevice* device_ = nullptr;
    CompositionSurface surface_;
    CardMotion motion_;
    D2DPaint paint_;
    HWND window_ = nullptr;
    HINSTANCE instance_ = nullptr;
    SettingsView view_;
    std::vector<Hit> hits_;
    std::function<void(SettingsAction)> actionHandler_;
    bool visible_ = false;
    static constexpr wchar_t kClassName[] = L"HengamSettingsWindow";
};
}  // namespace hengam
