# KoraOS ZX Spectrum emulator

`gozx` is the 48K PAL Spectrum port for KoraOS. It uses the Fuse libretro core. The source pin, included firmware and licenses are listed in [Provenance](PROVENANCE.md).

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

The canonical repository is the private `kora-os/emulator-zx`. Push feature branches to the private `lazzelor/emulator-zx` fork and open PRs against canonical `main`. Enable private fork PR workflows with a read-only token and no secrets. Protect `main` with required PRs, up-to-date branches, and the `verify` job from the `gozx` workflow. Enable squash merges and GitHub auto-merge. The organization needs GitHub Team or higher for branch protection in a private repository.

```sh
git push -u origin HEAD
gh pr create --repo kora-os/emulator-zx --base main --head "lazzelor:$(git branch --show-current)" --fill
gh pr merge --repo kora-os/emulator-zx --squash --auto PR_URL
```

Kernel or core-library changes go through separate reviewed PRs and are merged manually. Update the emulator's KoraOS pin once the dependency is in `kora-os/kernel:main`.
