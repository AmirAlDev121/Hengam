set_project("hengam")
set_version("1.0.0")
set_description("Windows 11 taskbar date popover with Jalali, Gregorian and Hijri dates (C++17)")
set_allowedplats("windows")
set_encodings("utf-8")
set_languages("c++17")

set_defaultmode("release")
set_toolchains("msvc")
if os.isfile("resources/vazirmatn-ui-regular.ttf") then
    add_defines("HENGAM_FONT")
end
set_runtimes(is_mode("debug") and "MTd" or "MT")

if is_mode("release") then
    set_policy("build.optimization.lto", true)
end

option("warnings_as_errors")
    set_default(false)
    set_showmenu(true)
    set_description("Treat compiler warnings as errors (/WX).")
option_end()

target("hengam")
    set_kind("binary")
    add_rules("mode.debug", "mode.release")

    add_files("src/**.cpp")
    remove_files("src/setup/**.cpp")
    add_files("resources/app.rc")

    add_includedirs("src", "src/ui", "src/graphics", "src/taskbar", "src/calendar")
    add_defines("NOMINMAX", "UNICODE", "_UNICODE", "_WIN32_WINNT=0x0A00",
                "NTDDI_VERSION=0x0A000006", "_CRT_SECURE_NO_WARNINGS")

    add_cxflags("/EHsc", "/permissive-", "/Zc:__cplusplus", "/Zc:preprocessor",
                "/wd4100", "/wd4324")
    set_warnings("all", "extra")

    add_options("warnings_as_errors")
    if has_config("warnings_as_errors") then
        add_cxflags("/WX")
    end

    add_ldflags("/SUBSYSTEM:WINDOWS", "/MANIFEST:NO", {force = true})

    add_syslinks("user32", "gdi32", "d2d1", "dwrite", "d3d11", "dxgi", "dcomp",
                 "dwmapi", "shell32", "shlwapi", "ole32", "oleaut32", "uuid",
                 "uiautomationcore", "winhttp", "advapi32", "comctl32")
target_end()

target("setup")
    set_kind("binary")
    set_filename("setup.exe")
    add_rules("mode.debug", "mode.release")

    add_files("src/setup/**.cpp")
    add_files("resources/setup.rc")

    add_includedirs("src/setup")
    add_defines("NOMINMAX", "UNICODE", "_UNICODE", "_WIN32_WINNT=0x0A00",
                "NTDDI_VERSION=0x0A000006", "_CRT_SECURE_NO_WARNINGS")

    add_cxflags("/EHsc", "/permissive-", "/Zc:__cplusplus", "/Zc:preprocessor",
                "/wd4100", "/wd4324")
    set_warnings("all", "extra")

    add_options("warnings_as_errors")
    if has_config("warnings_as_errors") then
        add_cxflags("/WX")
    end

    add_ldflags("/SUBSYSTEM:WINDOWS", "/MANIFEST:NO", {force = true})

    add_syslinks("user32", "gdi32", "shell32", "shlwapi", "ole32",
                 "uuid", "advapi32")

    add_deps("hengam")
    set_default(false)
    add_ldflags("/INCREMENTAL:NO", {force = true})

    -- Refresh the trailer even if only the app changed since the last link.
    after_build(function (target, opt)
        local payload = target:dep("hengam"):targetfile()
        local exe = target:targetfile()
        local magic = "HENGAMPG1"

        local payloaddata = io.readfile(payload, {encoding = "binary"})
        local data = io.readfile(exe, {encoding = "binary"})

        local keep = #data
        if #data >= 17 and data:sub(-17, -9) == magic then
            local size = 0
            for i = 0, 7 do
                size = size + data:byte(#data - 7 + i) * 256 ^ i
            end
            if size <= keep - 17 then
                keep = keep - 17 - size
            end
        end

        local function u64le(n)
            local bytes = {}
            for _ = 1, 8 do
                bytes[#bytes + 1] = string.char(n % 256)
                n = math.floor(n / 256)
            end
            return table.concat(bytes)
        end

        io.writefile(exe,
                     data:sub(1, keep) .. payloaddata .. magic .. u64le(#payloaddata),
                     {encoding = "binary"})
    end)
target_end()
