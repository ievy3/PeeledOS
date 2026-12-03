# PeeledOS

PeeledOS is a custom firmware for the **Anbernic RG DS Plus**, based on BananaOS 0.5.3.6.

## Changes

- Custom boot, first-run and shutdown animations.
- Korean as a selectable menu language.
- Menu image caches are released when launching a game.
- **v7.1** adds a Linux 7.2.7 kernel with LZ4-compressed zram swap and Mesa 26.3.1 with local Panfrost shader-sharing and NIR-cache changes.

## Install

The current build version is `0.5.3.6-peeled.v7.1`. These are the names of the local build files. GitHub Releases does not host them yet.

| Use | File | Instructions |
| --- | --- | --- |
| Fresh microSD card | `PeeledOS-v7.1-rgds-plus.img.gz` | Write the image to the card. This erases the target card. |
| Existing RG DS Plus BananaOS or PeeledOS card | `banana-rgds-plus-0.5.3.6-peeled.v7.1.update.tar` | Copy the tar archive as-is to `banana/updates/`, then select it in Settings → System → Update. |

Use the accompanying `SHA256SUMS` to verify the build files. The v7.1 image reached the menu in QEMU, zram activated with LZ4, and the ARM64 EGL, GLES and GBM libraries loaded from the packaged filesystem. Testing Panfrost rendering on a physical RG DS Plus is pending.

## Build

On Linux, `make rgds-plus` builds the RG DS Plus image with the zram kernel configuration. For menu development, use `make ui` and `make test`. [Architecture](docs/ARCHITECTURE.md)

The v7.1 installer uses the patched Panfrost runtime in place of the stock Mesa libraries. See the [Mesa build and packaging instructions](tools/peeledos/README.md).

## Credits and licenses

PeeledOS builds on work by JorreFog and the BananaOS contributors. [Upstream project and credits](https://github.com/JorreFog/BananaLinux)

[MIT license](LICENSE) · [Third-party licenses](THIRD_PARTY.md) · [Mesa license](https://docs.mesa3d.org/license.html)
