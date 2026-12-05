# Build the RG DS Plus graphics stack and installer

## Peel for PeeledOS v7.9

PeeledOS v7.9 ships Peel r12 with two optional additions: [SGSR 1](sgsr/README.md) screen upscaling in the core and [Zest](zest/README.md) frame generation in the frontend. Both are off by default and are chosen in Settings > Nintendo DS / 3DS > Nintendo 3DS. Build this runtime with `build-peel.py`; its binary hashes and the Zest variant are recorded in [peel-runtime.json](peel-runtime.json). The r12 rendering corrections and pause-menu fix are described in [Peel r12](r12.md) (`build-r12.py` builds plain r12).

```sh
python3 tools/peeledos/build-peel.py /path/to/unpacked-peel-source   /path/to/rt11-build-command.json build-peel --gles-lib-dir mesa-output/stage/usr/lib
```

v7.9 ships the original one-pass Zest (`zest/original`). To ship another implementation (for example a lighter version of `zest/new`), put it in its own directory under `zest/`, record its frontend hash in `peel-runtime.json` and change the one line `"zest_variant": "original"` to that directory's name; the packager then expects the frontend hash recorded for it.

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

## RG DS Plus image and update archive

Use the [BananaOS 0.6.0.1 RG DS Plus update](https://github.com/JorreFog/BananaLinux/releases/tag/v0.6.0.1) as the system base and the [PeeledOS v7.6 RG DS Plus update](https://github.com/ievy3/PeeledOS/releases/tag/v7.6) for the zram-enabled kernel, device tree and matching modules. Verify both archives against their published SHA-256 manifests. For the card layout and bootloader, supply a fresh RG DS Plus PeeledOS card image. The packager prepares a temporary copy of that image.

The corresponding source archive includes the effective kernel configuration. The zram launcher uses LZ4 and creates a swap device sized to half of RAM. It reads any existing overrides from `banana/zram.conf` on the data partition. System Mesa comes from the BananaOS 0.6.0.1 base.

Build the `banana-ui` binary for ARM64 from this checkout. When starting from the upstream update, link libzstd statically via `ZSTD_LIBS=/path/to/arm64/libzstd.a`. A current Buildroot build of the fork already provides libzstd.

Stage Peel's patched Mesa from the previous firmware using the EGL, GLES and GBM versioned libraries and symlinks, `libgallium-26.3.1.so`, and `gbm/dri_gbm.so`. The packager puts this stack in `/usr/lib/peel/mesa`, which the Peel launcher selects. Other apps use the base operating system's graphics stack.

Prepare a runtime directory containing the verified `peel`, `azahar_libretro.so` and `core/LICENSE.txt` renamed to `LICENSE.txt`. The exact release binary hashes are in [peel-runtime.json](peel-runtime.json). To rebuild, unpack `Peel-r12-sgsr-zest-source.tar.gz` and follow its English `BUILD.md`; it includes the complete patched core, frontend, dedicated Mesa source, build settings and licenses. The packager verifies both runtime hashes before creating the firmware and installs the SGSR license next to Azahar's.

Peel defaults to `AZAHAR_GL_COPY_TILES=1`, `AZAHAR_GL_HOST_DEPTH=1` and `PEEL_GLES_SEPARABLE_SHADERS=0`. To test the optional shader mode, set `PEEL_GLES_SEPARABLE_SHADERS=1` in the environment when invoking `/usr/libexec/banana/run-peel`. It can shorten first-use shader preparation and slow down repeated gameplay in some scenes.

```sh
base_update=/path/to/banana-rgds-plus-0.6.0.1.update.tar
zram_update=/path/to/banana-rgds-plus-0.5.3.6-peeled.v7.6.update.tar
sudo bash tools/peeledos/package-rgds-plus.sh \
  /path/to/rgds-plus-base-card.img.gz "$base_update" "$zram_update" \
  mesa-output/stage /path/to/peel-runtime /path/to/arm64/banana-ui \
  output/rgds-plus/peeledos-v7.9
```

The packager writes the card image, update archive and the SHA-256 manifests, including `SHA256SUMS-rgds-plus.txt` for OTA discovery.
