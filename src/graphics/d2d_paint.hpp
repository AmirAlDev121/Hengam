#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <dwrite_3.h>
#include "graphics_device.hpp"
#include "settings.hpp"
#include <wrl/client.h>
#include <string>
namespace hengam {
// Colours as 0xRRGGBB. The Light palette is the original milky-white look.
struct Palette {
    UINT background;
    UINT border;
    UINT separator;
    UINT ink;       // primary text
    UINT label;     // date labels and the "no occasions" line
    UINT subtle;    // secondary lines on the About card
    UINT link;      // links and bullets
    UINT holiday;   // holiday accent
    UINT control;   // fill of buttons and unchecked boxes in the settings card
};
class D2DPaint {
public:
    void SetAppearance(Theme theme, int textScalePercent);
    const Palette& Colors() const;
    // Text size factor (0.8 to 1.4). Windows multiply font sizes by it; card sizes,
    // padding, radii and line widths do not follow it.
    float TextScale() const { return textScalePercent_ / 100.f; }
    bool Initialize(GraphicsDevice& device, HINSTANCE instance);
    void Shutdown();
    IDWriteTextFormat* CreateFormat(float size, DWRITE_FONT_WEIGHT weight, DWRITE_TEXT_ALIGNMENT align, DWRITE_PARAGRAPH_ALIGNMENT parAlign);
    void DrawText(ID2D1DeviceContext* ctx, const std::wstring& text, IDWriteTextFormat* format, D2D1_RECT_F rect, D2D1_COLOR_F color);
    void FillRoundedRect(ID2D1DeviceContext* ctx, D2D1_RECT_F rect, float radius, D2D1_COLOR_F color);
    void DrawRoundedRect(ID2D1DeviceContext* ctx, D2D1_RECT_F rect, float radius, D2D1_COLOR_F color, float strokeWidth);
    void DrawLine(ID2D1DeviceContext* ctx, D2D1_POINT_2F a, D2D1_POINT_2F b, D2D1_COLOR_F color, float width);
    D2D1_SIZE_F MeasureText(ID2D1DeviceContext* ctx, const std::wstring& text, IDWriteTextFormat* format, float maxWidth);
    IDWriteFactory* WriteFactory() const { return writeFactory_.Get(); }
private:
    bool LoadEmbeddedFont(HINSTANCE instance);
    bool SelectFamily(IDWriteFontCollection* fonts);
    Microsoft::WRL::ComPtr<IDWriteInMemoryFontFileLoader> loader_;
    std::wstring name_ = L"Segoe UI";
    Theme theme_ = Theme::Light;
    int textScalePercent_ = kTextScaleDefault;
    Microsoft::WRL::ComPtr<IDWriteFactory> writeFactory_;
    Microsoft::WRL::ComPtr<IDWriteFontCollection> fontCollection_;
};
}  // namespace hengam
