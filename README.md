# KoraOS ZX Spectrum emulator

`gozx` is the 48K PAL Spectrum port for KoraOS. It uses the Fuse libretro core. The source pin, included firmware and licenses are listed in [Provenance](PROVENANCE.md).

## Use gozx

Run `gozx` in KoraCLI OS mode, or `!gozx` in Python or BASIC. It starts as a background process and opens a separate 320×240 screen. Use Meta+M to switch between screens and Escape on the Spectrum screen to close it. Shift and Control act as Spectrum Caps Shift and Symbol Shift.

```text
gozx [--rom original|opense|PATH] [--mute] [IMAGE]
```

A bare command boots original 48K BASIC. Choose `--rom opense` for OpenSE BASIC or supply the path to another 16 KiB 48K ROM. Give a `.tap`, `.tzx`, or 48K `.z80` file to load at launch. A bare filename is tried in the current directory and then in the appropriate directory below. To run the executable with normal shell job modifiers, use its full path `emulators:zx/gozx`.

On the SD card, `emulators:` defaults to the `emulators` directory of the boot partition. Copy firmware into `emulators/zx/roms/` and programs into `emulators/zx/images/` from your computer. The `config/` directory is reserved for ZX settings.

```text
emulators/
└── zx/
    ├── gozx
    ├── config/
    ├── roms/
    └── images/
```

To use a separate KoraOS volume, copy the same `zx` directory there and assign `emulators` to that volume's root, for example `assign emulators dh1:`. To persist the mapping, put `kora.assign("emulators", "dh1:")` in `s:startup.py` before the `gozx_launch` hook. The hook keeps a mapping that already exists.

## Build the emulator and SD image

Install Clang, LLD, LLVM tools, CMake, mtools, Python 3 and ripgrep. Add QEMU AArch64 for the optional smoke test. The emulator builds with the kernel's SDK (`cmake/koraos-sdk.cmake`) on a KoraOS volume made by [kora](https://github.com/kora-os/kora), which holds this repository as its `emulators/zx` submodule. In a kora checkout, after `./build.sh --userfs-only` there:

```sh
tools/build-port.sh ../.. build/port --smoke    # from kora's emulators/zx
```

The build checks the AArch64 PIE and makes `build/port/image/koraos.img` from kora's userfs. The smoke test checks both firmware screens, the three content formats, held-key release on a screen switch, and return to KoraCLI. Omit `--smoke` to build an image without test programs. Kora's userfs stays intact.

Kora builds the emulator into every KoraOS image, and its SD image for Pi 3 and Pi 4 too: `./build.sh --sd-image` there (see kora's README); `./build.sh --target qemu_virt --smoke` there runs this smoke test as part of the system. CI runs the host checks below and kora's system workflow with this change in its submodule.

The Spectrum audio goes to the Pi's available jack or HDMI output. QEMU virt runs silently. On hardware, `BEEP 1,0` in the Spectrum BASIC prompt is a simple playback check.

## Host verification

```sh
cmake -S . -B build/host -DCMAKE_C_COMPILER=clang
cmake --build build/host --parallel
ctest --test-dir build/host --output-on-failure
python3 tests/fixtures.py build/fixtures
for extension in tap tzx z80; do
    build/host/gozx-host firmware/original.rom "build/fixtures/pilot.$extension"
done
```

## GitHub workflow

The canonical repository is `kora-os/emulator-zx`. Push feature branches to your fork and open PRs against canonical `main`. Fork PR workflows use a read-only token and no secrets. The `verify` job from the `gozx` workflow is required on `main`. Use squash auto-merge for emulator PRs.

```sh
git push -u origin HEAD
gh pr create --repo kora-os/emulator-zx --base main --head "lazzelor:$(git branch --show-current)" --fill
gh pr merge --repo kora-os/emulator-zx --squash --auto PR_URL
```

A change that needs one in the kernel, userland or kora uses the same branch name in each of your forks: kora's system workflow picks them up together. Merge the kernel's first; kora's pins follow by themselves.
