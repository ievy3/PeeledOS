# Build the RG DS Plus graphics stack and installer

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

The packager takes an RG DS Plus card image and update package as the base, a zram-enabled RG DS Plus update package as the source of the kernel and its matching modules, and the Mesa staging directory. Alternatively, run `make rgds-plus` to build a base card and update archive from this checkout. In that case pass the generated update archive for both the base and the kernel inputs. Run the packager as root to preserve SquashFS owners and permissions.

Prepare a Peel runtime directory containing the AArch64 `peel` executable, `azahar_libretro.so` and `LICENSE.txt`. For v7.4, use `payload/peel`, `payload/rt10.so` (as `azahar_libretro.so`) and `licenses/Azahar-GPL.txt` (as `LICENSE.txt`) from the verified Peel `rt10-pre.1` runtime, or build the core from the corresponding release source with `ENABLE_BUILTIN_KEYBLOB=OFF`. The SHA-256 of the release core is `91acc9ba10a29a84034a6a5281e76673eebad3457e0deaada374cbeb1e9152af`.

Use a base package without a built-in `[3ds]` entry. The v7.4 release uses the v7.1 base card and update archive, the v7.3 kernel and modules, and the v7.3 AArch64 menu binary. For its Mesa stage, use the matching Mesa sources and build script from `Peel-rt10-pre.1-source.tar.gz`. To stage the exact tested binaries from `payload/lib/`, put `libEGL.so.1`, `libGLESv2.so.2` and `libgbm.so.1` at their respective versioned targets in the Mesa stage. Preserve the `.so` and SONAME symlink chains, and copy `libgallium-26.3.1.so` and `gbm/dri_gbm.so` directly. The OS launcher continues to recognize the existing `/data/peel` and legacy `/data/3ds-dev` paths.

```sh
sudo bash tools/peeledos/package-rgds-plus.sh \
  PeeledOS-v7.1-rgds-plus.img.gz \
  banana-rgds-plus-0.5.3.6-peeled.v7.1.update.tar \
  banana-rgds-plus-0.5.3.6-peeled.v7.3.update.tar mesa-output/stage /path/to/peel-runtime \
  /path/to/arm64/banana-ui output/rgds-plus/peeledos-v7.4
```

The packager modifies a temporary copy of the card image. It writes the new image, update archive, SHA-256 manifest and the board-specific `SHA256SUMS-rgds-plus.txt` required for GitHub updates.

For a menu build with compressed 3DS icon support, use the Buildroot base from the same checkout. When packaging against an older base without shared libzstd, build `banana-ui` with `ZSTD_LIBS=/path/to/arm64/libzstd.a` to link the target library into the menu.
