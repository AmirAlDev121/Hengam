# Building Hengam on Windows 11

1. Install **Visual Studio 2022 Build Tools** with the **Desktop development with C++** workload (MSVC v143 and a Windows 11 SDK).
2. Install xmake: `winget install -e --id Xmake-io.Xmake` (or download it from xmake.io).
3. Open **x64 Native Tools Command Prompt for VS 2022**.
4. `cd` to the project root (the folder that contains `xmake.lua`).
5. Release build of the app:

       xmake f -m release -a x64 && xmake

6. Debug build of the app:

       xmake f -m debug -a x64 && xmake

7. Release build of the installer:

       xmake f -m release -a x64 && xmake build setup

8. Run:

       build\windows\x64\release\hengam.exe
       build\windows\x64\release\setup.exe

   Right-click the tray icon and choose Exit before running `setup.exe`. Both copies share one mutex, and a running installed copy locks the file.

If a build fails, run `xmake -r -v` and keep the first error with its full command line.

Optional strict build (not yet verified): `xmake f -m release -a x64 --warnings_as_errors=y && xmake -r`

## Building without installing anything: GitHub Actions

The workflow `.github/workflows/build.yml` builds on a GitHub Windows runner, which already has Visual Studio and the Windows SDK.

1. Create a GitHub repository and push the whole `Hengam` folder, so that `xmake.lua` and `.github` are at the repository root.
2. Open the repository's **Actions** tab. The `build` workflow starts on every push and pull request. You can also start it with **Run workflow**.
3. When the run finishes, open it and download the artifacts at the bottom of the page: `hengam-exe-release-x64`, `setup-exe-release-x64` and `hengam-debug-x64`. Each is a zip.
4. Unzip and run `hengam.exe` or `setup.exe` on Windows 11. They are not code-signed, so SmartScreen may warn: choose "More info", then "Run anyway".

The run fails if a build step fails, or if `.github/scripts/verify-setup.ps1` finds a problem in `setup.exe`: wrong `HENGAMPG1` trailer, payload that is not x64 `hengam.exe`, or a trailer that was not stripped on rebuild. The last step builds with warnings as errors for information only and never fails the run. If a step fails, open it and copy the log from the first `error` line.

## If the Visual Studio Installer cannot reach aka.ms

The installer downloads its channel feed from `aka.ms`. If that fails:

- Retry later, or use another network, a VPN or a proxy. Check the Windows proxy settings and the system clock.
- Try a different DNS server.
- Or create an offline layout on a PC that can connect, copy the folder over, and run the installer from it:

       vs_BuildTools.exe --layout C:\vslayout --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --lang en-US

## Test checklist

1. Hover over the clock for half a second: the card appears above it, with transparent rounded corners and a clean fade.
2. Check the weekday, the three dates and the occasions against https://www.time.ir/today, and that `%LOCALAPPDATA%\Hengam\today.json` is written. If only "مناسبت‌ها در دسترس نیست" appears while online, the site markup differs from what the parser expects.
3. Delete `today.json`, disconnect, restart the app: local dates still appear.
4. Click "درباره هنگام", then click outside to close. Try the About item in the tray menu too.
5. Toggle "Start with Windows" and check `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`.
6. Check a second monitor at a different scale, restart Explorer, and put the PC to sleep and wake it.
7. Run `setup.exe` (also after a rebuild) and check the Start Menu shortcut and the installed copy.
8. Native tooltip: hover over the clock for two seconds. The Windows tooltip must not appear at any moment, and our card must appear after about half a second. Click the clock: the Windows calendar flyout must still open. If a native tooltip still shows up, tell me its window class (Spy++ or the Windows SDK "Inspect" tool) and I will add it.
9. Hidden tray icon: right-click the tray icon, clear "Show tray icon". The icon disappears and the card still works. Then try Ctrl+Alt+H, a right-click on the card, and starting `hengam.exe` a second time: each opens the menu. Choose "Show tray icon" and check the icon returns. Run `hengam.exe --hide-tray` and `hengam.exe --show-tray` while it is running.
10. Settings: open **تنظیمات** from the tray menu. Turn off "نمایش مناسبت‌ها" and hover the clock: no separator, list or occasions line, and a shorter card. Turn it on again: occasions return. Switch the theme to تاریک: the popover, the About card and the settings card turn dark; switch back and check the Light look is unchanged. Press − and + for the text size: only the text grows and shrinks, the cards keep exactly the same outer size, the percentage shows 80 to 140 and the buttons stop at the ends. At 140% nothing may overlap or be cut off, except that long occasion lists end at a whole line. Restart the app and check all settings are kept (`HKCU\Software\AmirAl\Hengam`).
11. Large day numeral: on the left of the popover the Jalali day (for example ۶) appears in a large size and gold (Light) or lighter gold (Dark). It is about three times the size of the date values, bold, and centred on the three date rows, which must still all be there. On a holiday (a Friday), the "تعطیل" badge is next to the weekday name. Check it at 80%, 100% and 140% text size, in both themes, and with occasions hidden: the card size must stay the same.
12. About: below the author line there is "Telegram · @AmirAlDev". The cursor turns into a hand over it and a click opens https://t.me/AmirAlDev in the browser, in both themes.
13. The About card shows "AmirAl", and the file properties of both executables show "AmirAl" as the company.
