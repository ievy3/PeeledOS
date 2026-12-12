# Peel r20 for PeeledOS v8.6

The [source archive](https://github.com/ievy3/PeeledOS/releases/download/v8.6/peel-8.6-source.tar.gz) includes the build scripts, final frontend sources, launcher and licenses. Follow README-SOURCE.md inside the archive.

- Apply [the core patch](core/core-8.4-to-8.6.patch) to the v8.4 Azahar core. It adds automatic top-screen frame skipping, small draw batching and geometry processing changes.
- Apply the [queue patch](mesa/mesa26-glthread-queue-size.patch) and then the [fence patch](mesa/mesa26-glthread-async-fence-q2.patch) to the v8.4 private Mesa source.
- Apply the [pause menu patch](peel/peel-pause-menu-os-style.patch) to the v8.3 frontend and include [pmenu.h](peel/pmenu.h). The menu uses the system fonts and FreeType.

The [runtime manifest](../peel-runtime.json) lists the shipped binaries and settings. Frame skipping is enabled by default. Set `peel_frameskip = off` in `/data/banana/settings.conf` to turn it off on the next launch.
