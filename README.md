# hid-deviceinfo

[English](README.md) · [简体中文](README-zh.md)

A small Windows tool for inspecting USB HID devices and debugging report transfers.

The UI is drawn with [KerneTile](https://github.com/Laster-dev/KerneTile) (KerneTile Core +
KTUI, a C++20 declarative UI framework in the WinUI 3 / Fluent 2 style), all HID access goes
through [hidpp](https://github.com/sekzerd/hidpp), and the build system is xmake.

## Features

- Enumerates every HID collection on the system; the picker shows
  `VID:PID product [usagePage:usage] #interface`.
- Reload on demand, or filter by VID / PID (hex, optional `0x` prefix).
- Device info: device path, VID, PID, product, manufacturer, interface number, bcdDevice,
  bcdHID, usage, usage page, serial number, input/output/feature report lengths.
- Transfers: send output reports as `0A 1B 2C`; read input reports, with background
  polling behind the "auto read" switch.
- Both directions are lists: every entry carries an `HH:MM:SS.mmm` timestamp and its byte
  count, newest first, and the receive log clears with one click.
- "Save" exports both logs to a txt file: plain ASCII with English labels (easy to grep,
  diff or paste into an issue), a timestamped file name, one line per report as
  `yyyy-mm-dd HH:MM:SS.mmm` plus the hex bytes, and a header with the version, device path
  and export time followed by `[sent]` / `[received]` sections, oldest entry first.
- Errors, warnings and save results appear as WinUI toasts in the top right corner of the
  window, floating above the page and disappearing on their own.
- Light/dark theme (follows the system dark-mode setting on first run) and English/Chinese
  UI; both are persisted.
- "Updates" next to the version in the status bar: a dialog shows the version this build
  reports and the newest version on GitHub (the higher of the published release and the
  newest tag), with a button that opens the release page when something is newer.
- `--dump-devices`: prints every HID collection and exits, which makes enumeration
  problems easy to diagnose.

## UI

The layout follows the design document `Untitled.fig` (frame "10 · 主窗口" plus the Colour /
Type / Space / Icons reference boards): a 982.7×752 DIP client area (1474×1128 physical
pixels at 150%; the height equals the actual content height so the status bar does not leave
an empty strip below), 12 px page padding, 10 px between cards, 12 px card padding, white
cards with a 1 px `#D0D5DB` border and a 12 px radius, and Lucide outline icons (24 viewBox,
1.5 px stroke, round caps).

All spacing lives in the `kPagePadding / kCardGap / kCardPadding / kInnerGap /
kHeaderPadding / kRowGap / kGridColumnGap / kGridRowGap` constants at the top of
`src/app/ui_main.cpp`; tightening or loosening the whole page means editing that one place
(the design document uses a 16/12 rhythm, dialled one step tighter here). The transfer card
has its own group, `kTransferGap / kSendInputHeight / kSendLogHeight / kReceiveLogHeight /
kTransferHeaderHeight`, which together with the window height decides how many log rows fit.

Five bands, top to bottom:

| Band | Content |
| --- | --- |
| Header | Accent square icon, title/subtitle; on the right the "connected" pill, the language picker and the theme toggle |
| Device bar | Device picker, reload, VID/PID filter boxes, primary "Find device" button |
| Device info | Refresh time, device path (one-click copy), 4 × 3 field grid |
| Transfers | Two columns: on the left the send box, byte count, send button and send log; on the right the receive log with auto-read, clear and read; "Save" in the card header exports both logs to txt |
| Status bar | Status dot and text on the left, version label on the right |

Both the header logo and the title bar use the application icon `src/app/icon.ico`
(resource id `IDI_APPICON`), which also feeds the taskbar / Alt-Tab icon. The icon is decoded
once at startup: the header draws it with an `Image`, the title bar with
`titlebar().set_icon_painter()` (KerneTile's title bar draws its own placeholder emblem by
default).

Button hover and pressed colours come from the design tokens: primary buttons hover with
`Primary hover` (darker in the light theme, lighter in the dark one) and press one step
further; secondary buttons hover with `Surface`. KerneTile's built-in variants carry their
own WinUI hover tints (the standard variant hovers to `#F9F9F9` at 50%, which washes a
primary button out to white), so every button sets `hover_color` / `active_color`
explicitly.

Everything on the page (titles, field names and values, device path, status bar, log entries)
can be selected with the mouse and copied with Ctrl+C: display text is a selectable
`TextBlock`, while button captions stay non-selectable `Text` so pressing a button does not
start a text selection. The theme button shows the mode a click would switch to: a moon in
the light theme, a sun in the dark one.

Colours, font sizes, spacing and radii all come from the design tokens, spelled out once for
each theme in `palette()` / `theme()` in `src/app/ui_main.cpp` (`theme()` also feeds these
colours into the KTUI theme so pickers, text boxes and scrollbars follow along).

The English copy in the design document is written in Chinese as the document asks; both
languages live in `resources/i18n/*.txt`. **After editing those files, `touch src/app/app.rc`
before building** - the resource compiler embeds both tables as RCDATA and xmake does not
track that dependency, so the UI would otherwise keep showing the old strings.

## Building

Requirements:

- Windows 10/11 x64
- Visual Studio 2026 (MSVC v14.5x) and the Windows SDK
- xmake 2.9+
- git (the first build fetches the third party sources)
- python 3 (to run `scripts/fetch-deps.py`)

Third party **packages** are downloaded by xmake itself, nothing to prepare by hand:
`cpp20-http-client 2025.07.24` (the portable HTTP client behind the update check, ships
prebuilt artifacts).

```sh
python scripts/fetch-deps.py   # once, before the first build: fetch third party sources
xmake                          # configure and build (Release)
xmake run                      # run
xmake f -m debug               # switch to Debug
```

`scripts/fetch-deps.py` clones `KerneTile v2.7.0` and `hidpp v1.0.0` into `build/third_party/`
and writes a `.fetched-ref` in each directory; running it again with unchanged versions is a
no-op, a version change re-clones. The third party sources are **not** vendored (`.gitignore`
covers `build/`); xmake tells you to run the script when they are missing.

Output: `build/bin/hid_deviceinfo.exe`. Static CRT, so there is no VC++ runtime dependency.

## Releases

`.github/workflows/release.yml` dispatches the build to a self-hosted runner on the remote
build server (labels `self-hosted / windows / x64`, overridable with the `RUNNER_LABELS`
repository variable) when a `vX.Y.Z` tag is pushed, a release is published, or the workflow is
run by hand.

- The tag version is stamped into `xmake.lua` and into `version_label` in
  `resources/i18n/*.txt`, so the exe reports the same version as the release.
- Artifacts: `hid-deviceinfo-vX.Y.Z-win64.zip` (exe + README),
  `hid-deviceinfo-vX.Y.Z-win64.exe` and `latest.yml` (version + sha512(base64) / sha256 / size).
- All three are attached to the GitHub release; if anything fails they are still available as
  an Actions artifact.

## Editor (clangd)

The project is not a CMake project, so clangd needs the compilation database xmake can
export; without it every `#include "app/..."` and `#include <ktui/...>` fails to resolve and
go-to-definition / completion stop working:

```sh
xmake project -k compile_commands --lsp=clangd build/clangd
```

- The output is `build/clangd/compile_commands.json` (141 TUs, ignored by `.gitignore`).
  `--lsp=clangd` makes xmake write its own include directories and defines
  (`_HAS_EXCEPTIONS=0` and friends) in a form clang can parse, and injects the MSVC and
  Windows SDK system header paths while it is at it.
- `.clangd` only does two things: point `CompilationDatabase` at that directory and align
  `-fms-compatibility-version` (which decides `_MSC_VER`). No extra editor arguments are
  needed; the clangd in Zed/VS Code picks up the `.clangd` at the project root.
- **Re-run the command above after changing `xmake.lua`, adding or removing sources, or
  switching debug/release**, otherwise new files have no compile command (no navigation) and
  old entries point at stale `-I` paths.
- Cross-file go-to-definition relies on the background index; the first open of the project
  waits for it to build (about 1-2 minutes here, cached in `%LOCALAPPDATA%\clangd\index`,
  instant afterwards). `clangd --check=src/main.cpp` is a quick self-test: it must end with
  `All checks completed, 0 errors`.

## Layout

```
.github/workflows/release.yml  tag triggered release pipeline
xmake.lua                 build script
scripts/fetch-deps.py     clones the third party sources into build/third_party
resources/i18n/en.txt     English UI strings
resources/i18n/zh.txt     Chinese UI strings (UTF-8)
src/main.cpp              entry point: window, --dump-devices, resource init
src/hid/hidpp_bridge.h    HID abstraction the UI sees (plain POD + status codes)
src/hid/hidpp_bridge.cpp  the hidpp exception boundary, the only TU with C++ exceptions
src/app/app.h/.cpp        app state and behaviour: enumerate, open, I/O thread, theme, language
src/app/app_config.h/.cpp INI configuration
src/app/i18n.h/.cpp       loads the string tables from RCDATA
src/app/update_check.h/.cpp  update check: GitHub release / tag lookup (second TU with exceptions)
src/app/ui.h
src/app/ui_main.cpp       the KTUI widget tree
src/app/app.rc            icon, version info, embedded i18n tables
src/app/icon.ico
```

## Implementation notes

**Exception boundary.** hidpp reports timeouts and failures by throwing `hidpp::error`, while
KTUI requires exceptions off (`/EHs-c-`, `_HAS_EXCEPTIONS=0`). `hidpp_bridge` is therefore the
only translation unit built with exceptions on; it exposes plain structs and
`ok / timeout / error` status codes, and no `try`/`catch` ever appears in the UI layer.

Every target is compiled with the same `_HAS_EXCEPTIONS=0` and `_HAS_STATIC_RTTI=0`: MSVC's
standard library exception classes have different layouts under the two configurations, and
mixing them turns a `std::system_error` crossing a TU boundary into garbage.

**Transfers run on their own thread.** One I/O thread owns the device handle for as long as the
device is open: the UI thread only appends the report it wants to send to a queue or posts a
single read request, then returns immediately. The I/O thread drains the write queue first and
then, while auto-read is on, reads once with a 50 ms timeout; results go back to the UI thread
through `Dispatcher::post_task`. The mutex only guards the queue and the flags and is never
held across a read or a write, so a stalled driver cannot freeze the window; closing or
switching devices calls `stop_io()` (join) before `CloseHandle`.

**Rebuilds.** Changing the device list, the language or the theme calls `App::rebuild()`, which
replaces the whole widget tree (deferred until after the event handler, so a control never
destroys itself inside its own callback). User input and device info live in `ktui::Property`
objects, so a rebuild loses no state; the transfer logs are `ktui::ObservableList`s, so a new
report repaints just its own row instead of the whole page.

**Strings.** `resources/i18n/*.txt` are embedded as RCDATA and parsed as `key=value` at
runtime; a missing key falls back to the English table, so partial translations are fine.

## Configuration

`%LOCALAPPDATA%\hid-deviceinfo\config.ini`:

```ini
vid=0x258A
pid=0x0138
write_buffer=01 02 0A
dark_mode=true
language=zh
```

When the file does not exist yet, the old Qt build's `~/sino_timesync.ini` is tried (a
`read_buffer` key in it is ignored).

## Diagnostics

```bat
build\bin\hid_deviceinfo.exe --dump-devices
```

Prints every HID collection as `VID:PID  iface=<n>  <product>  <device path>`. The exe is a
GUI subsystem binary, so the command attaches to the console that invoked it.

## License

MIT. Third party libraries keep their own licenses: KerneTile (MIT), hidpp (BSD-3-Clause).
