# Corresponding source for PeeledOS v8.3 (changes since v8.2)

This archive (`peel-8.3-source.tar.gz`) holds what changed between the v8.2 release and v8.3. Together with the v8.2, v8.1 and v8.0 source archives it is the complete corresponding source of what v8.3 ships.

| Part of v8.3 | Source |
| --- | --- |
| Emulator core `azahar_libretro.so` (Azahar-based, **GPL-2.0-or-later**), changed | `Peel-r14-source.tar.gz` (v8.0) `core/` plus `patches/core/core-published-source-to-8.3.patch`; or the v8.2 tree plus `patches/core/core-8.2-to-8.3.patch` |
| Peel frontend `peel`, changed | `peel/peel.c` of `Peel-r14-source.tar.gz` plus `patches/peel/peel-screen-fit.patch` (v8.2) plus `patches/peel/peel-speed-percent.patch` (new) plus `patches/peel/peel-settings.patch` (new: peel.c and font.h) |
| Launcher `run-peel` (changed) and `peel-shader-clear` (new) | plain shell scripts in `launcher/` |
| Private Mesa driver `libgallium-26.3.1.so` (**MIT**), unchanged | as in v8.2 (`peel-8.2-source.tar.gz` and the archives it refers to) |
| Menu `banana-ui`, `ko.tsv` (**BananaOS, MIT**), changed (new 3DS settings) | v8.2 menu sources plus `patches/ui/menu-3ds-settings.patch` |
| Kernel, device tree, modules, base system, unchanged | `PeeledOS-v8.0-source.tar.gz` |

Keep the v8.0, v8.1 and v8.2 releases online as long as v8.3 is offered.

## Core patches added in 8.3

Apply in order with `patch -p1 --fuzz=0` from `core/`:

| File in `patches/core/` | What it adds (each behind its own switch, off in the code) |
| --- | --- |
| `12-vs-uniforms-and-keep-attachments.patch` | `PEEL_GL_VS_DIRECT_UNIFORMS` (vertex shaders read their uniforms directly), `PEEL_GL_KEEP_ATTACHMENTS` (attachments stay bound between draws) |
| `13-vertex-cache.patch` | `PEEL_GL_VERTEX_CACHE` (reuse of unchanged vertex uploads; size `PEEL_GL_VERTEX_CACHE_MB`) |
| `14-vs-straight-jumps.patch` | `PEEL_GL_VS_STRAIGHT_JUMPS` (vertex shader jumps written as straight code where possible) |
| `15-render-pace.patch` | `PEEL_GL_RENDER_PACE` (a game that draws ahead of the display is held to every second VBlank) |

`core-changed-files/` holds the final form of every file that differs from the 8.2 tree, `core-8.3-src-tree.sha256` lists the final `core/src` tree, `VERIFY.txt` records the checks.

## Build

- As for 8.2 (`peel-8.2-source.tar.gz`, `build/`): Ubuntu 24.04, AArch64 GCC 13, CMake, Ninja. Use `build/build-core-8.3.sh`.
- **Keep `-DSHADER_CACHE_VERSION_PIN=b82e1fb660199119d9179f90487cd2f9`.**
- The shader generator changed. With `PEEL_GL_VS_DIRECT_UNIFORMS` or `PEEL_GL_VS_STRAIGHT_JUMPS` on, the core keeps those programs in separate cache files (names with `-directvs1`, `-straight`).
- The shipped core was built incrementally. **A rebuild from this source was not performed or compared;** what was verified is that the source tree reproduces exactly. Shipped core sha256: `db4b8224a85a7af1b1d44616d8f8a547676d9c6326eca0fc96b651c3e316714d`.
- Frontend and menu: `build/peel-and-menu-build.as-used.sh`; shipped sha256 `5685e81e21e5477113a1a745ca74da21c1cd2ea9005812080694e0e48db7f84e` (frontend), `7d01cb2314816264eaada0ee0c2542754a4cfefef8ace1df935c3304cfd229a6` (menu). The menu links libzstd statically; the build host's libzstd package was updated by Ubuntu on 2026-12-09, so a build with another libzstd differs in bytes.
- `as-used` scripts are records of the scripts that made the shipped files, with the project folder replaced by `/path/to/project`.
