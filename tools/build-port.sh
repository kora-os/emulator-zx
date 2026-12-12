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

"$kernel/build.sh" --target qemu_virt --build-dir "$out/kernel"
"$repo/tools/build-program.sh" "$kernel" "$out/elf"
elf="$out/elf/gozx.elf"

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
