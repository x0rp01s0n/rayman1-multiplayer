#!/usr/bin/env python3
"""Freezes the setup with PyInstaller around a built game binary and archives it into dist/.
Usage: python installer/package.py .build/bin/rayman1-coop[.exe] [innoextract[.exe]]"""
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys

here = Path(__file__).resolve().parent
root = here.parent
payload = [Path(arg).resolve() for arg in sys.argv[1:]]
dist = root / "dist"
work = root / ".build" / "pyinstaller"
system = {"win32": "windows", "darwin": "macos"}.get(sys.platform, "linux")
arch = {"amd64": "x86_64", "aarch64": "arm64"}.get(platform.machine().lower(), platform.machine().lower())
name = "Rayman 1 Co-op Setup" if system == "macos" else "Rayman1CoopSetup"

shutil.rmtree(work, ignore_errors=True)
sys.path.insert(0, str(here))
import icon
icons = icon.write_icons(work / "icons", name="setup", setup=True)
data_files = [root / "LICENSE", here / "THIRD_PARTY.txt"]
ref_name = os.environ.get("GITHUB_REF_NAME", "").strip()
if ref_name.startswith("v"):
    version_file = work / "version.txt"
    version_file.write_text(f"{ref_name}\n")
    data_files.append(version_file)
subprocess.run([
    sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--windowed",
    "--onedir" if system == "macos" else "--onefile",
    "--name", name,
    *(("--icon", str(icons["ico" if system == "windows" else "icns"])) if system != "linux" else ()),
    *(arg for path in payload for arg in ("--add-binary", f"{path}{os.pathsep}payload")),
    *(arg for path in data_files for arg in ("--add-data", f"{path}{os.pathsep}payload")),
    "--collect-all", "tkinterdnd2",
    "--distpath", str(work / "dist"), "--workpath", str(work / "build"), "--specpath", str(work),
    str(here / "installer.py"),
], check=True)

dist.mkdir(exist_ok=True)
out = dist / f"rayman1-coop-{system}-{arch}"
if system == "windows":
    shutil.copyfile(work / "dist" / f"{name}.exe", f"{out}.exe")
    print(f"{out}.exe")
elif system == "macos":
    subprocess.run(["ditto", "-c", "-k", "--keepParent", work / "dist" / f"{name}.app", f"{out}.zip"], check=True)
    print(f"{out}.zip")
else:
    subprocess.run(["tar", "-czf", f"{out}.tar.gz", "-C", work / "dist", name], check=True)
    print(f"{out}.tar.gz")
