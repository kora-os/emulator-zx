#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 || ( $# -eq 3 && $3 != --smoke ) ]]; then
    echo 'Usage: tools/build-port.sh KORAOS_SOURCE OUTPUT_DIR [--smoke]' >&2
    exit 2
fi
repo=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
kernel=$(cd "$1" && pwd)
mkdir -p "$2"
out=$(cd "$2" && pwd)
if ! rg -q '^int screen_watch_focus\(' "$kernel/user/libscreen/screen.h"; then
    echo 'The selected KoraOS revision lacks libscreen focus events (kernel PR #156).' >&2
    exit 1
fi

"$kernel/build.sh" --target qemu_virt --build-dir "$out/kernel"
cmake -S "$repo" -B "$out/elf" -DCMAKE_TOOLCHAIN_FILE="$repo/cmake/koraos.cmake" \
    -DKORAOS_SOURCE="$kernel" -DKORAOS_LIBC="$out/kernel/userfs/aarch64/libc/libkoraos_libc.a"
cmake --build "$out/elf" --parallel 4
elf="$out/elf/gozx.elf"
llvm-readelf -h -l -d "$elf" > "$out/elf/readelf.txt"
rg -q 'Machine:\s+AArch64' "$out/elf/readelf.txt"
rg -q 'FLAGS_1.*PIE' "$out/elf/readelf.txt"
rg -q '\(RELA\)' "$out/elf/readelf.txt"
if rg -q '\(NEEDED\)|^\s*INTERP\s' "$out/elf/readelf.txt"; then
    echo 'gozx has an unexpected dynamic loader dependency' >&2
    exit 1
fi

fixture_args=()
if [[ ${3:-} == --smoke ]]; then
    python3 "$repo/tests/fixtures.py" "$out/fixtures"
    fixture_args=(--fixtures "$out/fixtures")
fi
python3 "$repo/tools/install_image.py" "$out/kernel/userfs/aarch64/koraos.img" "$elf" \
    "$out/image/koraos.img" "${fixture_args[@]}"
if [[ ${3:-} == --smoke ]]; then
    python3 "$repo/tests/qemu_smoke.py" --source "$kernel" \
        --kernel "$out/kernel/debug/qemu_virt/kernel.img" --image "$out/image/koraos.img" --out "$out/qemu"
fi
