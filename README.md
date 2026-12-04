# PeeledOS

Custom firmware for the **Anbernic RG DS Plus**, based on BananaOS 0.6.0.1. PeeledOS brings its own boot animations, a Korean menu option, and the dual-screen **Peel** frontend for Nintendo 3DS games.

[What's new](#whats-new) · [Install](#install) · [In-game shortcuts](#in-game-shortcuts) · [Testing status](#testing-status) · [Build](#build)

## See PeeledOS in action

| Boot | First-boot welcome | Shutdown |
| :---: | :---: | :---: |
| <img src="docs/img/peeledos/boot.webp" width="180" alt="A banana peel drops above a cartridge and the PeeledOS logo appears"> | <img src="docs/img/peeledos/welcome.webp" width="180" alt="Banana peels fly out of the cartridge across both screens"> | <img src="docs/img/peeledos/shutdown.webp" width="180" alt="The cartridge ejects and both displays go dark"> |

The previews show the animations across both screens. Press **A** or **START** to skip the first-boot welcome.

## What's new

PeeledOS v7.7 updates the BananaOS base to 0.6.0.1 and brings in its App Store, including support for apps that use their own installer. The current v7.7 files also enable LZ4 zram swap by default. Open **Store**, refresh the catalog and select an app such as Banana Kana. Peel still uses rt11 for 3DS ROMs.

[All releases](https://github.com/ievy3/PeeledOS/releases) · [Earlier v7 builds](https://github.com/ievy3/PeeledOS/blob/v7.5/README.md#whats-new)

## Install

| Starting point | Download |
| --- | --- |
| A fresh RG DS Plus microSD card | [SD card image (.img.gz)](https://github.com/ievy3/PeeledOS/releases/download/v7.7/PeeledOS-v7.7-rgds-plus.img.gz) |
| An existing RG DS Plus BananaOS or PeeledOS card | [Update archive (.update.tar)](https://github.com/ievy3/PeeledOS/releases/download/v7.7/banana-rgds-plus-0.6.0.1-peeled.v7.7.update.tar) |

Verify your download against [SHA256SUMS](https://github.com/ievy3/PeeledOS/releases/download/v7.7/SHA256SUMS).

### New card

1. Write the `.img.gz` image to a microSD card using a disk imager that supports compressed images. Writing it erases the selected card.
2. Insert the card in the RG DS Plus and turn it on.
3. Follow first-boot setup. The system creates a data partition for games, saves and settings.

### Update an existing card

1. Copy the `.update.tar` archive as-is to `banana/updates/` on the data partition.
2. Open **Settings → System → Updates** and select the package.
3. Restart into the new system slot when prompted. The previous slot stays available under **Settings → System → Previous version**.

On PeeledOS v7.3 or later, you can also use **Check for updates**. Enable **Test versions** to see prereleases. If you already installed the earlier v7.7 build, apply the replacement v7.7 archive manually.

## Play 3DS games with Peel

<img src="docs/img/peeledos/peel-3ds.png" width="128" alt="Pixel art of a blue New Nintendo 3DS LL with Peel on its top screen">

Put your own decrypted game dumps in `roms/3ds/` on the data partition. Open **Nintendo 3DS**, choose a game and start it. Peel runs the rt11 core and displays the game across both screens. For games rebuilt with the Pocket Native PC kit, copy the kit's "Pocket Native" folder into `roms/3ds/` and select the same shelf.

Under **Settings → Nintendo DS / 3DS → Nintendo 3DS**, you can set the internal 3D resolution and emulated console language and look up Peel's hotkeys. Changes apply the next time you launch a game.

On a fresh card, Peel stores saves under `/data/peel/save`. Development cards with an existing `/data/3ds-dev/save` directory keep using it. Save from within the game before exiting.

### In-game shortcuts

For a combination, hold **F** first and then press the second button.

| Shortcut | Action |
| --- | --- |
| Tap **F**, or press **F + X** | Pause and open the Peel menu |
| **F + START** | Exit the game and return to PeeledOS |
| **F + R2** | Toggle fast-forward |
| **F + SELECT** | Save a PNG to `screenshots/` on the data partition |
| **F + Y** | Toggle the FPS counter on the top screen |
| **F + Volume +/−** | Adjust screen brightness |

In the Peel menu, use **Up/Down** to move, **Left/Right** to adjust volume or brightness, and **A** to select. The bottom screen also accepts touch. Press **B**, **START**, or tap **F** to resume.

## Testing status

See the [v7.7 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.7) for firmware and Store verification. The original rt11 measurements are in the [v7.6 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.6).

When reporting an issue, include the firmware version, the steps to reproduce it and any relevant files from `banana/logs/`.

## Build

Use Linux and a Buildroot-compatible toolchain. `make rgds-plus` builds the base image. The installer adds Mesa and Peel through the [RG DS Plus packaging instructions](tools/peeledos/README.md).

```sh
make rgds-plus  # Base SD image and update archive
make ui         # Host build of the menu
make test       # Headless menu and system checks
```

| Path | Contents |
| --- | --- |
| [`buildroot/`](buildroot/) | Board configuration, kernel patches and image layout |
| [`system/rootfs/`](system/rootfs/) | Boot scripts, zram setup, system defaults and game launchers |
| [`ui/`](ui/) | Two-screen menu, animation assets and translations |
| [`tools/peeledos/`](tools/peeledos/) | Patched Panfrost build, Peel integration and packaging |
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | Architecture inherited from BananaOS |

## Credits and licenses

PeeledOS builds on work by JorreFog and the BananaOS contributors. [Upstream project and credits](https://github.com/JorreFog/BananaLinux)

Peel uses the Azahar libretro core with RG DS Plus changes. The release assets include the corresponding Peel, Azahar and Mesa sources and build scripts. [Azahar RF](https://github.com/rfandango/azahar-rf)

[MIT license](LICENSE) · [Third-party licenses](THIRD_PARTY.md) · [Mesa license](https://docs.mesa3d.org/license.html)
