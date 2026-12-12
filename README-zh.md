# hid-deviceinfo

[English](README.md) · [简体中文](README-zh.md)

[![ci](https://github.com/sekzerd/hid-deviceinfo/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/sekzerd/hid-deviceinfo/actions/workflows/ci.yml)

一个免安装的 Windows 小工具：查看 USB HID 设备信息，调试报告收发。

![主窗口](img/preview.png)

## 功能

- 列出系统里所有 HID collection，可按 VID / PID 过滤。
- 显示完整设备信息：设备路径、VID/PID、产品名、制造商、序列号、usage page、报告长度等。
- 发送输出报告（十六进制，如 `01 02 0A`）。
- 读取输入报告：按一次读一条，或勾选「自动读取」持续读取。
- 收发记录带时间戳，可清空接收记录，也可把两个方向一起导出成纯文本。
- 浅色 / 深色主题，中文 / 英文界面。
- 状态栏可以检查 GitHub 上的新版本。
- 单个 exe，免安装，不需要额外运行库。

## 下载

到 [Releases](https://github.com/sekzerd/hid-deviceinfo/releases) 下载
`hid-deviceinfo-vX.Y.Z-win64.exe`（或 `.zip`）。支持 Windows 10/11 x64。

## 使用

1. 下拉框选设备。想缩小范围就填 VID / PID（十六进制，`0x` 可省略）后点「查找设备」。
2. **发送**：填要写的字节（如 `01 02 0A`），点「发送」。
3. **接收**：点「读取」读一条；勾选「自动读取」则后台持续读取。
4. **保存**：把发送和接收记录导出成 `.txt`，一条一行：
   `2026-12-12 11:52:03.123  01 02 0A`。
5. **版本更新**（状态栏版本号左边）：显示当前版本与 GitHub 上的最新版本。

设置（上次的 VID/PID、主题、语言）保存在 `%LOCALAPPDATA%\hid-deviceinfo\config.ini`。

## 从源码构建

需要带 C++ 工作负载的 Visual Studio、xmake 2.9+、git、python 3。

```sh
python scripts/fetch-deps.py   # 首次：拉取固定版本的第三方源码
xmake                          # 配置并编译
xmake run                      # 运行
```

产物在 `build/bin/hid_deviceinfo.exe`。

## 发布

推送 `vX.Y.Z` 标签后自动编译，把该版本号写进 exe（工程版本、版本资源、界面版本号），
并把 `hid-deviceinfo-vX.Y.Z-win64.zip`、单独的 `.exe`、`latest.yml` 和
`SHA256SUMS.txt` 发布到 releases 页面：

```sh
git tag v0.2.2
git push origin v0.2.2
```

默认在 GitHub 托管的 Windows runner 上编译；如果要用自建机器，把仓库变量
`RUNNER_LABELS` 设成标签的 JSON 数组即可。

## 许可

MIT。第三方组件遵循各自许可：KerneTile（MIT）、hidpp（BSD-3-Clause）、
cpp20-http-client（MIT）。
