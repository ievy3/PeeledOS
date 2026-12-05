# Zest frame generation for Peel

Zest is Peel's own OpenGL ES 3.1 frame interpolation for the top screen. When a
game presents 30 frames per second, Peel repeats every picture once at 60 Hz.
With Zest enabled, Peel fills those repeated slots with a generated in-between
picture, so motion on the top screen is shown at up to 60 pictures per second.
The game itself still runs at its own speed; Zest does not make emulation faster.

Zest was written for Peel. The idea of generating in-between frames on the GPU
was inspired by Lossless Scaling's frame generation, but no code, shaders or
data from it (or from lsfg) are used.

## Use

PeeledOS: **Settings > Nintendo DS / 3DS > Nintendo 3DS > Frame generation**,
**Off** (default) or **On**. The choice applies the next time a game starts.
The launcher passes it to Peel as `PEEL_TOP_FRAMEGEN=1` (on) or `0` (off).
Without a menu choice it keeps the caller's `PEEL_TOP_FRAMEGEN`, otherwise off.

Zest only touches the top screen. It resets itself on fast-forward, pause menu,
long stalls and resolution changes, and only generates pictures when the game
repeats a frame. 60 fps games keep their real frames.

## Variants

| Directory | Description |
| --- | --- |
| `original/` | **Shipped in PeeledOS v7.9.** One `midpoint.comp` compute pass with a +/-4 px block search per 8x8 tile; repeats the previous picture when no match is found. |
| `new/` | Experimental, not shipped. Three passes (`zest-search`, `zest-smooth`, `zest-render`): coarse-to-fine search with temporal candidates and half-pixel refinement, vector smoothing, per-pixel candidate selection and a blend fallback for cuts and flashes. Better pictures on PC, but too heavy on the Mali-G52. |

All variants share `framegen.h` and `peel-framegen.patch`; only the directory's
`framegen.c` and `*.comp` shaders differ. **To switch implementations**, add a
directory here with `framegen.c` (implementing `framegen.h`), its shaders and
`test-framegen.c`, record its frontend hash under `frontend_sha256` in
`../peel-runtime.json`, and change the one line `"zest_variant": "original"` to
the directory name. `build-peel.py` compiles the selected directory and the
packager checks the matching frontend hash.

## Measurements

RG DS Plus, Ultra Moon (a 30 fps game) at 1x, measured with a test frontend that
contained both variants (same Zest code as the release; not the release binary):

| Scene | Off: shown / game fps | original: shown / game fps, GPU per generated frame | new: shown / game fps, GPU |
| --- | --- | --- | --- |
| Title | 30.0 / 59.9 | 59.6 / 59.7, 12.8-13.0 ms | 45.1-47.5 / 45.2-47.5, 25.5-29.4 ms |
| Sea cutscene | 25.8 / 59.9 | 51.2-51.4 / 59.7-59.9, 8.3 ms | 31.4-33.6 / 46.0-49.4, 24.7-28.7 ms |
| Dialogue | 30.0 / 60.0 | 60.0 / 60.0, 8.3 ms | 46.4-47.0 / 46.4-47.0, 25.1 ms |

The original keeps full game speed while doubling the shown pictures. The new
variant's search pass alone took about 21 ms per generated frame and slowed the
game to 75-80%. In Luigi's Mansion: Dark Moon, which runs well below full speed
on this handheld at 1x, Zest rarely has a repeated frame to fill; in one scene the
original lowered game fps from 22.8 to 19.8-21.6.

PC holdout test on captured frames (llvmpipe, every other real frame hidden and
regenerated; 13 scenes from two games): original 25.88 dB PSNR / 0.810 SSIM,
new 28.40 dB / 0.871. These are picture-quality scores, not handheld speed.

`make pc-check` (default `VARIANT=original`, the shipped one; `VARIANT=new` for the 3-pass one)
builds `test-framegen` for an EGL/GLES 3.1 context such as Mesa llvmpipe and checks
camera pans, null frame repeats and bottom-screen isolation:

```sh
LIBGL_ALWAYS_SOFTWARE=1 make pc-check VARIANT=original CPPFLAGS=-I/path/to/mesa/include
```

## Known limits

With the shipped original variant, motion beyond about 4 pixels per frame pair,
scene cuts and transparent or rotating effects fall back to repeating the
previous picture, so those moments look like plain 30 fps. Generation adds
about 8-13 ms of GPU time per generated frame on the Mali-G52 and can lower the
speed of games that are already GPU-bound. Fast-forward disables generation.
