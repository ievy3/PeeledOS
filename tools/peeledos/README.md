# Build the RG DS Plus graphics stack and installer

## Peel for PeeledOS v8.0

PeeledOS v8.0 ships Peel r14 with two optional additions: [SGSR 1](sgsr/README.md) screen upscaling in the core and [Zest](zest/README.md) frame generation in the frontend. Both are off by default and are chosen in Settings > Nintendo DS / 3DS > Nintendo 3DS. Build this runtime with `build-peel.py`; its binary hashes and the Zest variant are recorded in [peel-runtime.json](peel-runtime.json). The r12 rendering corrections and pause-menu fix are described in [Peel r12](r12.md) (`build-r12.py` builds plain r12).

```sh
python3 tools/peeledos/build-peel.py /path/to/unpacked-peel-source   /path/to/rt11-build-command.json build-peel --gles-lib-dir mesa-output/stage/usr/lib
```

v8.0 ships the light Zest (`zest/light`), tuned for the Mali-G52. To ship another implementation, put it in its own directory under `zest/`, record its frontend hash in `peel-runtime.json` and change the one line `"zest_variant": "light"` to that directory's name; the packager then expects the frontend hash recorded for it.

## Mesa 26.3.1

Start with a clean source tree at the Mesa `mesa-26.3.1` tag. Put the native Mesa tools `mesa_clc`, `vtn_bindgen2` and `panfrost_compile` from that release on `PATH`. The native Meson build uses LLVM and the following options.

```sh
meson setup mesa-native /path/to/mesa --prefix "$PWD/mesa-host-tools" \
  -Dgallium-drivers= -Dvulkan-drivers=panfrost -Dplatforms= \
  -Dglx=disabled -Degl=disabled -Dgles1=disabled -Dgles2=disabled \
  -Dopengl=false -Dgbm=disabled -Dllvm=enabled -Dmesa-clc=enabled \
  -Dinstall-mesa-clc=true -Dinstall-precomp-compiler=true -Dvideo-codecs= -Dtools=
meson compile -C mesa-native
meson install -C mesa-native
export PATH="$PWD/mesa-host-tools/bin:$PATH"
```

Use an AArch64 Meson cross file that points to a compiler and target libdrm and zlib packages compatible with the BananaOS root filesystem. The next command applies the Panfrost patch to the supplied source tree and stages the EGL, GLES, GBM and Gallium libraries under `mesa-output/stage/usr/lib`.

```sh
bash tools/peeledos/build-mesa.sh /path/to/mesa /path/to/aarch64.ini mesa-output
```

## BananaOS 0.7.0 image and update archive

Use the official RG DS Plus image and update archive from [BananaOS 0.7.0](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.7.0). Verify both against the release checksums. Work on a Linux filesystem as root for the SquashFS owners, device nodes and symlinks.

1. Run `make rgds-plus` in this checkout. Its update archive supplies the 0.7.0 kernel built with the PeeledOS zram fragment, device tree and matching modules.
2. Build the menu from `ui/` for AArch64 with ALSA and the target libraries. When using the official root filesystem as the base, link the target libzstd statically with `ZSTD_LIBS=/path/to/arm64/libzstd.a`.
3. Extract the [PeeledOS v8.4 update](https://github.com/ievy3/PeeledOS/releases/tag/v8.4) and unpack its `rootfs.squashfs` with `unsquashfs`. From its `/usr/lib/peel/`, copy `peel` and `azahar_libretro.so` to a runtime directory. Copy `/usr/share/licenses/peel/Azahar.txt` there as `LICENSE.txt`. Copy `/usr/lib/peel/mesa/.` into `mesa-stage/usr/lib/` with `cp -a` to preserve symlinks. The packager checks the r18 frontend, core and Gallium hashes against [the runtime manifest](peel-runtime.json).
4. Run the packager. It uses the base update for system services, Store content and system Mesa. The patched Mesa libraries are installed under `/usr/lib/peel/mesa/` for the Peel launcher.

```sh
sudo bash tools/peeledos/package-rgds-plus.sh \
  /path/to/banana-rgds-plus.img.gz /path/to/banana-rgds-plus-0.7.0.update.tar \
  "output/rgds-plus/images/banana-rgds-plus-$(cat VERSION).update.tar" \
  mesa-stage /path/to/peel-runtime /path/to/arm64/banana-ui output/rgds-plus/v8.5
```

The output directory contains the fresh-card image, the local update archive, `SHA256SUMS` and the board-specific OTA checksum file. The update includes the checked `boot-confirm` marker used by the 0.7.0 updater. See [Install](../../README.md#install) for the existing-card procedure.
