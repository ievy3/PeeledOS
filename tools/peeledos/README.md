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

Prepare a Peel runtime directory containing the AArch64 `peel` executable, the `azahar_libretro.so` core built from rt9b with `ENABLE_BUILTIN_KEYBLOB=OFF`, and the core's `LICENSE.txt`. The core build uses the existing shader cache version pin for compatibility with development cards.

```sh
sudo bash tools/peeledos/package-rgds-plus.sh \
  PeeledOS-v7.1-rgds-plus.img.gz \
  banana-rgds-plus-0.5.3.6-peeled.v7.1.update.tar \
  /path/to/zram-enabled.update.tar mesa-output/stage /path/to/peel-runtime \
  /path/to/arm64/banana-ui output/rgds-plus/peeledos-v7.3
```

Use the AArch64 `banana-ui` built from this checkout. The packager modifies a temporary copy of the card image. It writes the new image, update archive, SHA-256 manifest and the board-specific `SHA256SUMS-rgds-plus.txt` required for GitHub updates.
