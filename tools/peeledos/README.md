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

Prepare a Peel runtime directory containing the AArch64 `peel` executable, `azahar_libretro.so` and `LICENSE.txt`. For v7.6, use the frontend from v7.5, the verified rt11 core and `core/LICENSE.txt` from `Peel-rt11-local-source.tar.gz`. The SHA-256 of the release core is `a60ae94043517817965f22e1281545d00223efec4b8b91f543ad14f2ccdaa645`. The release attaches the corresponding source, seven-file patch and build flags. Built-in key blobs are disabled and the existing shader cache version pin is retained.

To rebuild rt11, configure CMake with `core/` as the source directory and the cache settings in `rt11-build-command.json`. Point `CMAKE_TOOLCHAIN_FILE` to `aarch64.cmake` from the unpacked archive. Build the `azahar_libretro` target with Ninja.

Use a base package without a built-in `[3ds]` entry. v7.6 uses the same kernel, DS emulators and Mesa 26.3.1 Panfrost runtime as v7.5. The Mesa source and build script are in `Peel-rt11-local-source.tar.gz`. To stage the runtime from the previous root filesystem, copy the EGL, GLES and GBM libraries from `/usr/lib` with their versioned files and symlinks, along with `libgallium-26.3.1.so` and `gbm/dri_gbm.so`. The OS launcher recognizes the existing `/data/peel` and legacy `/data/3ds-dev` paths.

Peel defaults to `AZAHAR_GL_COPY_TILES=1`, `AZAHAR_GL_HOST_DEPTH=1` and `PEEL_GLES_SEPARABLE_SHADERS=0`. To test the optional shader mode, set `PEEL_GLES_SEPARABLE_SHADERS=1` in the environment when invoking `/usr/libexec/banana/run-peel`. It can shorten first-use shader preparation and slow down repeated gameplay in some scenes.

```sh
make rgds-plus
board_output=output/rgds-plus
base_update="$board_output/images/banana-rgds-plus-$(cat VERSION).update.tar"
sudo bash tools/peeledos/package-rgds-plus.sh \
  "$board_output/images/banana-rgds-plus.img.gz" \
  "$base_update" "$base_update" mesa-output/stage /path/to/peel-runtime \
  "$board_output/target/usr/bin/banana-ui" "$board_output/peeledos-v7.6"
```

The packager modifies a temporary copy of the card image. It writes the new image, update archive, SHA-256 manifest and the board-specific `SHA256SUMS-rgds-plus.txt` required for GitHub updates.

For a menu build with compressed 3DS icon support, use the Buildroot base from the same checkout. When packaging against an older base without shared libzstd, build `banana-ui` with `ZSTD_LIBS=/path/to/arm64/libzstd.a` to link the target library into the menu.
