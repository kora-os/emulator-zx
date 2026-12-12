#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the installed gozx command and Spectrum screen on QEMU virt."""

import argparse
import importlib.util
import json
from pathlib import Path
import socket
import time


def load_harness(source):
    """kora's QEMU smoke test, whose Qemu class this test drives."""
    spec = importlib.util.spec_from_file_location("kora_qemu_smoke", source / "tests/run-qemu-smoke.py")
    harness = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(harness)
    return harness


def keyboard(qmp, events):
    with socket.socket(socket.AF_UNIX) as sock:
        sock.settimeout(10)
        sock.connect(str(qmp))
        with sock.makefile("rwb", buffering=0) as channel:
            json.loads(channel.readline())

            def execute(message):
                channel.write(json.dumps(message).encode() + b"\n")
                while True:
                    line = channel.readline()
                    if not line:
                        raise RuntimeError("QEMU closed the QMP socket")
                    answer = json.loads(line)
                    if "error" in answer:
                        raise RuntimeError(answer["error"])
                    if "return" in answer:
                        return

            execute({"execute": "qmp_capabilities"})
            args = [{"type": "key", "data": {"down": down, "key": {"type": "qcode", "data": name}}}
                    for name, down in events]
            execute({"execute": "input-send-event", "arguments": {"events": args}})


def wait_border(qemu, label, predicate, timeout=15):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        width, height, rgb = qemu.screendump(label)
        scale = min(width // 320, height // 240)
        x, y = width // 2, (height - 240 * scale) // 2 + 5
        offset = (y * width + x) * 3
        pixel = tuple(rgb[offset:offset + 3])
        if predicate(*pixel):
            return
        time.sleep(0.2)
    raise RuntimeError(f"{label}: unexpected Spectrum border {pixel}")


def run(q, out):
    q.expect(rb"KoraCLI on MicroPython [0-9.]+\. F1 for help\.")
    q.expect(rb">>> ")
    qmp = out / "gozx.qmp"
    shell_front = rb"in front \(koracli\)"
    zx_front = rb"in front \(ZX Spectrum\)"
    visible = lambda r, g, b: max(r, g, b) > 80
    red = lambda r, g, b: r > 100 and r > 2 * max(g, b)
    green = lambda r, g, b: g > 100 and g > 2 * max(r, b)

    def launch(command):
        q.send(command + "\r")
        q.expect(rb"open for ZX Spectrum \(pid [0-9]+\), 320x240")
        q.expect(zx_front)

    def escape():
        q.key("esc")
        q.expect(rb"closed \(ZX Spectrum\), closed by its program")
        q.expect(shell_front)

    def switch(pattern):
        keyboard(qmp, [("meta_l", True), ("m", True), ("m", False), ("meta_l", False)])
        q.expect(pattern)

    launch("!gozx")
    wait_border(q, "original", visible)
    escape()
    q.key("f2")
    q.expect(rb"\$ ")
    q.send("gozx empty.tap\r")
    q.expect(rb"gozx: cannot use 48K TAP, TZX or Z80 image emulators:zx/images/empty\.tap")
    launch("gozx --rom opense --mute")
    wait_border(q, "opense", visible)
    escape()
    for suffix in ("tap", "tzx"):
        launch(f"gozx pilot.{suffix}")
        wait_border(q, suffix, red)
        escape()
    launch("gozx pilot.z80")
    wait_border(q, "z80", green)
    keyboard(qmp, [("a", True)])
    wait_border(q, "held-key", red)
    switch(shell_front)
    keyboard(qmp, [("a", False)])
    switch(zx_front)
    wait_border(q, "released-key", green)
    escape()
    q.send("echo emulator-returned\r")
    q.expect(rb"\r?\nemulator-returned\r?\n")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", type=Path, required=True, help="a kora checkout (its tests/run-qemu-smoke.py)")
    p.add_argument("--kernel", type=Path, required=True)
    p.add_argument("--image", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--qemu", default="qemu-system-aarch64")
    args = p.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    harness = load_harness(args.source.resolve())
    extra = ["-device", "ramfb", "-device", "virtio-keyboard-device",
             "-qmp", "unix:gozx.qmp,server=on,wait=off",
             "-drive", f"if=none,id=root,format=raw,file={args.image.resolve()},readonly=on",
             "-device", "virtio-blk-device,drive=root"]
    qemu = harness.Qemu(args.qemu, str(args.kernel.resolve()), str(out), "virt", extra=extra)
    try:
        run(qemu, out)
    finally:
        qemu.close()
        (out / "gozx.qmp").unlink(missing_ok=True)
    print("gozx QEMU smoke passed")


if __name__ == "__main__":
    main()
