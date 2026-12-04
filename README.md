# PeeledOS

Custom firmware for the **Anbernic RG DS Plus**, based on BananaOS 0.5.3.6. PeeledOS brings its own boot animations, a Korean menu option, and the dual-screen **Peel** frontend for Nintendo 3DS games.

[What's new](#whats-new) · [Install](#install) · [In-game shortcuts](#in-game-shortcuts) · [Testing status](#testing-status) · [Build](#build)

## See PeeledOS in action

| Boot | First-boot welcome | Shutdown |
| :---: | :---: | :---: |
| <img src="docs/img/peeledos/boot.webp" width="180" alt="A banana peel drops above a cartridge and the PeeledOS logo appears"> | <img src="docs/img/peeledos/welcome.webp" width="180" alt="Banana peels fly out of the cartridge across both screens"> | <img src="docs/img/peeledos/shutdown.webp" width="180" alt="The cartridge ejects and both displays go dark"> |

The previews show the three v7 animations across both screens. Press **A** or **START** to skip the first-boot welcome.

## What's new

| Version | Changes |
| --- | --- |
| **v7.5** | Fixes RG DS Plus speakers going silent at game start, renders Korean game titles in emulator pause menus, and keeps touch on the bottom panel after a screen swap in SuperDrastic. The first Settings tile opens separate DS and Peel 3DS pages. |
| **v7.4** | Peel ships with the rt10 3DS core. It batches code-module invalidation and reduces repeated GPU memory copies to shorten stalls in scenes such as wild battle transitions. |
| **v7.3** | Online updates use the PeeledOS GitHub release feed. The system shows the installed PeeledOS version, and the RG DS Plus boot art covers both supported menu resolutions. |
| **v7.2** | Built-in Peel v1 and the RG DS Plus rt9b core. Select a game from the Nintendo 3DS shelf to start Peel. Existing Peel save directories are detected automatically. |
| **v7.1** | Linux 7.2.7 with LZ4-compressed zram swap and Mesa 26.3.1 with Panfrost shader sharing and NIR caching. |
| **v7** | PeeledOS boot, first-boot welcome and shutdown animations, Korean menus, and menu image-cache cleanup when starting a game. |

## Install

The current test build is `0.5.3.6-peeled.v7.5` for the **RG DS Plus**. Download it from [PeeledOS v7.5](https://github.com/ievy3/PeeledOS/releases/tag/v7.5) and verify it with the accompanying `SHA256SUMS`.

| Starting point | File |
| --- | --- |
| A fresh microSD card | `PeeledOS-v7.5-rgds-plus.img.gz` |
| An existing RG DS Plus BananaOS or PeeledOS card | `banana-rgds-plus-0.5.3.6-peeled.v7.5.update.tar` |

### New card

1. Write the `.img.gz` image to a microSD card using a disk imager that supports compressed images. Writing it erases the selected card.
2. Insert the card in the RG DS Plus and turn it on.
3. Follow first-boot setup. The system creates a data partition for games, saves and settings.

### Update an existing card

1. Copy the `.update.tar` archive as-is to `banana/updates/` on the data partition.
2. Open **Settings → System → Update** and select the package.
3. Restart into the new system slot when prompted. The previous slot stays available under **Settings → System → Previous version**.

Starting with v7.3, **Check for updates** looks for a compatible package in [PeeledOS GitHub Releases](https://github.com/ievy3/PeeledOS/releases). Enable **Test versions** to see the v7.5 prerelease.

## Play 3DS games with Peel

<img src="docs/img/peeledos/peel-3ds.png" width="128" alt="Pixel art of a blue New Nintendo 3DS LL with Peel on its top screen">

Put your own decrypted game dumps in `roms/3ds/` on the data partition. Open **Nintendo 3DS**, choose a game and start it. Peel runs the rt10 core and displays the game across both screens.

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

- **v7.5** reached first-time setup from the release SD image in QEMU. The packaged settings menu saved Peel's resolution and language choices, and the update archive contains the verified rt10 core. The emulator tests passed for Korean game titles and the SuperDrastic touch route. The speaker fix awaits a test on the RG DS Plus.
- **v7.4** reached first-time setup and the menu from a fresh SD image in QEMU. The SD image and update archive contain the same filesystem with the Peel rt10 release runtime. That runtime started Pokémon Ultra Moon and Fire Emblem Fates on an RG DS Plus in separate handheld tests. Testing the finished v7.4 firmware on the handheld is pending.
- **v7.3** reached the menu from a fresh SD image in QEMU. The full archive installed to the inactive slot in the updater test harness. A separate QEMU run booted v7.3 from slot B and switched back to v7.2 in slot A with the data file intact. The PeeledOS release feed returned an empty list.
- **v7.2** reached the menu from the full SD image in QEMU. The ARM64 core loaded, and a test entry on the 3DS shelf reached the menu's launch flow. The SD image, update archive and source archive passed SHA-256 verification.
- **v7.1** activated LZ4 zram in QEMU. The packaged ARM64 EGL, GLES and GBM libraries loaded against the system's libraries.
- **Pending on the RG DS Plus** are v7.3 boot and rollback, gameplay, Mali GPU rendering, audio and the in-game controls in the finished image.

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

Peel uses the Azahar libretro core with RG DS Plus changes. The v7.5 release includes the corresponding Peel, Azahar and Mesa sources and build scripts. [Azahar RF](https://github.com/rfandango/azahar-rf)

[MIT license](LICENSE) · [Third-party licenses](THIRD_PARTY.md) · [Mesa license](https://docs.mesa3d.org/license.html)
