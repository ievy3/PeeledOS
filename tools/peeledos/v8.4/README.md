# Corresponding source for PeeledOS v8.4 (changes since v8.3)

This archive (`peel-8.4-source.tar.gz`) holds what changed between the v8.3 release and v8.4. Together with the v8.3, v8.2, v8.1 and v8.0 source archives it is the complete corresponding source of what v8.4 ships.

| Part of v8.4 | Source |
| --- | --- |
| Emulator core `azahar_libretro.so` (Azahar-based, **GPL-2.0-or-later**), changed | the 8.3 core tree (`peel-8.3-source.tar.gz` and the archives it refers to) plus `patches/core/core-8.3-to-8.4.patch` |
| Launcher `run-peel` (changed); `peel-shader-clear` (unchanged) | plain shell scripts in `launcher/` |
| Menu `banana-ui`, `ko.tsv` (**BananaOS, MIT**), changed | the 8.3 menu sources plus `patches/ui/menu-8.3-to-8.4.patch` |
| Peel frontend, private Mesa driver, kernel, device tree, modules, base system, unchanged | as in v8.3 |

Keep the v8.0 to v8.3 releases online as long as v8.4 is offered.

## What the core patch adds

- **Layout conversion on the GPU (OpenGL ES).** A game that draws into the same video memory with another shape used to make the core read the picture back to the CPU and upload it again. It is now converted by a draw on the GPU. This is a port of the core's own Vulkan shader `host_shaders/format_reinterpreter/vulkan_relayout.comp` (azahar-rf, GPL-2.0-or-later). `AZAHAR_GL_RELAYOUT=0` turns it off.

`core-changed-files/` holds the final form of every file that differs from the 8.3 tree, `core-8.4-src-tree.sha256` lists the final `core/src` tree, `VERIFY.txt` records the checks.

## Build

- As for 8.3: Ubuntu 24.04, AArch64 GCC 13, CMake, Ninja. Use `build/build-core-8.4.sh` on the tree that `build-core-8.3.sh` prepares.
- **Keep `-DSHADER_CACHE_VERSION_PIN=b82e1fb660199119d9179f90487cd2f9`.**
- A rebuild from this source was not performed or compared; what was verified is that the source tree reproduces exactly.
- `as-used` scripts are records of the scripts that made the shipped files, with the project folder replaced by `/path/to/project`.
