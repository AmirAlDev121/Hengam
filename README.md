# Hengam (هنگام)

Windows 11 taskbar date popover with Jalali, Gregorian and Hijri dates, plus the day's occasions from time.ir.

## Build

    xmake f -m release -a x64
    xmake
    xmake run hengam

Debug:

    xmake f -m debug && xmake

## Installer

    xmake f -m release -a x64
    xmake build setup
    build\windows\x64\release\setup.exe

## Notes

- Settings are stored under `HKCU\Software\AmirAl\Hengam`. Builds from before the rename used a different registry key; it is no longer read and can be deleted.
- Requires Windows 11, Visual Studio 2022 Build Tools (MSVC and Windows SDK) and xmake. See BUILD.md.
- The setup target appends `hengam.exe` to `setup.exe`, followed by the nine bytes `HENGAMPG1` and the payload length.

## Assets to replace

| File | State | Replace with |
| --- | --- | --- |
| `resources/app.ico` | Placeholder | Your icon, multi-size ICO, same name |
| `resources/hengam.png` | Placeholder, shown on the installer splash | Square PNG, ideally 256×256, same name |
| `resources/vazirmatn-ui-regular.ttf` | **Not included** | A licensed (SIL OFL) Vazirmatn UI or Vazirmatn Regular TTF, renamed to this |

The build succeeds without the TTF. The cards then use an installed "Vazirmatn UI" or "Vazirmatn" font, and Segoe UI if neither is installed. After adding the TTF, run `xmake f -c` with your usual mode and arch, then `xmake -r`, so it gets embedded.

## Tray icon

The tray icon is shown by default. Right-click it and clear **Show tray icon** to hide it; Hengam keeps running and the popover keeps working. The choice is saved in `HKCU\Software\AmirAl\Hengam` (`HideTrayIcon`). While the icon is hidden, the menu (Start with Windows, Show tray icon, About, Exit) opens with any of these:

- the hotkey **Ctrl+Alt+H** (not available if another program already uses it);
- a right-click on the popover card;
- starting `hengam.exe` again, which opens the menu of the running copy.

`hengam.exe --show-tray` and `hengam.exe --hide-tray` change the setting directly, in a running or a new copy.

## Popover layout

The popover shows the weekday, then the Jalali, Gregorian and Hijri rows on the right. A large Jalali day numeral (Persian digits, bold, three times the size of the date values, in the accent colour) has its own column on the left, centred on the three date rows. On a holiday, a small "تعطیل" badge sits next to the weekday name.

The card has a fixed size: 420 × 300 logical pixels with occasions, 420 × 206 without. Neither the text size setting nor the content changes it. The text size only changes font sizes; the rows are stacked from the measured text heights, so larger text tightens the spacing. Occasions wrap to the card width and are cut at a whole line if they do not fit above the About link. There is nothing to scroll: the cards have no scrollbars and no wheel handling. The About card (320 × 240) is fixed too, and only its fonts follow the theme and text size.

## Settings

Right-click the tray icon (or the popover card) and choose **تنظیمات** to open the settings card. It has:

- **نمایش مناسبت‌ها**: show or hide the occasions. When hidden, the popover has no separator, list or "not available" line, and is shorter. The data is still fetched in the background.
- **تم**: روشن (Light, the default milky-white look) or تاریک (Dark). The popover, the About card and the settings card all follow it.
- **اندازه متن**: text size from 80% to 140% in steps of 5, default 100%. Only the fonts change; the cards keep their size.
- **شروع با ویندوز**: Start with Windows, the same as in the tray menu.
- **درباره هنگام** and **خروج**: About and Exit.

Changes apply at once and are saved in `HKCU\Software\AmirAl\Hengam`: `ShowOccasions` (DWORD), `Theme` (string, `Light` or `Dark`) and `TextScale` (DWORD, percent). The About card has a clickable Telegram line that opens https://t.me/AmirAlDev.

## Native clock tooltip

While the cursor is over the clock, Hengam hides the small tooltip window that Explorer shows for it (a `tooltips_class32` or `Xaml_WindowedPopupClass` window of the taskbar process). It listens for new windows with `SetWinEventHook` and re-checks every 50 ms. The clock itself and its click flyout are not touched. Hovering and clicking the clock behave as in Windows.

## Behavior and verification

Exit a running copy before installing. Setup writes to %LOCALAPPDATA%\Programs\Hengam, creates a per-user shortcut, enables Start with Windows and starts the app. Right-click the tray icon to disable startup or exit. The unsigned installer ends with the active configuration's executable, nine ASCII bytes HENGAMPG1 and an eight-byte little-endian payload length. Signing the combined file would change its trailer.

Hover over the clock or click the tray icon. Check the three calendars and move into the card to open About. Click outside either card. Repeat on each display, including at a different scale. Check the tray after restarting Explorer. On builds without a distinct clock control the rightmost 120 logical pixels are used.

The worker requests https://www.time.ir/today and stores only matching local dates in %LOCALAPPDATA%\Hengam\today.json. Try launching with and without a network connection. With no current cache the card can take up to 1.2 seconds to appear. Local Hijri dates use a tabular approximation. Friday is marked locally. Other holiday and occasion information requires current data. Site markup changes may require a parser update.
