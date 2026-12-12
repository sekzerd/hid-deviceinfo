# hid-deviceinfo

[English](README.md) · [简体中文](README-zh.md)

[![ci](https://github.com/sekzerd/hid-deviceinfo/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/sekzerd/hid-deviceinfo/actions/workflows/ci.yml)

A small, portable Windows tool for inspecting USB HID devices and testing report transfers.

![Main window](img/preview.png)

## Features

- Lists every HID collection; filter by VID / PID to narrow it down.
- Shows the full device descriptor: path, VID/PID, product, manufacturer, serial number,
  usage page, report lengths and more.
- Sends output reports written as hex (`01 02 0A`).
- Reads input reports on demand, or continuously with **Auto read**.
- Keep a timestamped log of both directions, clear the receive log, and export everything
  to a plain-text file.
- Light and dark theme, English and Chinese UI.
- Checks GitHub for a newer release from the status bar.
- Single exe, no installer and no runtime to install.

## Download

Grab `hid-deviceinfo-vX.Y.Z-win64.exe` (or the `.zip`) from the
[releases page](https://github.com/sekzerd/hid-deviceinfo/releases). Windows 10/11 x64.

## Usage

1. Pick a device from the dropdown. To narrow the list, type the VID / PID (hex, `0x` is
   optional) and press **Find device**.
2. **Send**: type the bytes you want to write, e.g. `01 02 0A`, then press **Send**.
3. **Read**: press **Read** for a single report, or tick **Auto read** to keep reading in
   the background.
4. **Save**: exports the send and receive logs to a `.txt` file, one line per report:
   `2026-12-12 11:52:03.123  01 02 0A`.
5. **Updates** (next to the version in the status bar) shows this build's version next to
   the newest one published on GitHub.

Settings (last device filter, theme, language) are remembered in
`%LOCALAPPDATA%\hid-deviceinfo\config.ini`.

## Build from source

Needs Visual Studio with the C++ workload, xmake 2.9+, git and python 3.

```sh
python scripts/fetch-deps.py   # once: fetch the pinned third party sources
xmake                          # configure and build
xmake run                      # start the app
```

The executable lands in `build/bin/hid_deviceinfo.exe`.

## Release

Pushing a `vX.Y.Z` tag builds, stamps that version into the exe (project version, version
resource, UI label) and publishes an `hid-deviceinfo-vX.Y.Z-win64.zip`, the bare `.exe`,
`latest.yml` and `SHA256SUMS.txt` on the releases page:

```sh
git tag v0.2.2
git push origin v0.2.2
```

The build runs on a GitHub-hosted Windows runner; set the `RUNNER_LABELS` repository
variable to a JSON label array to use a self-hosted machine instead.

## License

MIT. Third party components keep their own licenses: KerneTile (MIT), hidpp (BSD-3-Clause),
cpp20-http-client (MIT).
