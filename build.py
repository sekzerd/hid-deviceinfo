#!/usr/bin/env python3
"""Build helper for the hid_deviceinfo Qt project.

Layout produced by this script:

    build/<config>/...        all qmake/moc/obj/link intermediates
    output/                   final executable (and the static library)

The project is built with qmake against the static Qt 5.14.2 MSVC x86 kit
installed on this machine. Every path can be overridden from the command
line or through environment variables.

Examples:
    python build.py                 # release build
    python build.py --debug         # debug build
    python build.py --clean         # wipe build/ and output/, then build
    python build.py --jobs 8        # parallel build
"""

from __future__ import annotations

import argparse
import locale
import os
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent
PROJECT_FILE = PROJECT_ROOT / "hid_deviceinfo.pro"
BUILD_ROOT = PROJECT_ROOT / "build"
OUTPUT_ROOT = PROJECT_ROOT / "output"

DEFAULT_QT_DIR = Path(r"D:\SDK\Qt\toolchain\qt_5.14.2_static_x86_MSVC2026")
DEFAULT_VS_DIR = Path(r"D:\SDK\VisualStudio\VS2026C")

TARGET_NAME = "hid_deviceinfo"


class BuildError(RuntimeError):
    """Raised when the build environment or a build step is unusable."""


def log(message: str) -> None:
    print(f"[build] {message}", flush=True)


def resolve_qt_dir(explicit: str | None) -> Path:
    candidates = []
    if explicit:
        candidates.append(Path(explicit))
    if os.environ.get("QT_DIR"):
        candidates.append(Path(os.environ["QT_DIR"]))
    candidates.append(DEFAULT_QT_DIR)

    for candidate in candidates:
        if (candidate / "bin" / "qmake.exe").is_file():
            return candidate
    raise BuildError("找不到 Qt 安装目录，请用 --qt 指定或设置 QT_DIR 环境变量。")


def resolve_vs_dir(explicit: str | None) -> Path:
    candidates = []
    if explicit:
        candidates.append(Path(explicit))
    if os.environ.get("VS_DIR"):
        candidates.append(Path(os.environ["VS_DIR"]))
    candidates.append(DEFAULT_VS_DIR)

    for candidate in candidates:
        if (candidate / "VC" / "Auxiliary" / "Build" / "vcvarsall.bat").is_file():
            return candidate

    vswhere = (
        Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
        / "Microsoft Visual Studio"
        / "Installer"
        / "vswhere.exe"
    )
    if vswhere.is_file():
        result = subprocess.run(
            [
                str(vswhere),
                "-latest",
                "-products",
                "*",
                "-property",
                "installationPath",
            ],
            capture_output=True,
            text=True,
        )
        for line in result.stdout.splitlines():
            candidate = Path(line.strip())
            if (candidate / "VC" / "Auxiliary" / "Build" / "vcvarsall.bat").is_file():
                return candidate

    raise BuildError("找不到 Visual Studio，请用 --vs 指定或设置 VS_DIR 环境变量。")


def msvc_environment(vs_dir: Path, arch: str) -> dict[str, str]:
    """Returns the environment produced by vcvarsall.bat for *arch*."""
    vcvars = vs_dir / "VC" / "Auxiliary" / "Build" / "vcvarsall.bat"
    if not vcvars.is_file():
        raise BuildError(f"找不到 vcvarsall.bat：{vcvars}")

    command = f'call "{vcvars}" {arch} >nul && set'
    result = subprocess.run(
        command,
        shell=True,
        capture_output=True,
        text=True,
        encoding=locale.getpreferredencoding(False),
        errors="replace",
    )
    if result.returncode != 0:
        raise BuildError(
            "初始化 MSVC 环境失败：\n" + (result.stderr or result.stdout).strip()
        )

    environment: dict[str, str] = {}
    for line in result.stdout.splitlines():
        if "=" not in line:
            continue
        key, _, value = line.partition("=")
        if key:
            environment[key] = value

    if not any(key.upper() == "VCINSTALLDIR" for key in environment):
        raise BuildError("初始化 MSVC 环境失败：vcvarsall.bat 没有生效。")
    return environment


