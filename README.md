# PeeledOS

PeeledOS is a custom firmware for the **Anbernic RG DS Plus**, based on BananaOS 0.5.3.6.

## Changes

- Custom boot, first-run and shutdown animations.
- Korean as a selectable menu language.
- Menu image caches are released when launching a game.
- **v7.1** adds a Linux 7.2.7 kernel with LZ4-compressed zram swap and Mesa 26.3.1 with local Panfrost shader-sharing and NIR-cache changes.
- **v7.2** includes Peel, a standalone dual-screen Nintendo 3DS frontend, with the RG DS Plus rt9b emulator core.

## Install

The current build version is `0.5.3.6-peeled.v7.2`. These are the names of the local build files. GitHub Releases does not host them yet.

| Use | File | Instructions |
| --- | --- | --- |
| Fresh microSD card | `PeeledOS-v7.2-rgds-plus.img.gz` | Write the image to the card. This erases the target card. |
| Existing RG DS Plus BananaOS or PeeledOS card | `banana-rgds-plus-0.5.3.6-peeled.v7.2.update.tar` | Copy the tar archive as-is to `banana/updates/`, then select it in Settings → System → Update. |

Use the accompanying `SHA256SUMS` to verify the build files.

The packaged AArch64 core loads in QEMU, and the 3DS shelf sends the selected game path through the menu's launch flow. Testing v7.2 gameplay on a physical RG DS Plus is pending.

## Play 3DS games with Peel

Place your own decrypted game dumps in `roms/3ds/` on the data partition and select a game from the **Nintendo 3DS** shelf. Peel starts automatically. Existing Peel saves under `/data/3ds-dev/save` remain available. Fresh cards use `/data/peel/save`.

### In-game shortcuts

Use the handheld's **F** button. For a combination, hold **F** first and then press the second button.

| Shortcut | Action |
| --- | --- |
| Tap **F**, or press **F + X** | Pause and open the Peel menu |
| **F + START** | Exit the game and return to the PeeledOS menu |
| **F + R2** | Toggle fast-forward |
| **F + SELECT** | Save a PNG screenshot to `screenshots/` on the data partition |
| **F + Y** | Toggle the FPS counter on the top screen |
| **F + Volume +/−** | Adjust screen brightness |

In the Peel menu, use **Up/Down** to move, **Left/Right** to adjust volume or brightness, and **A** to select. You can also tap an option on the bottom screen. Press **B**, **START**, or tap **F** to resume. Save progress from the game's own save menu before exiting.

## Build

On Linux, `make rgds-plus` builds the RG DS Plus image with the zram kernel configuration. For menu development, use `make ui` and `make test`. [Architecture](docs/ARCHITECTURE.md)

The v7.2 installer adds the patched Panfrost runtime and Peel to the system image. See the [Mesa build and packaging instructions](tools/peeledos/README.md).

## Credits and licenses

PeeledOS builds on work by JorreFog and the BananaOS contributors. [Upstream project and credits](https://github.com/JorreFog/BananaLinux)

Peel uses the Azahar libretro core with RG DS Plus changes. The local installer output includes the corresponding core source and build settings. [Azahar RF](https://github.com/rfandango/azahar-rf)

[MIT license](LICENSE) · [Third-party licenses](THIRD_PARTY.md) · [Mesa license](https://docs.mesa3d.org/license.html)
