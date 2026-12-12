-- xmake build script for hid-deviceinfo.
--
--   xmake                 build the app (release, MSVC x64)
--   xmake f -m debug      configure a debug build
--   xmake run             run the app
--   xmake run hid_deviceinfo --dump-devices
--
-- The two third party libraries are not vendored: they are cloned from GitHub
-- into build/third_party on the first configure and reused afterwards.
-- resources/i18n/*.txt hold the UI strings and are embedded by the resource
-- compiler, so the executable stays self contained.
set_project("hid-deviceinfo")
set_version("0.2.2")
set_xmakever("2.9.0")
set_languages("cxx20")
set_encodings("utf-8")
set_license("MIT")
set_allowedplats("windows")
set_allowedarchs("x64")
set_runtimes("MT")

add_rules("mode.debug", "mode.release")

-- ============================================================================
-- Third party sources (fetched, never committed)
-- ============================================================================

-- The sources are not vendored: scripts/fetch-deps.py clones them from
-- GitHub into build/third_party (git-ignored) and records the revision.
local KERNETILE_REF = "v2.7.0"
local HIDPP_REF = "v1.0.0"

-- The update check talks to the GitHub API through a portable HTTP client; the
-- package is fetched by xmake (xrepo) instead of being vendored.
add_requires("cpp20-http-client 2025.07.24")

local third_party_root = path.join(os.projectdir(), "build", "third_party")
local KERNETILE = path.join(third_party_root, "KerneTile")
local HIDPP = path.join(third_party_root, "hidpp")

if not os.isdir(path.join(KERNETILE, "core")) or not os.isdir(path.join(HIDPP, "src")) then
    raise("third party sources are missing.\n" ..
          "Run: python scripts/fetch-deps.py\n" ..
          "(it clones KerneTile %s and hidpp %s into build/third_party)", KERNETILE_REF,
          HIDPP_REF)
end

local KT_CORE = path.join(KERNETILE, "core")
local KTUI = path.join(KERNETILE, "KTUI")

-- ============================================================================
-- KerneTile core: tile binning, HAL, text, fx, input, platform, CPU raster
-- ============================================================================

-- KerneTile and KTUI are built the way their own CMake build does it: no
-- exceptions, no RTTI, static CRT, UTF-8 sources.
local function kerne_flags()
    set_exceptions("none")
    add_defines("_HAS_EXCEPTIONS=0", "_HAS_STATIC_RTTI=0", "_CRT_SECURE_NO_WARNINGS")
    add_cxflags("/utf-8", "/GR-", "/bigobj")
    add_cxflags("/W0")
end

target("kernetile")
    set_kind("static")
    set_default(false)
    add_files(
        path.join(KT_CORE, "src/tile/*.cpp"),
        path.join(KT_CORE, "src/fx/*.cpp"),
        path.join(KT_CORE, "src/input/*.cpp"),
        path.join(KT_CORE, "src/platform/*.cpp"),
        path.join(KT_CORE, "src/cpu/*.cpp"),
        path.join(KT_CORE, "src/text/shared_text_engine.cpp"),
        path.join(KT_CORE, "src/text/dwrite_text_engine.cpp"),
        path.join(KT_CORE, "src/hal/null/null_device.cpp"),
        path.join(KT_CORE, "src/compute/ui_compute_null.cpp"),
        path.join(KT_CORE, "src/renderer.cpp"))
    add_includedirs(
        path.join(KT_CORE, "include"),
        path.join(KT_CORE, "src/hal/null"),
        path.join(KT_CORE, "src/text"),
        path.join(KT_CORE, "src/fx"),
        path.join(KT_CORE, "src/input"),
        path.join(KT_CORE, "src/platform"),
        path.join(KT_CORE, "src/cpu"),
        {public = true})
    -- Pure GDI backend: no DirectX, no shader build step, a few hundred KB.
    add_defines("KERNETILE_PURE_GDI=1", {public = true})
    add_syslinks("gdi32", "user32", "ole32", "shell32", "advapi32")
    kerne_flags()
target_end()

target("ktui")
    set_kind("static")
    set_default(false)
    add_deps("kernetile")
    add_files(
        path.join(KTUI, "src/pal/headless_backend.cpp"),
        path.join(KTUI, "src/pal/platform_backend.cpp"),
        path.join(KTUI, "src/pal/win32_backend.cpp"),
        path.join(KTUI, "src/pal/win32_uia.cpp"),
        path.join(KTUI, "src/pal/file_dialog.cpp"),
        path.join(KTUI, "src/pal/mica_wallpaper.cpp"),
        path.join(KTUI, "src/app/*.cpp"),
        path.join(KTUI, "src/presentation/svg_engine.cpp"),
        path.join(KTUI, "src/presentation/image_decoder.cpp"),
        path.join(KTUI, "src/widgets/**.cpp"))
    add_includedirs(
        path.join(KTUI, "include"),
        path.join(KTUI, "src"),
        path.join(KTUI, "third_party/nanosvg"),
        path.join(KTUI, "third_party/stb"),
        {public = true})
    add_syslinks("user32", "gdi32", "imm32", "ole32", "oleaut32", "shell32",
                 "dwmapi", "advapi32", "uxtheme")
    kerne_flags()
target_end()

-- ============================================================================
-- hidpp: the HID library (OS HID stack, no third party dependency)
-- ============================================================================

-- hidpp reports failures by throwing hidpp::error, so exceptions stay on.
-- Everything else in the image uses the zero-exception STL configuration, and
-- MSVC's exception classes differ between the two, so hidpp and the bridge are
-- compiled with the same _HAS_EXCEPTIONS/_HAS_STATIC_RTTI defines as the app.
target("hidpp")
    set_kind("static")
    set_default(false)
    set_exceptions("cxx")
    add_files(
        path.join(HIDPP, "src/core.cpp"),
        path.join(HIDPP, "src/common/*.cpp"),
        path.join(HIDPP, "src/win/*.cpp"))
    add_includedirs(path.join(HIDPP, "include"), {public = true})
    add_defines("WIN32_LEAN_AND_MEAN", "NOMINMAX", "UNICODE", "_UNICODE")
    add_defines("_HAS_EXCEPTIONS=0", "_HAS_STATIC_RTTI=0", "_CRT_SECURE_NO_WARNINGS")
    add_syslinks("setupapi", "hid", "cfgmgr32", "advapi32")
    add_cxflags("/utf-8", "/bigobj", "/W0", "/GR-")
target_end()

-- ============================================================================
-- hidpp_bridge: turns the throwing hidpp API into plain status codes
-- ============================================================================

target("hidpp_bridge")
    set_kind("static")
    add_deps("hidpp")
    set_exceptions("cxx")
    add_files("src/hid/hidpp_bridge.cpp")
    add_includedirs("src", {public = true})
    add_defines("_HAS_EXCEPTIONS=0", "_HAS_STATIC_RTTI=0", "_CRT_SECURE_NO_WARNINGS")
    add_cxflags("/utf-8", "/bigobj", "/W3", "/GR-")
target_end()

-- ============================================================================
-- update_check: GitHub release lookup
-- ============================================================================

-- cpp20-http-client reports failures by throwing, so this translation unit is the
-- second (and last) one built with exceptions on; everything it returns to the UI
-- is plain data.
target("update_check")
    set_kind("static")
    set_exceptions("cxx")
    add_packages("cpp20-http-client", {public = true})
    add_files("src/app/update_check.cpp")
    add_includedirs("src", {public = true})
    add_defines("_HAS_EXCEPTIONS=0", "_HAS_STATIC_RTTI=0", "_CRT_SECURE_NO_WARNINGS")
    add_cxflags("/utf-8", "/bigobj", "/W3", "/GR-")
target_end()

-- ============================================================================
-- The application
-- ============================================================================

target("hid_deviceinfo")
    set_kind("binary")
    add_deps("ktui", "hidpp_bridge", "update_check")
    add_files(
        "src/main.cpp",
        "src/app/*.cpp",
        "src/app/app.rc")
    -- built by the update_check target, which needs exceptions enabled
    remove_files("src/app/update_check.cpp")
    add_includedirs("src", {public = true})
    add_defines("_HAS_EXCEPTIONS=0", "_HAS_STATIC_RTTI=0", "NOMINMAX", "WIN32_LEAN_AND_MEAN")
    set_exceptions("none")
    add_cxflags("/utf-8", "/GR-", "/bigobj", "/W3")
    add_syslinks("user32", "gdi32", "imm32", "ole32", "oleaut32", "shell32",
                 "dwmapi", "setupapi", "hid", "cfgmgr32", "advapi32")
    -- GUI subsystem, but main() as entry point so the console diagnostic
    -- (--dump-devices) can attach to a parent console when asked.
    add_ldflags("/SUBSYSTEM:WINDOWS", "/ENTRY:mainCRTStartup", {force = true})
    set_targetdir("build/bin")
    set_rundir("build/bin")
target_end()
