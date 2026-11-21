#!/usr/bin/env python3
# Downloads the freely distributable build tools from their GitHub releases.
#   python tools/download_tool.py dtk build/tools/dtk.exe --tag v1.8.3

import argparse
import io
import os
import platform
import shutil
import stat
import urllib.request
import zipfile
from pathlib import Path


def system_arch():
    uname = platform.uname()
    system, arch = uname.system.lower(), uname.machine.lower()
    if system == "darwin":
        system = "macos"
    if arch == "amd64":
        arch = "x86_64"
    return system, arch


def binutils_url(tag):
    system, arch = system_arch()
    if system == "macos":
        arch = "universal"
    return f"https://github.com/encounter/gc-wii-binutils/releases/download/{tag}/{system}-{arch}.zip"


def dtk_url(tag):
    system, arch = system_arch()
    suffix = ".exe" if system == "windows" else ""
    return f"https://github.com/encounter/decomp-toolkit/releases/download/{tag}/dtk-{system}-{arch}{suffix}"


def sjiswrap_url(tag):
    # a Windows program; runs under wibo or wine elsewhere
    return f"https://github.com/encounter/sjiswrap/releases/download/{tag}/sjiswrap-windows-x86.exe"


def wibo_url(tag):
    system, arch = system_arch()
    if system == "macos":
        arch = "macos"
    return f"https://github.com/decompals/wibo/releases/download/{tag}/wibo-{arch}"


TOOLS = {"binutils": binutils_url, "dtk": dtk_url, "sjiswrap": sjiswrap_url, "wibo": wibo_url}


def fetch(url, output):
    print(f"Downloading {url} to {output}")
    req = urllib.request.Request(url, headers={"User-Agent": "bw2-build"})
    with urllib.request.urlopen(req) as response:
        if url.endswith(".zip"):
            with zipfile.ZipFile(io.BytesIO(response.read())) as f:
                f.extractall(output)
            for root, _, files in os.walk(output):
                for name in files:
                    os.chmod(os.path.join(root, name), 0o755)
            output.touch()  # newer than this script, so ninja sees it as up to date
        else:
            output.parent.mkdir(parents=True, exist_ok=True)
            with open(output, "wb") as f:
                shutil.copyfileobj(response, f)
            os.chmod(output, os.stat(output).st_mode | stat.S_IEXEC)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("tool", choices=TOOLS)
    parser.add_argument("output", type=Path)
    parser.add_argument("--tag", required=True)
    args = parser.parse_args()
    fetch(TOOLS[args.tool](args.tag), args.output)


if __name__ == "__main__":
    main()
