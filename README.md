# PeeledOS

**PeeledOS v8.2 · Peel r16** is available as a pre-release for the Anbernic RG DS Plus. If you already run v8.1, update directly from the system menu. [Release notes and downloads](https://github.com/ievy3/PeeledOS/releases/tag/v8.2)

Custom firmware for the **Anbernic RG DS Plus**, based on BananaOS 0.6.0.1. PeeledOS brings its own boot animations, a Korean menu option, and the dual-screen **Peel** frontend for Nintendo 3DS games.

[What's new](#whats-new) · [Install](#install) · [In-game shortcuts](#in-game-shortcuts) · [Testing status](#testing-status) · [Build](#build)

## See PeeledOS in action

| Boot | First-boot welcome | Shutdown |
| :---: | :---: | :---: |
| <img src="docs/img/peeledos/boot.webp" width="180" alt="A banana peel drops above a cartridge and the PeeledOS logo appears"> | <img src="docs/img/peeledos/welcome.webp" width="180" alt="Banana peels fly out of the cartridge across both screens"> | <img src="docs/img/peeledos/shutdown.webp" width="180" alt="The cartridge ejects and both displays go dark"> |

The previews show the animations across both screens. Press **A** or **START** to skip the first-boot welcome.

## What's new

Peel r16 adds 3D resolution steps from 0.75× to 2× in increments of 0.25× and four ways to fit the picture to the top screen. It also fixes missing lower-screen text in Luigi’s Mansion: Dark Moon and a crash when quitting a game during loading.

| Scene on RG DS Plus | v8.1 | v8.2 settings |
| --- | ---: | ---: |
| Pokémon Ultra Moon, Route 8, 2× | 83.8% | 98.4% |
| Luigi’s Mansion: Dark Moon, valley, 1× | 76.9% | 83.0% |

Each value is the mean percentage of full emulation speed over three runs in that scene with a warm shader cache. The comparison used an earlier build with both v8.2 graphics optimizations enabled. Heavier scenes ran slower. After updating, first visits can pause while the new shader cache fills.

The two optional picture settings are both **off** by default:

- **Screen upscaling**: SGSR 1 (or SGSR 1 with edge direction) enlarges the finished top-screen picture to at least 2x. With 3D resolution 1x it gives a sharper 2x-sized picture with less rendering work than native 2x; it is not native 2x detail. See [SGSR](tools/peeledos/sgsr/README.md).
- **Frame generation**: Zest, Peel's own GPU frame interpolation, fills the repeated frames of 30 fps games on the top screen for smoother motion. It does not speed up emulation and uses extra GPU time. See [Zest](tools/peeledos/zest/README.md).

Peel r12's rendering corrections and English/Korean pause menu are unchanged ([r12 changes](tools/peeledos/r12.md)). The BananaOS 0.6.0.1 base, App Store, LZ4 zram, and kernel remain as in v7.9.

[All releases](https://github.com/ievy3/PeeledOS/releases) · [Earlier v7 builds](https://github.com/ievy3/PeeledOS/blob/v7.5/README.md#whats-new)

## Install

| Starting point | Download |
| --- | --- |
| An existing PeeledOS v8.1 card | Update directly to **v8.2** over Wi-Fi, or use the [v8.2 update archive (.update.tar)](https://github.com/ievy3/PeeledOS/releases/download/v8.2/banana-rgds-plus-0.6.0.1-peeled.v8.2.update.tar). |
| A blank RG DS Plus microSD card | Write the [v8.0 SD card image (.img.gz)](https://github.com/ievy3/PeeledOS/releases/download/v8.0/PeeledOS-v8.0-rgds-plus.img.gz), boot it, then update directly to **v8.2**. |

Verify the update against the [v8.2 checksums](https://github.com/ievy3/PeeledOS/releases/download/v8.2/SHA256SUMS) or the card image against the [v8.0 checksums](https://github.com/ievy3/PeeledOS/releases/download/v8.0/SHA256SUMS).

### New card

1. Write the `.img.gz` image to a microSD card using a disk imager that supports compressed images. Writing it erases the selected card.
2. Insert the card in the RG DS Plus and turn it on.
3. Follow first-boot setup. The system creates a data partition for games, saves and settings.
4. Open **Settings → System → Updates**, enable **Test versions** and select **Check for updates** to install v8.2.

### Update an existing card

1. Copy the `.update.tar` archive as-is to `banana/updates/` on the data partition.
2. Open **Settings → System → Updates** and select the package.
3. Restart into the new system slot when prompted. The previous slot stays available under **Settings → System → Previous version**.

On PeeledOS v7.3 or later, you can also use **Check for updates**. Enable **Test versions** to see prereleases.

## Play 3DS games with Peel

<img src="docs/img/peeledos/peel-3ds.png" width="128" alt="Pixel art of a blue New Nintendo 3DS LL with Peel on its top screen">

Put your own decrypted game dumps in `roms/3ds/` on the data partition. Open **Nintendo 3DS**, choose a game and start it. Peel r16 displays the game across both screens. For games rebuilt with the Pocket Native PC kit, copy the kit's "Pocket Native" folder into `roms/3ds/` and select the same shelf.

Under **Settings → Nintendo DS / 3DS → Nintendo 3DS**, you can set the internal 3D resolution, top-screen fit, screen upscaling, frame generation and emulated console language, and look up Peel's hotkeys. Changes apply the next time you launch a game.

On a fresh card, Peel stores saves under `/data/peel/save`. Development cards with an existing `/data/3ds-dev/save` directory keep using it. Save from within the game before exiting.

### In-game shortcuts

For a combination, hold **F** first and then press the second button.

| Shortcut | Action |
| --- | --- |
| Tap **F**, or press **F + X** | Pause and open the Peel menu |
| **F + START** | Exit the game and return to PeeledOS |
| **F + L3** | Cycle top-screen fit through Keep aspect (default), Stretch to fill, Crop sides and Half-way |
| **F + R2** | Toggle fast-forward |
| **F + SELECT** | Save a PNG to `screenshots/` on the data partition |
| **F + Y** | Toggle the FPS counter on the top screen |
| **F + Volume +/−** | Adjust screen brightness |

In the Peel menu, use **Up/Down** to move, **Left/Right** to adjust volume or brightness, and **A** to select. The bottom screen also accepts touch. Press **B**, **START**, or tap **F** to resume.

## Testing status

The test handheld booted the v8.2 candidate. The published package differs only in its version string and runtime manifest text and has yet to be boot-tested separately. With GPU overlap enabled, Dark Moon and Fire Emblem Fates produced a kernel warning. Two longer Dark Moon runs reached the test stop temperature of 68 °C. The [v8.2 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v8.2) cover the measurements, test limits and how to turn overlap off.

See the [v8.0 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v8.0) for firmware validation, [SGSR](tools/peeledos/sgsr/README.md) and [Zest](tools/peeledos/zest/README.md) for those optional settings, and [r12 device checks](tools/peeledos/r12.md) for rendering and menu results. The inherited Store checks are in the [v7.7 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.7); the original rt11 measurements are in the [v7.6 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.6).

When reporting an issue, include the firmware version, the steps to reproduce it and any relevant files from `banana/logs/`.

## Build

Use Linux and a Buildroot-compatible toolchain. `make rgds-plus` builds the base image. The installer adds Mesa and Peel through the [RG DS Plus packaging instructions](tools/peeledos/README.md). For the v8.2 changes, see the [Peel r16 patch notes](https://github.com/ievy3/PeeledOS/blob/v8.2/tools/peeledos/v8.2/README.md). The [v8.2 source archive](https://github.com/ievy3/PeeledOS/releases/download/v8.2/peel-8.2-source.tar.gz) includes build instructions and patches to apply to the earlier sources listed in the release notes.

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
