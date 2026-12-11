#!/usr/bin/env python3
"""Build the host preview: the firmware's own panel code, rendering to an image.

    python3 tools/preview/build.py            # both resolutions
    python3 tools/preview/build.py --res 480  # just one

Produces tools/preview/build/preview320 and preview480. Building both is also the layout
gate: every static_assert in the panels is evaluated against each screen size, so a
480 layout that does not fit fails here rather than on the board.
"""

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
HOST = ROOT / "tools" / "preview" / "host"
BUILD = ROOT / "tools" / "preview" / "build"
ANN = ROOT / "Annunciator"

# The aircraft folders under Annunciator/, each holding one folder per panel. Their sources
# and include paths are found rather than listed, so a new panel builds here as it does in
# PlatformIO, whose build_src_filter takes the whole tree.
AIRCRAFT = ["B737", "A320"]
PANEL_DIRS = sorted(d for a in AIRCRAFT if (ANN / a).is_dir()
                    for d in (ANN / a).iterdir() if d.is_dir())

SOURCES = [
    HOST / "main.cpp",
    HOST / "HostGfx.cpp",
    HOST / "HostStubs.cpp",
    ANN / "PanelGfx.cpp",
    ANN / "Theme.cpp",
    ANN / "LampPanel.cpp",
    ANN / "TouchZones.cpp",
    *[cpp for d in PANEL_DIRS for cpp in sorted(d.glob("*.cpp"))],
    # each aircraft's own sources beside its panels: its demo scenes
    *[cpp for a in AIRCRAFT if (ANN / a).is_dir() for cpp in sorted((ANN / a).glob("*.cpp"))],
    ANN / "Splash" / "Splash.cpp",
    ANN / "Panels.cpp",
    ANN / "Demo" / "Demo.cpp",
]

INCLUDES = [HOST, HOST / "shim", ANN, *PANEL_DIRS, ANN / "Splash", ANN / "Demo"]

# What the splash shows as its version and build date. Fixed, unlike a firmware build's, so
# its goldens do not change with every release or every day.
SPLASH_DEFINES = ["-DBUILD_VERSION=0.1.0", '-DANNUN_BUILD_DATE="7 OCT 2026"']


def build(res):
    BUILD.mkdir(parents=True, exist_ok=True)
    out = BUILD / f"preview{res}"
    cmd = ["c++", "-std=c++17", "-O1", "-Wall", "-Wno-unused-function",
           "-DANNUN_BOARD_HOST", f"-DANNUN_PANEL_RES={res}"] + SPLASH_DEFINES
    for inc in INCLUDES:
        cmd += ["-I", str(inc)]
    cmd += [str(s) for s in SOURCES] + ["-o", str(out)]
    print(f"building {out.name} ...")
    result = subprocess.run(cmd, cwd=ROOT)
    return result.returncode == 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--res", type=int, choices=[320, 480], help="build only this screen")
    args = ap.parse_args()

    targets = [args.res] if args.res else [320, 480]
    failed = [res for res in targets if not build(res)]
    if failed:
        sys.exit("failed: " + ", ".join(str(r) for r in failed))
    print("ok: " + ", ".join(f"preview{r}" for r in targets))


if __name__ == "__main__":
    main()
