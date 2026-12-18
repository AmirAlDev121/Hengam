#pragma once
namespace hengam {
enum class Theme { Light, Dark };

constexpr int kTextScaleMin = 80;
constexpr int kTextScaleMax = 140;
constexpr int kTextScaleStep = 5;
constexpr int kTextScaleDefault = 100;

// User settings, stored under HKCU\Software\AmirAl\Hengam:
//   ShowOccasions (REG_DWORD), Theme (REG_SZ "Light"/"Dark"), TextScale (REG_DWORD, percent).
struct Settings {
    bool showOccasions = true;
    Theme theme = Theme::Light;
    int textScale = kTextScaleDefault;
};

// Clamps to 80..140 and snaps to a multiple of 5.
int ClampTextScale(int percent);
Settings LoadSettings();
void SaveSettings(const Settings& settings);
}  // namespace hengam
