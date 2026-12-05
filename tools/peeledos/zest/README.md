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
| `light/` | **Shipped in PeeledOS v7.9.** Five compute passes tuned for the Mali-G52: a one-dispatch luma pyramid (`zest-lum`), a whole-screen cut/flash check (`zest-cut`), a coarse-to-fine block search in which one 64-thread work group handles four 8x8 tiles (`zest-search`, quarter size then full size, half-pixel refinement), vector smoothing (`zest-smooth`) and per-pixel candidate selection with a blend fallback for cuts and flashes (`zest-render`). |
| `original/` | The first Zest: one `midpoint.comp` pass with a +/-4 px block search per 8x8 tile; repeats the previous picture when no match is found. |
| `new/` | Experimental, not shipped. The 3-pass design that `light/` was derived from; better PC scores than `original/` but too heavy on the Mali-G52. |

All variants share `framegen.h` and `peel-framegen.patch`; only the directory's
`framegen.c`, `*.comp` shaders and `test-framegen.c` differ. **To switch
implementations**, add a directory here with `framegen.c` (implementing
`framegen.h`), its shaders and `test-framegen.c`, record its frontend hash under
`frontend_sha256` in `../peel-runtime.json`, and change the one line
`"zest_variant": "light"` to the directory name. `build-peel.py` compiles the
selected directory and the packager checks the matching frontend hash.

## Measurements

RG DS Plus, Ultra Moon (a 30 fps game) at 1x, measured with a test frontend that
contained the variants (same Zest code as the release; not the release binary).
Shown = top-screen pictures per second, game = emulated frames per second (60 is
full speed), GPU = GPU time per generated frame:

| Scene | Off: shown / game | original: shown / game, GPU | light: shown / game, GPU |
| --- | --- | --- | --- |
| Title | 29.9-30.0 / 59.8-60.0 | 59.7 / 59.7-59.9, 9.4-12.8 ms | 59.3-59.4 / 59.3-59.4, 13.7 ms |
| Sea cutscene (with cuts) | 25.7-25.8 / 59.9 | 51.4 / 59.9, 8.3 ms | 51.6 / 59.9, 8.6 ms |
| Dialogue | 30.0 / 60.0 | 60.0 / 60.0, 8.3 ms | 60.0 / 60.0, 8.5 ms |

The earlier `new/` variant took 25-29 ms per generated frame and slowed the game
to 75-80%. The light variant also costs 3.2-4.2 ms of main-thread CPU per
generated frame (original 1.5-2.1 ms). In Luigi's Mansion: Dark Moon, which runs
well below full speed on this handheld at 1x, the light variant's GPU time was
11.3 ms median with peaks of 23-34 ms (95th percentile), and game fps in one
scene was 19.5-21.2 with Zest against 20.3-22.7 with it off (original Zest: 21.7).

PC holdout test on captured frames (llvmpipe, every other real frame hidden and
regenerated; 13 scenes from two games):

| Variant | PSNR | SSIM |
| --- | --- | --- |
| original | 25.88 dB | 0.810 |
| new | 28.40 dB | 0.871 |
| light | 28.34 dB | 0.869 |

These are picture-quality scores, not handheld speed.

`make pc-check` (default `VARIANT=light`, the shipped one) builds
`test-framegen` for an EGL/GLES 3.1 context such as Mesa llvmpipe and checks
camera pans, null frame repeats, scene-cut blending and bottom-screen isolation.
For `light/`, a few pixels on the outer ring of the checked area may differ by
at most 8 levels per channel; everything inside must match exactly:

```sh
LIBGL_ALWAYS_SOFTWARE=1 make pc-check VARIANT=light CPPFLAGS=-I/path/to/mesa/include
```

## Known limits

Motion beyond the search range (very fast camera turns), transparent or rotating
effects can look soft for one generated frame; whole-screen cuts and flashes are
shown as a blend of the two real frames. Generation adds about 8-14 ms of GPU
time per generated frame on the Mali-G52 and can lower the speed of games that
are already GPU-bound or below full speed. Fast-forward disables generation.
