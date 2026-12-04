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

Prepare a Peel runtime directory containing the AArch64 `peel` executable, `azahar_libretro.so` and `LICENSE.txt`. For v7.5, use `payload/peel`, `payload/rt10.so` (as `azahar_libretro.so`) and `licenses/Azahar-GPL.txt` (as `LICENSE.txt`) from the verified Peel `rt10-pre.1` runtime, or build the core from the corresponding release source with `ENABLE_BUILTIN_KEYBLOB=OFF`. The SHA-256 of the release core is `91acc9ba10a29a84034a6a5281e76673eebad3457e0deaada374cbeb1e9152af`.

Use a base package without a built-in `[3ds]` entry. For v7.5, use a base with the updated BananaDS, BananaFront and SuperDrastic from this checkout together with the RG DS Plus kernel built with the AW88166 speaker patch and the zram fragment. For Mesa, use the matching sources and build script from `Peel-rt10-pre.1-source.tar.gz`. To stage the exact runtime binaries from `payload/lib/`, put `libEGL.so.1`, `libGLESv2.so.2` and `libgbm.so.1` at their respective versioned targets in the Mesa stage. Preserve the `.so` and SONAME symlink chains, and copy `libgallium-26.3.1.so` and `gbm/dri_gbm.so` directly. The OS launcher recognizes the existing `/data/peel` and legacy `/data/3ds-dev` paths.

```sh
make rgds-plus
board_output=output/rgds-plus
base_update="$board_output/images/banana-rgds-plus-$(cat VERSION).update.tar"
sudo bash tools/peeledos/package-rgds-plus.sh \
  "$board_output/images/banana-rgds-plus.img.gz" \
  "$base_update" "$base_update" mesa-output/stage /path/to/peel-runtime \
  "$board_output/target/usr/bin/banana-ui" "$board_output/peeledos-v7.5"
```

The packager modifies a temporary copy of the card image. It writes the new image, update archive, SHA-256 manifest and the board-specific `SHA256SUMS-rgds-plus.txt` required for GitHub updates.

For a menu build with compressed 3DS icon support, use the Buildroot base from the same checkout. When packaging against an older base without shared libzstd, build `banana-ui` with `ZSTD_LIBS=/path/to/arm64/libzstd.a` to link the target library into the menu.
