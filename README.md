# PeeledOS

**PeeledOS v8.5 · Peel r18** brings PeeledOS to BananaOS 0.7.0 on the **Anbernic RG DS Plus**. An existing BananaOS 0.7.0 or PeeledOS v8.4 card can use the local update archive. The project includes PeeledOS boot animations, a Korean menu option and the dual-screen Peel frontend for Nintendo 3DS games.

[What's new](#whats-new) · [Install](#install) · [In-game shortcuts](#in-game-shortcuts) · [Testing status](#testing-status) · [Build](#build)

## See PeeledOS in action

| Boot | First-boot welcome | Shutdown |
| :---: | :---: | :---: |
| <img src="docs/img/peeledos/boot.webp" width="180" alt="A banana peel drops above a cartridge and the PeeledOS logo appears"> | <img src="docs/img/peeledos/welcome.webp" width="180" alt="Banana peels fly out of the cartridge across both screens"> | <img src="docs/img/peeledos/shutdown.webp" width="180" alt="The cartridge ejects and both displays go dark"> |

The previews show the animations across both screens. Press **A** or **START** to skip the first-boot welcome.

## What's new

The 0.7.0 base adds standalone PSP, FinalBurn Neo, per-system settings, parental controls, RomM and SFTP. Updates from stock 0.7.0 use its boot trial and confirmation. The Plus kernel includes the upstream joypad calibration and crash-log changes together with LZ4 zram. [BananaOS 0.7.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.7.0)

Peel r18 converts reused video memory to the layout a game needs on the GPU. In one RG DS Plus run of the laboratory dialogue in Luigi’s Mansion: Dark Moon at 1×, v8.4 sustained 99–100% of full emulation speed across six measured sections. On v8.3 the same sections ranged from 73% to 100%.

**30 fps pacing** now defaults to **Auto**. Under **First-visit freezes**, **Wait** pauses while shaders compile and **Skip some drawing** lets the game continue while some objects are temporarily missing. You can also set **Precise multiplication** for an individual game on its settings page. The update reuses the v8.3 shader cache.

The two optional picture settings are both **off** by default:

- **Screen upscaling**: SGSR 1 (or SGSR 1 with edge direction) enlarges the finished top-screen picture to at least 2x. With 3D resolution 1x it gives a sharper 2x-sized picture with less rendering work than native 2x; it is not native 2x detail. See [SGSR](tools/peeledos/sgsr/README.md).
- **Frame generation**: Zest, Peel's own GPU frame interpolation, fills the repeated frames of 30 fps games on the top screen for smoother motion. It does not speed up emulation and uses extra GPU time. See [Zest](tools/peeledos/zest/README.md).

Peel r12's rendering corrections and English/Korean pause menu are unchanged ([r12 changes](tools/peeledos/r12.md)).

[All releases](https://github.com/ievy3/PeeledOS/releases) · [Earlier v7 builds](https://github.com/ievy3/PeeledOS/blob/v7.5/README.md#whats-new)

## Install

[Download the v8.5 update for an existing card](https://github.com/ievy3/PeeledOS/releases/download/v8.5/banana-rgds-plus-0.7.0-peeled.v8.5.update.tar) · [Download the v8.5 image for a blank card](https://github.com/ievy3/PeeledOS/releases/download/v8.5/PeeledOS-v8.5-rgds-plus.img.gz) · [Checksums](https://github.com/ievy3/PeeledOS/releases/download/v8.5/SHA256SUMS)

On PeeledOS v8.4, you can also enable **Test versions** under **Settings → System → Updates** and choose **Check for updates**. On stock BananaOS 0.7.0, follow the local update steps below.

### Existing BananaOS 0.7.0 or PeeledOS v8.4 card

1. Verify `banana-rgds-plus-0.7.0-peeled.v8.5.update.tar` against the accompanying `SHA256SUMS-rgds-plus.txt`.
2. Copy the archive, still packed, to `banana/updates/` on the data partition.
3. Open **Settings → System → Updates → Update**, select the local package and confirm. Restart when the write finishes. Games, saves and settings stay on the data partition.
4. In **Settings → System → About**, check for **PeeledOS v8.5**. To return to the previous slot, choose **Settings → System → Updates → Previous version**. The first update from v8.4 uses its older updater, so automatic boot rollback starts with later updates.

### New card

Write `PeeledOS-v8.5-rgds-plus.img.gz` to a blank microSD card using a disk imager that accepts compressed images. Writing an image erases the selected card. Insert it in the RG DS Plus, power on and complete first-boot setup.

## Play 3DS games with Peel

<img src="docs/img/peeledos/peel-3ds.png" width="128" alt="Pixel art of a blue New Nintendo 3DS LL with Peel on its top screen">

Put your own decrypted game dumps in `roms/3ds/` on the data partition. Open **Nintendo 3DS**, choose a game and start it. Peel r18 displays the game across both screens. For games rebuilt with the Pocket Native PC kit, copy the kit's "Pocket Native" folder into `roms/3ds/` and select the same shelf.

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

QEMU booted the v8.5 image through first-time setup and shutdown. The stock 0.7.0 Settings menu installed the v8.5 archive into slot B and confirmed the new boot. A separate v8.4 virtual card installed it through the v8.4 updater. Both kept the test save and data marker, enabled zram, reached the menu and booted their original slot again. Physical RG DS Plus testing of v8.5, including 3DS gameplay, is pending.

The following device results are from v8.4. The v8.4 update installed over v8.3 and booted to the menu on the RG DS Plus. Dark Moon and Ultra Moon ran from a test folder using the shipped core and launcher. Gameplay from the installed system and manual use of the new menu rows still need checking. The [v8.4 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v8.4) include the measurements and test conditions.

See the [v8.0 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v8.0) for firmware validation, [SGSR](tools/peeledos/sgsr/README.md) and [Zest](tools/peeledos/zest/README.md) for those optional settings, and [r12 device checks](tools/peeledos/r12.md) for rendering and menu results. The inherited Store checks are in the [v7.7 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.7); the original rt11 measurements are in the [v7.6 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.6).

When reporting an issue, include the firmware version, the steps to reproduce it and any relevant files from `banana/logs/`.

## Build

Use Linux and a Buildroot-compatible toolchain. `make rgds-plus` builds the base image. The installer adds Mesa and Peel through the [RG DS Plus packaging instructions](tools/peeledos/README.md). For the v8.4 changes, see the [Peel r18 patch notes](https://github.com/ievy3/PeeledOS/blob/v8.4/tools/peeledos/v8.4/README.md). The [v8.4 source archive](https://github.com/ievy3/PeeledOS/releases/download/v8.4/peel-8.4-source.tar.gz) includes build instructions and patches to apply to the earlier sources listed in the release notes.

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

PeeledOS builds on work by JorreFog and the BananaOS contributors. [Upstream project and credits](https://github.com/Bananalinux/BananaLinux)

Peel uses the Azahar libretro core with RG DS Plus changes. The release assets include the corresponding Peel, Azahar and Mesa sources and build scripts. [Azahar RF](https://github.com/rfandango/azahar-rf)

[MIT license](LICENSE) · [Third-party licenses](THIRD_PARTY.md) · [Mesa license](https://docs.mesa3d.org/license.html)
