#include "settings.hpp"
#include <windows.h>
#include <cwchar>
namespace hengam {
namespace {
constexpr wchar_t kKeyPath[] = L"Software\\AmirAl\\Hengam";
constexpr wchar_t kShowOccasionsValue[] = L"ShowOccasions";
constexpr wchar_t kThemeValue[] = L"Theme";
constexpr wchar_t kTextScaleValue[] = L"TextScale";
bool ReadDword(const wchar_t* name, DWORD& value) {
    DWORD size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, kKeyPath, name, RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS;
}
void WriteDword(const wchar_t* name, DWORD value) {
    RegSetKeyValueW(HKEY_CURRENT_USER, kKeyPath, name, REG_DWORD, &value, sizeof(value));
}
}  // namespace

int ClampTextScale(int percent) {
    if (percent < kTextScaleMin) percent = kTextScaleMin;
    if (percent > kTextScaleMax) percent = kTextScaleMax;
    return kTextScaleMin + ((percent - kTextScaleMin + kTextScaleStep / 2) / kTextScaleStep) * kTextScaleStep;
}

Settings LoadSettings() {
    Settings settings;
    DWORD value = 0;
    if (ReadDword(kShowOccasionsValue, value)) settings.showOccasions = value != 0;
    if (ReadDword(kTextScaleValue, value)) settings.textScale = ClampTextScale(static_cast<int>(value));
    wchar_t theme[16]{};
    DWORD size = sizeof(theme) - sizeof(wchar_t);
    if (RegGetValueW(HKEY_CURRENT_USER, kKeyPath, kThemeValue, RRF_RT_REG_SZ, nullptr, theme, &size) == ERROR_SUCCESS)
        settings.theme = _wcsicmp(theme, L"Dark") == 0 ? Theme::Dark : Theme::Light;
    return settings;
}

void SaveSettings(const Settings& settings) {
    WriteDword(kShowOccasionsValue, settings.showOccasions ? 1 : 0);
    WriteDword(kTextScaleValue, static_cast<DWORD>(ClampTextScale(settings.textScale)));
    const wchar_t* theme = settings.theme == Theme::Dark ? L"Dark" : L"Light";
    RegSetKeyValueW(HKEY_CURRENT_USER, kKeyPath, kThemeValue, REG_SZ, theme,
                    static_cast<DWORD>((wcslen(theme) + 1) * sizeof(wchar_t)));
}
}  // namespace hengam
