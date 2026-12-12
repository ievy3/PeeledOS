# PeeledOS

> [!IMPORTANT]
> **Development ended on 12 December 2026.** PeeledOS v8.6 is the final firmware release. Future 3DS updates will ship through [Peel 3DS](https://github.com/ievy3/Peel-3DS). [Peel 3DS v0.1.1](https://github.com/ievy3/Peel-3DS/releases/tag/v0.1.1) installs as a standalone app on stock BananaOS 0.7.0. Existing PeeledOS builds, sources and documentation remain available here.
>
> **PeeledOS 개발을 종료했습니다.** 마지막 펌웨어는 v8.6입니다. 앞으로 3DS 기능은 [Peel 3DS 독립 앱](https://github.com/ievy3/Peel-3DS/blob/main/README.ko.md)에서 업데이트합니다.

## Last firmware release

**PeeledOS v8.6 · BananaOS 0.7.0 · Peel r20** is available as a pre-release for the **Anbernic RG DS Plus**. PeeledOS includes custom boot animations, a Korean menu option and the dual-screen Peel frontend for Nintendo 3DS games. [Release notes and downloads](https://github.com/ievy3/PeeledOS/releases/tag/v8.6)

[What's new](#whats-new) · [Install](#install) · [In-game shortcuts](#in-game-shortcuts) · [Testing status](#testing-status) · [Build](#build) · [Peel feature origins](docs/PEEL-ORIGINS.md)

## See PeeledOS in action

| Boot | First-boot welcome | Shutdown |
| :---: | :---: | :---: |
| <img src="docs/img/peeledos/boot.webp" width="180" alt="A banana peel drops above a cartridge and the PeeledOS logo appears"> | <img src="docs/img/peeledos/welcome.webp" width="180" alt="Banana peels fly out of the cartridge across both screens"> | <img src="docs/img/peeledos/shutdown.webp" width="180" alt="The cartridge ejects and both displays go dark"> |

The previews show the animations across both screens. Press **A** or **START** to skip the first-boot welcome.

## What's new

Peel r20 enables **automatic frame skipping**. When a game falls behind, Peel can repeat the previous top-screen image so the game can keep up. Motion may look less smooth. To turn this off, set `peel_frameskip = off` in `/data/banana/settings.conf` and relaunch the game.

The new pause menu keeps the game on the top screen and puts larger controls and explanations on the bottom screen. Tap **F** to open it. The menu supports English, Korean, Simplified Chinese and Traditional Chinese. The system menu also includes new Chinese translations.

The two optional picture settings are both **off** by default:

- **Screen upscaling**: SGSR 1 (or SGSR 1 with edge direction) enlarges the finished top-screen picture to at least 2x. With 3D resolution 1x it gives a sharper 2x-sized picture with less rendering work than native 2x; it is not native 2x detail. See [SGSR](tools/peeledos/sgsr/README.md).
- **Frame generation**: Zest, Peel's own GPU frame interpolation, fills the repeated frames of 30 fps games on the top screen for smoother motion. It does not speed up emulation and uses extra GPU time. See [Zest](tools/peeledos/zest/README.md).

The BananaOS 0.7.0 base includes standalone PSP, FinalBurn Neo, per-system settings, parental controls, RomM and SFTP. [BananaOS 0.7.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.7.0)

[All releases](https://github.com/ievy3/PeeledOS/releases) · [Earlier v7 builds](https://github.com/ievy3/PeeledOS/blob/v7.5/README.md#whats-new)

## Install

[Download the v8.6 update](https://github.com/ievy3/PeeledOS/releases/download/v8.6/banana-rgds-plus-0.7.0-peeled.v8.6.update.tar) · [v8.6 checksums](https://github.com/ievy3/PeeledOS/releases/download/v8.6/SHA256SUMS)

### Existing PeeledOS v8.5 card

Open **Settings → System → Updates**, enable **Test versions** and choose **Check for updates**. Download v8.6, apply it and restart.

### Local update

1. Verify `banana-rgds-plus-0.7.0-peeled.v8.6.update.tar` against `SHA256SUMS-rgds-plus.txt`.
2. Copy the unopened archive to `banana/updates/` on the data partition.
3. Under **Settings → System → Updates → Update**, select the package and confirm. Restart when writing finishes.
4. Check for **PeeledOS v8.6** in **Settings → System → About**. To roll back, choose **Previous version** under **Updates** and restart.

### New card

Write the [v8.5 full card image](https://github.com/ievy3/PeeledOS/releases/download/v8.5/PeeledOS-v8.5-rgds-plus.img.gz) to a blank microSD card with a disk imager. Writing an image erases the selected card. Complete first-boot setup on the RG DS Plus, then apply the v8.6 update. [v8.5 image checksums](https://github.com/ievy3/PeeledOS/releases/download/v8.5/SHA256SUMS)

## Play 3DS games with Peel

<img src="docs/img/peeledos/peel-3ds.png" width="128" alt="Pixel art of a blue New Nintendo 3DS LL with Peel on its top screen">

Put your own decrypted game dumps in `roms/3ds/` on the data partition. Open **Nintendo 3DS**, choose a game and start it. Peel r20 displays the game across both screens. For games rebuilt with the Pocket Native PC kit, copy the kit's "Pocket Native" folder into `roms/3ds/` and select the same shelf.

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

A handheld test build with the same core, driver, frontend and launcher settings ran Luigi’s Mansion: Dark Moon and Pokémon Ultra Moon. In a repeat test of the Dark Moon controls screen, emulation rose from 46.6–48.7 fps to 59–60 fps with frame skipping. Sustained skipping reduced the number of distinct top-screen images to about 15 per second. The final archive passed PC package checks. [Validation details](https://github.com/ievy3/PeeledOS/releases/download/v8.6/v8.6-validation.txt)

See the [v8.0 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v8.0) for firmware validation, [SGSR](tools/peeledos/sgsr/README.md) and [Zest](tools/peeledos/zest/README.md) for those optional settings, and [r12 device checks](tools/peeledos/r12.md) for rendering and menu results. The inherited Store checks are in the [v7.7 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.7); the original rt11 measurements are in the [v7.6 release notes](https://github.com/ievy3/PeeledOS/releases/tag/v7.6).

When reporting an issue, include the firmware version, the steps to reproduce it and any relevant files from `banana/logs/`.

## Build

Use Linux and a Buildroot-compatible toolchain. `make rgds-plus` builds the base image. The installer adds Mesa and Peel through the [RG DS Plus packaging instructions](tools/peeledos/README.md). See the [Peel r20 patches](tools/peeledos/v8.6/README.md) and the [v8.6 source archive](https://github.com/ievy3/PeeledOS/releases/download/v8.6/peel-8.6-source.tar.gz) for build instructions and source dependencies.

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

Peel's 3DS core is based on [Azahar RF at `249b6c5`](https://github.com/rfandango/azahar-rf/tree/249b6c58e719dddc5a4aad1b5d2d432047e42320) by rfandango, building on Azahar and Citra. The release assets include the corresponding Peel, Azahar and Mesa sources and build scripts.

**Built for Peel** — [Zest Light](tools/peeledos/zest/README.md) generates intermediate top-screen images. Peel also adds automatic top-screen frame skipping, a 0.75× option for 3D scenes and a pause menu on the lower panel.

**Adapted for OpenGL ES** — Peel ports Qualcomm's SGSR 1 and RF's GPU texture layout conversion from the Vulkan code in the original RF revision.

[Where Peel's features come from](docs/PEEL-ORIGINS.md) compares similar implementations and lists later upstream patches separately from this release.

[MIT license](LICENSE) · [Third-party licenses](THIRD_PARTY.md) · [Mesa license](https://docs.mesa3d.org/license.html)