def find_build_tool(environment: dict[str, str]) -> Path:
    search_path = environment.get("PATH") or environment.get("Path")

    jom = shutil.which("jom", path=search_path) or shutil.which("jom")
    if jom:
        return Path(jom)

    nmake = shutil.which("nmake", path=search_path)
    if nmake:
        return Path(nmake)

    raise BuildError("找不到 jom 或 nmake，请确认已安装 Visual Studio C++ 工具链。")


def run(command: list[str], cwd: Path, environment: dict[str, str]) -> None:
    log("运行：" + subprocess.list2cmdline([str(part) for part in command]))
    subprocess.run(
        [str(part) for part in command],
        cwd=str(cwd),
        env=environment,
        check=True,
    )


def clean() -> None:
    for path in (BUILD_ROOT, OUTPUT_ROOT):
        if path.exists():
            log(f"删除 {path.relative_to(PROJECT_ROOT)}")
            shutil.rmtree(path)


def build(args: argparse.Namespace) -> Path:
    if not PROJECT_FILE.is_file():
        raise BuildError(f"找不到工程文件：{PROJECT_FILE}")

    qt_dir = resolve_qt_dir(args.qt)
    vs_dir = resolve_vs_dir(args.vs)
    qmake = qt_dir / "bin" / "qmake.exe"

    if args.debug and not (qt_dir / "lib" / "Qt5Cored.lib").is_file():
        raise BuildError(
            f"{qt_dir} 是 release-only 的静态 Qt（缺少 Qt5Cored.lib），"
            "无法构建 Debug 版本；请直接运行 python build.py。"
        )

    environment = msvc_environment(vs_dir, args.arch)
    make_tool = find_build_tool(environment)

    build_dir = BUILD_ROOT / args.config
    build_dir.mkdir(parents=True, exist_ok=True)

    log(f"Qt：{qt_dir}")
    log(f"MSVC：{vs_dir} ({args.arch})")
    log(f"构建目录：{build_dir.relative_to(PROJECT_ROOT)}")

    qmake_args = [
        str(qmake),
        str(PROJECT_FILE),
        "-spec",
        "win32-msvc",
        f"CONFIG+={args.config}",
        f"CONFIG-={'debug' if args.config == 'release' else 'release'}",
    ]
    run(qmake_args, build_dir, environment)

    make_args = [str(make_tool)]
    if make_tool.name.lower().startswith("jom"):
        make_args += ["-j", str(args.jobs)]
    run(make_args, build_dir, environment)

    executable = OUTPUT_ROOT / f"{TARGET_NAME}{'_d' if args.debug else ''}.exe"
    if not executable.is_file():
        raise BuildError(f"构建完成但找不到可执行文件：{executable}")
    return executable


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="构建 hid_deviceinfo（qmake + MSVC + 静态 Qt 5.14.2）",
    )
    parser.add_argument("--debug", action="store_true", help="构建 Debug 版本")
    parser.add_argument(
        "--clean", action="store_true", help="构建前删除 build/ 与 output/"
    )
    parser.add_argument("--qt", help="Qt 安装目录（包含 bin/qmake.exe）")
    parser.add_argument("--vs", help="Visual Studio 安装目录")
    parser.add_argument(
        "--arch", default="x86", help="MSVC 目标架构（默认 x86，与静态 Qt 匹配）"
    )
    parser.add_argument(
        "--jobs", type=int, default=os.cpu_count() or 4, help="并行任务数"
    )
    parser.add_argument("--run", action="store_true", help="构建成功后启动程序")
    args = parser.parse_args()
    args.config = "debug" if args.debug else "release"
    return args


def main() -> int:
    args = parse_args()

    if os.name != "nt":
        print("[build] 该脚本需要在 Windows 上运行。", file=sys.stderr)
        return 2

    try:
        if args.clean:
            clean()
        executable = build(args)
    except BuildError as error:
        print(f"[build] 错误：{error}", file=sys.stderr)
        return 1
    except subprocess.CalledProcessError as error:
        print(f"[build] 命令执行失败（退出码 {error.returncode}）", file=sys.stderr)
        return error.returncode or 1

    size = executable.stat().st_size / (1024 * 1024)
    log(f"构建成功：{executable.relative_to(PROJECT_ROOT)} ({size:.1f} MiB)")

    if args.run:
        log("启动程序…")
        subprocess.run([str(executable)], cwd=str(OUTPUT_ROOT), check=False)

    return 0


if __name__ == "__main__":
    sys.exit(main())
