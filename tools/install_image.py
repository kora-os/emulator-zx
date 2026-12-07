#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Install gozx and its launch hook into a copy of a KoraOS FAT32 userfs."""

import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LAUNCH = b"from gozx_launch import install as _install_gozx\n_install_gozx()\ndel _install_gozx\n"


def install(base, executable, output, fixtures):
    if base.resolve() == output.resolve():
        raise ValueError("choose an output separate from the stock image")
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="gozx-", dir=output.parent) as temp:
        scratch = Path(temp)
        image = scratch / "koraos.img"
        # Stock userfs is sized for its own payload. Repack it into a larger
        # FAT32 image so the executable fits and the SD layout has room for media.
        payload = scratch / "stock"
        payload.mkdir()
        subprocess.run(["mcopy", "-s", "-i", base, "::/*", payload], check=True)
        sectors = max(64 * 2048, (base.stat().st_size + 32 * 1024 * 1024 + 511) // 512)
        subprocess.run(["mformat", "-C", "-i", image, "-T", str(sectors), "-F", "-v", "KORAOS", "::"],
                       check=True)
        subprocess.run(["mcopy", "-s", "-i", image, *sorted(payload.iterdir()), "::/"], check=True)

        def mtool(tool, *args, **kwargs):
            return subprocess.run([tool, "-i", image, *args], **kwargs)

        def put(source, target):
            mtool("mcopy", "-o", source, "::" + target, check=True)

        for folder in ("s", "emulators", "emulators/zx", "emulators/zx/config",
                       "emulators/zx/roms", "emulators/zx/images"):
            if mtool("mdir", "::/" + folder, capture_output=True).returncode:
                mtool("mmd", "::/" + folder, check=True)
        put(executable, "/emulators/zx/gozx")
        put(ROOT / "LICENSE", "/emulators/zx/LICENSE")
        for name in ("original.rom", "opense.rom", "README.md", "opense-COPYRIGHT",
                     "opense-seBasic321.asm"):
            put(ROOT / "firmware" / name, "/emulators/zx/roms/" + name)
        put(ROOT / "vendor/fuse/fuse/COPYING", "/emulators/zx/roms/COPYING-GPL-2")
        if fixtures is not None:
            for name in ("pilot.tap", "pilot.tzx", "pilot.z80"):
                put(fixtures / name, "/emulators/zx/images/" + name)
        put(ROOT / "tools" / "gozx_launch.py", "/python/gozx_launch.py")
        startup = scratch / "startup.py"
        present = mtool("mdir", "::/s/startup.py", capture_output=True).returncode == 0
        if present:
            mtool("mcopy", "::/s/startup.py", startup, check=True)
        old = startup.read_bytes() if present else b""
        if LAUNCH not in old:
            startup.write_bytes(old.rstrip(b"\r\n") + (b"\n\n" if old else b"") + LAUNCH)
            put(startup, "/s/startup.py")
        image.replace(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--fixtures", type=Path)
    args = parser.parse_args()
    install(args.base, args.executable, args.output, args.fixtures)


if __name__ == "__main__":
    main()
