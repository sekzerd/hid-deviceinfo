# hid-deviceinfo

一款用于查看 USB HID 设备信息并调试报告收发的 Windows 小工具。

界面由 [KerneTile](https://github.com/Laster-dev/KerneTile)（KerneTile Core + KTUI，
WinUI 3 / Fluent 2 风格的 C++20 声明式 UI 框架）绘制，HID 访问全部走
[hidpp](https://github.com/sekzerd/hidpp)，构建系统为 xmake。

## 功能

- 枚举系统中所有 HID collection，下拉框里按 `VID:PID 产品名 [usagePage:usage] #接口号` 展示。
- 手动重新加载，或按 VID / PID 过滤查找（十六进制，支持 `0x` 前缀）。
- 设备信息：设备路径、VID、PID、产品名、制造商、接口号、bcdDevice、bcdHID、
  usage、usage page、序列号、输入/输出/特性报告长度。
- 数据收发：按 `0A 1B 2C` 形式发送输出报告；读取输入报告并以十六进制逐行追加；
  支持「自动读取」后台轮询。
- 出错时在窗口底部显示可关闭的 InfoBar（错误为红色，无设备等提示为黄色）。
- 浅色/深色主题（首次运行跟随系统深色设置）、中英文界面，均写入配置文件。
- `--dump-devices`：命令行列出所有 HID collection 后退出，便于排查枚举问题。

## 构建

依赖：

- Windows 10/11 x64
- Visual Studio 2026（MSVC v14.5x）与 Windows SDK
- xmake 2.9+
- git（首次构建时拉取第三方源码）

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

## 目录结构

```
xmake.lua                 构建脚本
scripts/fetch-deps.py     从 GitHub 拉取第三方源码到 build/third_party
resources/i18n/en.txt     英文界面文案
resources/i18n/zh.txt     中文界面文案（UTF-8）
src/main.cpp              入口：窗口、--dump-devices、资源初始化
src/hid/hidpp_bridge.h    HID 抽象层对外接口（纯 POD + 状态码）
src/hid/hidpp_bridge.cpp  hidpp 的异常边界，唯一开启 C++ 异常的 TU
src/app/app.h/.cpp        应用状态与行为：枚举、打开设备、读写、主题、语言
src/app/app_config.h/.cpp 配置持久化（INI）
src/app/i18n.h/.cpp       从 RCDATA 资源加载文案表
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

**读取。** 手动读取在 UI 线程以 50 ms 超时调用；「自动读取」起一个后台线程，以
100 ms 超时循环读取，读到数据通过 `Dispatcher::post_task` 回投 UI 线程追加文本，
设备被关闭或出错时线程自行退出。

**界面重建。** 设备列表、语言、主题变化时 `App::rebuild()` 会重建整棵控件树
（延迟到事件处理之后，避免在控件回调里销毁自身）。用户输入与设备信息存在
`ktui::Property` 中，控件树重建不会丢状态。

**文案。** `resources/i18n/*.txt` 由资源编译器以 RCDATA 嵌入，运行时按
`key=value` 解析；缺少的键回退到英文表，因此可先只翻译一部分。

## 配置

`%LOCALAPPDATA%\hid-deviceinfo\config.ini`，键与原 Qt 版本一致：

```ini
vid=0x258A
pid=0x0138
write_buffer=01 02 0A
read_buffer=
dark_mode=true
language=zh
```

首次运行若不存在该文件，会尝试读取旧版的 `~/sino_timesync.ini`。

## 诊断

```bat
build\bin\hid_deviceinfo.exe --dump-devices
```

以 `VID:PID  iface=接口号  产品名  设备路径` 的格式列出所有 HID collection。
该程序是 GUI 子系统，命令会自动附加到调用它的控制台。

## 许可

MIT。第三方库遵循各自许可：KerneTile（MIT）、hidpp（BSD-3-Clause）。
