# SGSR 1 for Peel's OpenGL renderer

This optional r12 patch adds Snapdragon Game Super Resolution 1 to the existing
OpenGL/GLES presentation pass. It reuses the BSD-licensed algorithm already
present in r12's Vulkan renderer. It does not change the guest CPU, emulated
GPU timing, game-specific rendering, or shader-cache version pin.

SGSR renders the game at the selected internal resolution and filters its final
picture into a larger output. For example, **1x internal + SGSR** produces an
800x480 top screen from a 400x240 rendered picture. This is not native 2x
rendering, and it does not guarantee higher FPS. CPU-limited games may gain
little or nothing; filtering adds GPU work compared with ordinary 1x output.

## Controls

PeeledOS includes Settings > Nintendo DS / 3DS > Nintendo 3DS >
**Screen upscaling**. It offers existing setting, Off, SGSR 1, and SGSR 1 with
edge direction. The choice applies on the next launch. The updated launcher
writes overrides into a temporary options file and leaves the selected source
options file intact. This menu requires the new UI/launcher build and the
SGSR-enabled core; adding source code does not update an already installed OS.

The core also accepts these libretro options directly:

```ini
citra_resolution_factor = "1"
citra_screen_upscaling = "sgsr1"
citra_output_resolution_factor = "auto"
citra_screen_upscaling_sharpness = "100"
citra_screen_upscaling_bottom = "disabled"
```

| Option | Values | Default |
| --- | --- | --- |
| `citra_screen_upscaling` | `off`, `sgsr1`, `sgsr1_edge` | `off` |
| `citra_output_resolution_factor` | `auto`, `2` | `auto` |
| `citra_screen_upscaling_sharpness` | `50`, `100`, `150`, `200` | `100` |
| `citra_screen_upscaling_bottom` | `disabled`, `enabled` | `disabled` |

Auto output follows internal resolution when SGSR is off and uses at least 2x
output when SGSR is on. Explicit `2` also permits a bilinear comparison at the
same output dimensions. Neither setting lowers the internal resolution.
Restart the game after changes. SGSR skips source images already as large as
the output, uses actual texture sizes and screen subrectangles, and preserves
normal bottom-screen filtering unless explicitly enabled. Stereo compositing
and custom postprocessing retain their existing shaders.

## Build

Use an isolated copy of the published r12 source with `core/` and `aarch64.cmake`
and the existing rt11/r12 build settings. Keep the original source and installed
core available for comparison.

```sh
python3 tools/peeledos/sgsr/build.py /path/to/r12-copy \
  /path/to/rt11-build-command.json /path/to/sgsr-build
```

The script applies `peel-sgsr.patch` with zero fuzz and preserves the cache pin
`b82e1fb660199119d9179f90487cd2f9` and `ENABLE_BUILTIN_KEYBLOB=OFF`.
It produces `azahar_libretro-sgsr.so`. The r12 Peel frontend can use this core;
no frontend rebuild is required.

## Validation

The AArch64 r12 core and a host PeeledOS UI were built locally. The host GLES
fixture checks both SGSR variants, exact disabled-path equivalence to bilinear,
native-size bypass, uniform colors, and atlas-boundary isolation. Headless UI
tests at 1024x768 and 640x480 check selecting and persisting SGSR 1 and help text
layout. Launcher tests cover overrides, invalid values, source preservation,
and UI/game language separation.

On RG DS Plus/Mali-G52, both shader fixtures passed. A short Ultra Moon field
comparison took 12.04 s with 1x + SGSR, 12.18 s at ordinary 1x, and 16.25 s at
native 2x for the same 720-call interval (one run each). The ordinary 1x and
SGSR runs were both near the speed limit; this is a resolution/quality tradeoff,
not native 2x detail at 1x cost. The bottom screen matched the original picture
after nearest-neighbor enlargement.

The follow-up local installation integrates this core into the normal launcher
and installed ARM64 menu. Off, SGSR 1 and the edge-direction mode were saved by
the installed menu and exercised through the normal launch path with isolated
test data. All three loaded the SGSR core and the existing bundled Mesa 26.3.1,
then exited cleanly. Default upscaling remains Off; resolution and language are
preserved. The old r12 core and previous OS slot remain available for rollback.
The final local OS is `0.6.0.1-peeled.v7.8-sgsr.2`. Revision 1 was superseded
after an integration check caught a missing bundled-Mesa environment setting.
Launcher regression coverage now checks that setting with the SGSR override.

Full device validation status and measurements are recorded separately under
`H:/program/rgdsplus_3ds project/tests/peel-sgsr-20261205/`. PC software-renderer
timings are not RG DS Plus performance measurements. The short stationary
comparison does not establish sustained performance or benefits in other games.
Installation evidence is under
`H:/program/rgdsplus_3ds project/tests/peel-sgsr-install-20261205/`.

The shader is derived from the existing r12 adaptation of
[Qualcomm's SGSR 1](https://github.com/SnapdragonGameStudios/snapdragon-gsr/tree/main/sgsr/v1).
Keep `LICENSE-SGSR.txt` with source and binary distributions. The surrounding
Peel/Azahar core retains its existing GPL terms.
