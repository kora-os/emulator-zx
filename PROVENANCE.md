# Fuse import

`vendor/fuse` is a build subset of [Fuse libretro revision `17dc5532aa29448a764a922a1b99f57d5e308dde`](https://github.com/libretro/fuse-libretro/commit/17dc5532aa29448a764a922a1b99f57d5e308dde). It retains the upstream translation units, included sources and headers, and the 48K tape bootstrap snapshot header. `vendor/fuse/SHA256SUMS` records the contents of the subset. The approved 48K ROM and separately sourced OpenSE firmware are documented in [firmware](firmware/README.md).

Build configuration and host integration are outside the import. `port/fuse_files.c` replaces Fuse libretro’s auxiliary file adapter for the two 48K firmware choices. CMake copies the source subset into the build directory before generating Fuse’s configuration headers. The core retains upstream copyright notices and licenses, including those for Fuse, libspectrum, zlib, bzip2 and libretro-common.
