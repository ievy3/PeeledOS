# Where Peel's 3DS features come from

Peel combines a dual-screen frontend for the Anbernic RG DS Plus with an Azahar libretro core and a patched Mesa graphics driver. The core started from [rfandango's Azahar RF at `249b6c5`](https://github.com/rfandango/azahar-rf/tree/249b6c58e719dddc5a4aad1b5d2d432047e42320), which builds on [Azahar](https://github.com/azahar-emu/azahar) and Citra.

This page covers [PeeledOS v8.6 with Peel r20](https://github.com/ievy3/PeeledOS/releases/tag/v8.6). The final section lists later work separately. “Peel-specific” describes the implementation in this project. It makes no claim about who first conceived a technique.

## Built for Peel

| Feature | What Peel adds |
| --- | --- |
| [Zest Light](../tools/peeledos/zest/README.md) | For 30 fps games, the frontend estimates motion between top-screen images and generates an intermediate image on the GPU. The lower screen keeps its own updates. Lossless Scaling inspired the idea. The [GLES compute shaders](../tools/peeledos/zest/light/) were written for Peel. |
| [Automatic top-screen frame skipping](../tools/peeledos/v8.6/core/core-8.4-to-8.6.patch) | When emulation falls behind, Peel tracks the rendering work that feeds the top screen. It can skip that work and reuse the last image while the lower screen continues to update. This serves a different purpose from Zest, which fills repeated frames. |
| [0.75× rendering for 3D scenes](../tools/peeledos/v8.2/core/09-draw-staging-and-resolution-steps.patch) | Peel adds a below-native option for the handheld. It reduces selected 3D targets while keeping the output at 1×. RF already supported quarter steps above 1×. |
| [GLES vertex upload cache](../tools/peeledos/v8.3/core/13-vertex-cache.patch) | Peel tracks changes to memory pages so later draws can reuse unchanged vertex uploads. This cache operates across draws, separately from the PICA vertex cache. |
| [Dual-screen pause menu](../tools/peeledos/v8.6/peel/pmenu.h) and [screen fit](../tools/peeledos/v8.2/peel/peel-screen-fit.patch) | The top panel keeps the game visible while the lower panel shows controls in the system style. The frontend also handles fitting the game image to the physical panel. |
| [Korean Shin Megami Tensei IV fix](../tools/peeledos/peel-smtiv-kr-ghosting.patch) | Peel checks the title ID and instruction signature before aligning the bloom effect with the 400 × 240 image. The correction preserves bloom. |

The [Panfrost job scheduling change](../tools/peeledos/v8.2/mesa/mesa26-panfrost-jm-overlap.patch) and [Mesa queue and fence changes](../tools/peeledos/v8.6/mesa/) are RG DS Plus patches to Mesa. They run in the driver, outside the emulator core.

## Adapted from the RF base

| Existing work | Peel integration |
| --- | --- |
| Qualcomm's Snapdragon Game Super Resolution 1, already in [RF's Vulkan presentation shader](https://github.com/rfandango/azahar-rf/blob/249b6c58e719dddc5a4aad1b5d2d432047e42320/src/video_core/host_shaders/vulkan_present_sgsr1.frag) | [Peel's GLES port](../tools/peeledos/sgsr/peel-sgsr.patch) filters the finished image and exposes both SGSR 1 options. Qualcomm's [BSD 3-Clause notice](../tools/peeledos/sgsr/LICENSE-SGSR.txt) applies to the shader. |
| [RF's Vulkan texture layout conversion](https://github.com/rfandango/azahar-rf/blob/249b6c58e719dddc5a4aad1b5d2d432047e42320/src/video_core/host_shaders/format_reinterpreter/vulkan_relayout.comp) | [Peel v8.4 GLES port](../tools/peeledos/v8.4/core/core-8.3-to-8.4.patch) uses a draw to convert supported layouts on the GPU, avoiding a trip through CPU memory. |
| [Quarter-step internal resolutions](https://github.com/rfandango/azahar-rf/commit/37e5e8b880b074c3a579e946ad1eac9af6953a1e) | Peel connected the existing scale system to its [GLES rendering path](../tools/peeledos/v8.2/core/09-draw-staging-and-resolution-steps.patch) and [device menu](../tools/peeledos/v8.2/menu/01-resolution-steps-ui.patch). |

## Similar results, different implementations

Commit dates show when changes were recorded. They do not establish who first had an idea. The table compares the code paths in each project.

| Goal | Azahar RF after the fork | Peel |
| --- | --- | --- |
| Reduce vertex shader branching | [Dec 3, 2026](https://github.com/rfandango/azahar-rf/commit/26efa043027e0dd096a1433920aaf96cb9e3be9a) · RF checks whether jumps go forward and guards the resulting blocks with a destination variable. | [Dec 9, 2026](../tools/peeledos/v8.3/core/14-vs-straight-jumps.patch) · Peel records generated blocks, follows a known path and emits the blocks in that order. It keeps the dispatcher when it cannot resolve the path. |
| Average pixels during downscaling | [Dec 2, 2026](https://github.com/rfandango/azahar-rf/commit/1f3d329b4d90b7a2aea0d05c0c81bfd7a32eac98) · RF uses Vulkan blits to average pixels when halving a display transfer. | [Dec 5, 2026](../tools/peeledos/peel-box-downscale.patch) · For supported tiled RGBA8 transfers, a GLES shader fetches four guest texel centers and truncates the average to eight bits per channel. |
| Reduce first-use shader stalls | [RF stand-in shaders](https://github.com/rfandango/azahar-rf/commit/51165d5584d936229a707ac58da0dd48dd4d3f8f) provide a temporary Vulkan shader while a pipeline builds. | [Peel's optional skip mode](../tools/peeledos/v8.1/core/04-shader-freeze-mode3.patch) can omit eligible draws while a GLES program compiles. Waiting is the r20 default. |

Two other features can look similar in a video. [RF's Ocarina of Time mod](https://github.com/rfandango/azahar-rf/commit/266f1c09af07a4b9da51cf545551cfe57c57f13d) targets a specific game, while Zest works from finished images. [RF's command list replay](https://github.com/rfandango/azahar-rf/commit/a9c956ba90f2da60ffd0faebbeebe92e94f370e3) reuses results when a command list is unchanged. Peel's automatic frame skipping responds to emulation falling behind.

## Later upstream patches in the r21 candidate

These changes are direct backports and are **outside the v8.6 / r20 release**.

- [Azahar RF ARM64 PICA shader JIT](https://github.com/rfandango/azahar-rf/commit/b6b716b9e472145f2107773e83e562b73bd71870) fixes stack handling in nested calls and shader termination.
- [rfandango's Dynarmic changes](https://github.com/rfandango/dynarmic/compare/0b57316755ef4b76e80a6232e6570145ec8332c5...2522a8b0b4eeede5c1afd65c8caf5d670c692df7) update ARM loop branches and progress under short time slices.
- [RF thread scheduling](https://github.com/rfandango/azahar-rf/commit/414db5921f105e86b3ad21b09ddc81eab4cc6a4f) contributes the case where the same thread keeps running.
- [RF save I/O fixes](https://github.com/rfandango/azahar-rf/commit/2e065be850459a13a652da8b37b22c8c7fb62f47) contribute selected file error checks and save metadata handling. The candidate retains Peel's file tracing.

See [third-party notices](../THIRD_PARTY.md), the [r20 runtime manifest](../tools/peeledos/peel-runtime.json) and [release source instructions](../tools/peeledos/v8.6/README.md).
