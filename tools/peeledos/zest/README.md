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
| `new/` | Default. Three compute passes (`zest-search`, `zest-smooth`, `zest-render`): coarse-to-fine block search with temporal candidates and half-pixel refinement, vector smoothing, per-pixel candidate selection, and a gradual blend fallback for scene cuts and flashes. |
| `original/` | The first Zest: one `midpoint.comp` pass with a +/-4 px block search; repeats the previous picture when no match is found. |

Both share `framegen.h` and `peel-framegen.patch`, so the Peel frontend is the same
apart from the interpolator. **To switch variants, change one line** in
`../peel-runtime.json`: `"zest_variant": "new"` to `"zest_variant": "original"`.
`build-peel.py` compiles the selected variant, and the packager checks the
frontend hash recorded for that variant in the same file.

## PC checks

Holdout test on captured frames (llvmpipe, every other real frame hidden and
regenerated; 13 scenes from two games, mean of all scenes):

| | PSNR | SSIM | Worst 16x16 tile error |
| --- | --- | --- | --- |
| original | 25.88 dB | 0.810 | 51.1 |
| new | 28.40 dB | 0.871 | 39.6 |

Luigi's Mansion: Dark Moon scenes (a 60 fps game, so the holdout matches the real
30 to 60 job): 29.56 dB with the original, 31.23 dB with the new variant.
The new variant needs more GPU work (about 2.2x the original on llvmpipe; three
dispatches and about 280 KB of extra GPU memory). Its cost on the RG DS Plus
Mali-G52 still has to be measured on the device.

`make pc-check` (or `make pc-check VARIANT=original`) builds `test-framegen` for
an EGL/GLES 3.1 context such as Mesa llvmpipe and checks camera pans, null frame
repeats, bottom-screen isolation and scene-change handling:

```sh
LIBGL_ALWAYS_SOFTWARE=1 make pc-check CPPFLAGS=-I/path/to/mesa/include
```

## Known limits

Very fast camera turns or zooms beyond the search range, transparent or rotating
effects and light changes fall back to a blend and can look soft. A true cut can
show one blended picture (16 ms). Fast-forward disables generation.
