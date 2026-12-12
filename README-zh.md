# hid-deviceinfo

[English](README.md) · [简体中文](README-zh.md)

一款用于查看 USB HID 设备信息并调试报告收发的 Windows 小工具。

界面由 [KerneTile](https://github.com/Laster-dev/KerneTile)（KerneTile Core + KTUI，
WinUI 3 / Fluent 2 风格的 C++20 声明式 UI 框架）绘制，HID 访问全部走
[hidpp](https://github.com/sekzerd/hidpp)，构建系统为 xmake。

## 功能

- 枚举系统中所有 HID collection，下拉框里按 `VID:PID 产品名 [usagePage:usage] #接口号` 展示。
- 手动重新加载，或按 VID / PID 过滤查找（十六进制，支持 `0x` 前缀）。
- 设备信息：设备路径、VID、PID、产品名、制造商、接口号、bcdDevice、bcdHID、
  usage、usage page、序列号、输入/输出/特性报告长度。
- 数据收发：按 `0A 1B 2C` 形式发送输出报告；读取输入报告，支持「自动读取」后台轮询。
- 收发记录是列表，每条带 `HH:MM:SS.mmm` 时间戳与字节数，最新一条在最上面；一键清空
  接收记录。
- 「保存」把发送与接收记录导出成 txt：纯 ASCII（标签全用英文，方便 grep / diff / 贴 issue），
  文件名带时间，每行是 `yyyy-mm-dd HH:MM:SS.mmm` + 十六进制，正文含版本、设备路径、导出时间
  与 `[sent]` / `[received]` 两个分节，按时间正序。
- 错误、警告与保存结果以 WinUI 悬浮通知（toast）显示在窗口右上角，不占布局、自动消失。
- 浅色/深色主题（首次运行跟随系统深色设置）、中英文界面，均写入配置文件。
- 状态栏左侧「版本更新」：弹窗显示当前版本与 GitHub 上的最新版本（release 与 tag 取较高者），
  有新版本时可以直接打开发布页。
- `--dump-devices`：命令行列出所有 HID collection 后退出，便于排查枚举问题。

## 界面

界面按设计文档 `Untitled.fig`（"10 · 主窗口" 画板 + Colour / Type / Space / Icons 规范板）
还原：客户区 982.7×752 DIP（150% 缩放下即 1474×1128 物理像素；高度等于内容实际高度，
避免状态栏下面留一条空带），页面内边距 12、卡片间距 10、卡片内边距 12，卡片白底 +
1px `#D0D5DB` 描边 + 12 px 圆角，图标为 Lucide 线条图标（24 viewBox、1.5 px 描边、圆头）。

所有间距都是 `src/app/ui_main.cpp` 顶部那组 `kPagePadding / kCardGap / kCardPadding /
kInnerGap / kHeaderPadding / kRowGap / kGridColumnGap / kGridRowGap` 常量，想整体收紧或
放松只改这一处即可（设计稿用的是 16/12 节奏，这里统一收了一档）。数据传输卡片另有一组
`kTransferGap / kSendInputHeight / kSendLogHeight / kReceiveLogHeight /
kTransferHeaderHeight`：两块记录列表能有几行，由它们和窗口高度一起决定。

从上到下五段：

| 区域 | 内容 |
| --- | --- |
| 页头 | 主色方形图标 + 标题/副标题，右侧「已连接」胶囊、语言切换、主题切换 |
| 设备栏 | 设备下拉框、重新加载、VID/PID 过滤框、「查找设备」主按钮 |
| 设备信息 | 刷新时间、设备路径（可一键复制）、4 列 × 3 行字段网格 |
| 数据传输 | 发送/接收双栏：发送侧是输入框 + 字节数 + 发送按钮 + 发送记录，接收侧是记录列表 + 自动读取 + 清空 + 读取；卡片标题右侧「保存」把两份记录导出成 txt |
| 状态栏 | 状态点 + 状态文案，右侧版本号 |

页头左侧与窗口标题栏都使用应用图标 `src/app/icon.ico`（资源 ID `IDI_APPICON`），
任务栏/Alt-Tab 的图标也指向它；图标只在启动时解码一次，页头用 `Image` 画，标题栏用
`titlebar().set_icon_painter()` 画（KerneTile 的标题栏默认画的是框架占位徽标）。

按钮的悬停/按下色全部来自设计 token：主按钮悬停用 `Primary hover`（浅色主题变深、深色
主题变浅）、按下再深一档；次级按钮悬停用 `Surface`。KerneTile 内置 variant 自带一套
WinUI 的悬停色（次级按钮悬停是 #F9F9F9@50%，会把主色按钮洗成白色），所以每个按钮都
显式给了 `hover_color` / `active_color`。

界面（标题、字段名、字段值、设备路径、状态栏、记录）全部可以鼠标选中并 Ctrl+C 复制：
显示文本用的是支持选区的 `TextBlock`，按钮标题仍是不可选中的 `Text`，否则点按钮会变成拉选区。
主题按钮显示「点一下会切到的那个模式」的图标：浅色主题显示月亮，深色主题显示太阳。

配色、字号、间距与圆角全部来自设计文档的 token，浅色与深色两套在
`src/app/ui_main.cpp` 的 `palette()` / `theme()` 里各写一次（`theme()` 同时把这些
颜色灌进 KTUI 主题，让下拉框、输入框、滚动条等原生控件跟着变）。

设计文档里的英文文案按文档要求写成中文；中英文案都在 `resources/i18n/*.txt`。
**改完文案要 `touch src/app/app.rc` 再构建**——资源编译器把两个 txt 以 RCDATA 内嵌，
xmake 不跟踪这条依赖，否则界面会继续显示旧字符串。

## 构建

依赖：

- Windows 10/11 x64
- Visual Studio 2026（MSVC v14.5x）与 Windows SDK
- xmake 2.9+
- git（首次构建时拉取第三方源码）
- python 3（运行 `scripts/fetch-deps.py`）

第三方**包**由 xmake 自己下载，不需要手动准备：`cpp20-http-client 2025.07.24`（版本更新用的
跨平台 HTTP 客户端，有预编译产物）。

```sh
python scripts/fetch-deps.py   # 首次构建前：拉取第三方源码
xmake                          # 配置并编译（Release）
xmake run                      # 运行
xmake f -m debug               # 切换到 Debug
```

`scripts/fetch-deps.py` 会把 `KerneTile v2.7.0` 与 `hidpp v1.0.0` 克隆到
`build/third_party/`，并在每个目录写入 `.fetched-ref`；版本未变时重复执行是空操作，
版本变了会重新克隆。第三方源码**不进入本仓库**（`.gitignore` 忽略了 `build/`），
xmake 在源码缺失时会直接提示先运行该脚本。

产物：`build/bin/hid_deviceinfo.exe`。使用静态 CRT，无 VC++ 运行库依赖。

## 发布

`.github/workflows/release.yml`：推送 `vX.Y.Z` 形式的 tag（或发布 Release、手动 Run
workflow）时把构建派发给远程编译服务器上的 self-hosted runner（标签
`self-hosted / windows / x64`，可用仓库变量 `RUNNER_LABELS` 覆盖）。

- 版本号先写进 `xmake.lua` 与 `resources/i18n/*.txt` 的 `version_label`，保证 exe 自报的
  版本与 release 一致；
- 产物是 `hid-deviceinfo-vX.Y.Z-win64.zip`（exe + README）、
  `hid-deviceinfo-vX.Y.Z-win64.exe` 与 `latest.yml`（版本号 + sha512(base64) / sha256 / size）；
- 三样一起挂到 GitHub Release；即使失败，也能在 Actions 的 artifact 里拿到这些文件。

## 编辑器（clangd）

项目不是 CMake 工程，clangd 需要 xmake 导出的编译数据库，否则所有 `#include "app/..."`、
`#include <ktui/...>` 都解析不到，跳转和补全都失效：

```sh
xmake project -k compile_commands --lsp=clangd build/clangd
```

- 产物是 `build/clangd/compile_commands.json`（141 个 TU，已被 `.gitignore` 忽略）。
  `--lsp=clangd` 让 xmake 把它自己的 include 目录、宏（`_HAS_EXCEPTIONS=0` 等）写成
  clang 可解析的形式，并顺带注入 MSVC 与 Windows SDK 的系统头路径。
- `.clangd` 只做两件事：把 `CompilationDatabase` 指到上面那个目录，以及对齐
  `-fms-compatibility-version`（决定 `_MSC_VER`）。编辑器不需要额外参数，Zed/VS Code
  的 clangd 都会读到项目根的 `.clangd`。
- **改了 `xmake.lua`、增删源文件、切换 debug/release 之后要重跑一次上条命令**，否则
  新文件没有编译命令（跳转失效），旧条目也会指向过期的 `-I`。
- 跳转到别的 `.cpp` 里的定义依赖后台索引，首次打开项目要等索引建完（本机约 1~2 分钟，
  缓存在 `%LOCALAPPDATA%\clangd\index`，之后秒开）。可以拿
  `clangd --check=src/main.cpp` 自检：结尾必须打印 `All checks completed, 0 errors`。

## 目录结构

```
.github/workflows/release.yml  打 tag 触发的发布流水线
xmake.lua                 构建脚本
scripts/fetch-deps.py     从 GitHub 拉取第三方源码到 build/third_party
resources/i18n/en.txt     英文界面文案
resources/i18n/zh.txt     中文界面文案（UTF-8）
src/main.cpp              入口：窗口、--dump-devices、资源初始化
src/hid/hidpp_bridge.h    HID 抽象层对外接口（纯 POD + 状态码）
src/hid/hidpp_bridge.cpp  hidpp 的异常边界，唯一开启 C++ 异常的 TU
src/app/app.h/.cpp        应用状态与行为：枚举、打开设备、I/O 线程、主题、语言
src/app/app_config.h/.cpp 配置持久化（INI）
src/app/i18n.h/.cpp       从 RCDATA 资源加载文案表
src/app/update_check.h/.cpp  版本更新：GitHub release / tag 查询（唯一开异常的第二个 TU）
src/app/ui.h
src/app/ui_main.cpp       KTUI 控件树
src/app/app.rc            图标、版本信息、内嵌 i18n 文本
src/app/icon.ico
```

## 实现要点

**异常边界。** hidpp 用 `hidpp::error` 抛异常表示超时与失败，而 KTUI 要求零异常
（`/EHs-c-`、`_HAS_EXCEPTIONS=0`）。因此 `hidpp_bridge` 是唯一开启异常的翻译单元，
对外只暴露结构体与 `ok / timeout / error` 状态码，UI 层不出现 `try`/`catch`。

编译期所有目标统一使用 `_HAS_EXCEPTIONS=0` 与 `_HAS_STATIC_RTTI=0`：MSVC 的标准库
异常类在两种配置下布局不同，混用会让跨 TU 传递的 `std::system_error` 变成垃圾值。

**数据收发在独立线程。** 设备句柄由一条 I/O 线程独占（设备打开期间常驻）：UI 线程只把
待发送的报告放进队列、按需投递一次读取请求，然后立即返回；I/O 线程先清空写队列，再按
「自动读取」开关以 50 ms 超时读一次，结果用 `Dispatcher::post_task` 回投 UI 线程更新界面。
锁只保护队列与标志位、绝不跨 read/write，所以驱动卡住也不会冻住窗口；关设备或换设备时
先 `stop_io()` join，再 `CloseHandle`。

**界面重建。** 设备列表、语言、主题变化时 `App::rebuild()` 会重建整棵控件树
（延迟到事件处理之后，避免在控件回调里销毁自身）。用户输入与设备信息存在
`ktui::Property` 中，控件树重建不会丢状态；收发记录是 `ktui::ObservableList`，新报告
只让对应那一行重绘，不重建整页。

**文案。** `resources/i18n/*.txt` 由资源编译器以 RCDATA 嵌入，运行时按
`key=value` 解析；缺少的键回退到英文表，因此可先只翻译一部分。

## 配置

`%LOCALAPPDATA%\hid-deviceinfo\config.ini`：

```ini
vid=0x258A
pid=0x0138
write_buffer=01 02 0A
dark_mode=true
language=zh
```

首次运行若不存在该文件，会尝试读取旧版的 `~/sino_timesync.ini`（旧文件里的
`read_buffer` 键会被忽略）。

## 诊断

```bat
build\bin\hid_deviceinfo.exe --dump-devices
```

以 `VID:PID  iface=接口号  产品名  设备路径` 的格式列出所有 HID collection。
该程序是 GUI 子系统，命令会自动附加到调用它的控制台。

## 许可

MIT。第三方库遵循各自许可：KerneTile（MIT）、hidpp（BSD-3-Clause）。
