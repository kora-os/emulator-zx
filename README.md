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

Install Clang, LLD, LLVM tools, CMake, mtools, Python 3 and ripgrep. Add QEMU AArch64 for the optional smoke test. Use the KoraOS kernel revision recorded in [`kernel.rev`](kernel.rev), or a later one: the emulator builds with the kernel's SDK (`cmake/koraos-sdk.cmake`, [kernel PR #173](https://github.com/kora-os/kernel/pull/173)). CI builds against the exact pin and checks that it is reachable from canonical `main`.

```sh
tools/build-port.sh ../koraos build/port --smoke
```

The build checks the AArch64 PIE and makes `build/port/image/koraos.img` from the stock userfs. The smoke test checks both firmware screens, the three content formats, held-key release on a screen switch, and return to KoraCLI. Omit `--smoke` to build an image without test programs. The stock userfs stays intact.

To assemble a single-partition SD image for Pi 3 and Pi 4, pass the emulator userfs directory to KoraOS's existing SD image tools. `--size 128` leaves room for user files, or choose a larger size in MiB.

```sh
port_dir="$PWD/build/port"
(
    cd ../koraos
    ./build.sh --target hw_raspi3b --target hw_raspi4b --release         --build-dir "$port_dir/kernel" --userfs-dir "$port_dir/image"
    ./create-sd-image.sh --target all --release --build-dir "$port_dir/kernel"         --userfs-dir "$port_dir/image" --size 128 --output "$port_dir/koraos-gozx-sd.img"
)
```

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

Kernel or core-library changes go through separate reviewed PRs and are merged manually. Update the emulator's KoraOS pin once the dependency is in `kora-os/kernel:main`.
