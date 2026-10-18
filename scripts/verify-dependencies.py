#!/usr/bin/env python3
"""verify-dependencies.py —— 构建环境依赖检查（方案 11.4 发布门槛的本地快速版）。

检查项：CMake、Ninja(可选)、C++ 编译器、pkg-config、GTK4、libadwaita、Python3。
结果只做报告，不修改任何环境。
"""

from __future__ import annotations

import shutil
import subprocess
import sys

CHECKS: list[tuple[str, str]] = [
    ("cmake", "cmake --version"),
    ("ninja (optional)", "ninja --version"),
    ("clang++ (optional)", "clang++ --version"),
    ("g++ (optional)", "g++ --version"),
    ("pkg-config", "pkg-config --version"),
    ("python3", "python3 --version"),
]


def run(cmd: str) -> str | None:
    try:
        out = subprocess.run(cmd.split(), capture_output=True, text=True, timeout=20, check=True)
    except (subprocess.SubprocessError, FileNotFoundError):
        return None
    return out.stdout.splitlines()[0].strip() if out.stdout else "ok"


def pkgmod(mod: str, min_version: str) -> tuple[bool, str]:
    try:
        out = subprocess.run(["pkg-config", "--modversion", mod],
                             capture_output=True, text=True, timeout=20, check=True)
    except (subprocess.SubprocessError, FileNotFoundError):
        return False, "not found"
    version = out.stdout.strip()
    try:
        actual = tuple(int(x) for x in version.split("."))
        minimum = tuple(int(x) for x in min_version.split("."))
    except ValueError:
        return True, version
    return actual >= minimum, version


def main() -> None:
    print("== Jumbotron Browser dependency check ==\n")

    for name, cmd in CHECKS:
        result = run(cmd)
        mark = "OK  " if result else "MISS"
        print(f"[{mark}] {name:<20} {result or '-'}")

    print()
    for mod, min_version in (("gtk4", "4.10"), ("libadwaita-1", "1.4")):
        ok, version = pkgmod(mod, min_version)
        mark = "OK  " if ok else "MISS"
        print(f"[{mark}] {mod:<20} {version} (required >= {min_version})")

    print("\nNote: UI targets are skipped by CMake when GTK4/libadwaita are missing; "
          "core and tests build anywhere with a C++20 toolchain.")

    # 硬性要求：cmake + 至少一个 C++ 编译器 + pkg-config
    hard_missing = [n for n, c in [("cmake", "cmake --version"),
                                   ("pkg-config", "pkg-config --version")] if run(c) is None]
    compilers = [run(c) for c in ("clang++ --version", "g++ --version")]
    if all(c is None for c in compilers):
        hard_missing.append("C++ compiler (clang++ or g++)")

    if hard_missing:
        print(f"\nRESULT: FAIL — missing: {', '.join(hard_missing)}")
        return sys.exit(1)
    print("\nRESULT: OK (core build requirements met)")
    return None


if __name__ == "__main__":
    main()
