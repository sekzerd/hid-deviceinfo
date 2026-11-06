# hid-deviceinfo

一款用于查看 USB HID 设备信息的 Windows 小工具，基于 Qt Quick（QML）实现，
界面遵循 Fluent 2 Design System。

| 浅色                         | 深色                              |
| ---------------------------- | --------------------------------- |
| ![浅色主题](img/preview.png) | ![深色主题](img/preview-dark.png) |

## 目录结构

```
hid_deviceinfo.pro         qmake 入口（subdirs）
build.py                   构建脚本（qmake + MSVC + 静态 Qt）
src/
  hid/                     HIDControl 静态库
    device/                设备抽象层：HidDevice / HidEnumerator / HidTypes
    legacy/                旧版命令、配置与工具类（保留兼容）
    third_party/hidapi/    内置 hidapi 实现
  app/                     QML 应用
    main.cpp               程序入口，注册 QML 单例
    AppConfig.*            配置持久化（QSettings）
    HidBackend.*           QML <-> 设备层门面
    DeviceListModel.*      设备列表模型
    qml/main.qml           界面
    qml/theme/Theme.qml    Fluent 2 设计令牌（浅色/深色色阶、字体、圆角、间距）
    qml/Fluent*.qml        Fluent 2 组件（按钮、输入框、卡片、下拉框等）
    qml/ThemeToggle.qml    浅色/深色主题切换按钮
```

## 构建

环境要求：

- Windows + Visual Studio C++ 工具链
- Qt 5.14.2 静态 x86 MSVC 版本（默认路径
  `D:\SDK\Qt\toolchain\qt_5.14.2_static_x86_MSVC2026`）
- Python 3.7+

```bat
python build.py               :: Release
python build.py --clean       :: 清理 build/ 与 output/ 后重新构建
python build.py --jobs 8      :: 并行编译
python build.py --run         :: 构建并运行
```

> 当前安装的 Qt 为 release-only 静态版本，不含 Qt5Cored.lib，因此 Debug
> 版本无法链接；`--debug` 会给出明确提示。

可选参数：

| 参数         | 说明                                                |
| ------------ | --------------------------------------------------- |
| `--qt <dir>` | Qt 安装目录（也可使用环境变量 `QT_DIR`）            |
| `--vs <dir>` | Visual Studio 安装目录（也可使用环境变量 `VS_DIR`） |
| `--arch x86` | MSVC 目标架构，默认 `x86`                           |

产物位置：

- 所有中间文件：`build/<config>/`
- 可执行文件：`output/hid_deviceinfo.exe`（Debug 为 `hid_deviceinfo_d.exe`）
- 静态库：`output/lib/HidControl.lib`（Debug 为 `HidControl_d.lib`）

由于使用静态 Qt，可执行文件不依赖 Qt DLL，可直接分发。

## 界面设计

界面按 Fluent 2 Design System 实现：

- 设计令牌集中在 `src/app/qml/theme/Theme.qml`，同时提供浅色与深色两套
  色彩令牌（品牌色、中性背景/前景/描边色阶、成功/危险色）。
- 全局字体为微软雅黑（`Microsoft YaHei`），采用紧凑字号（正文 12px、
  卡片标题 13px、页面标题 18px）；十六进制数据与设备路径使用 `Consolas`
  等宽字体。
- 控件组件：`FluentButton`（primary/secondary/subtle）、`FluentTextField`、
  `FluentTextArea`、`FluentComboBox`、`FluentCheckBox`、`FluentCard`、
  `FluentBadge`、`ThemeToggle`。
- 控件高度 28px，输入控件聚焦时显示 2px 品牌色底边，悬停时显示 1px
  中性色底边；卡片使用 8px 圆角、1px 描边和轻微投影。
- 窗口默认且最小尺寸为 800×600（可放大），内容超出时页面可滚动。

### 主题

- 首次运行跟随 Windows 的“应用模式”（深色/浅色）。
- 点击右上角的太阳/月亮按钮即可切换，选择会保存到配置文件中。
- 深色模式下同时通过 DWM 接口将 Windows 原生标题栏切换为深色。

### 诊断

```bat
output\hid_deviceinfo.exe --dump-devices
```

以命令行模式列出当前能打开的 HID 设备（VID:PID、接口号、名称、路径），
便于排查设备枚举问题。

## 配置

配置保存在 `QStandardPaths::AppConfigLocation` 指向的 `config.ini`，
首次运行时会自动兼容读取旧版的 `~/sino_timesync.ini`。
其中 `dark_mode` 保存主题选择。
