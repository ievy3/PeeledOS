# PeeledOS v8.2 changes (tools/peeledos/v8.2)

v8.2 replaces these files of the v8.1 root filesystem and nothing else:

| File in the root filesystem | v8.1 | v8.2 |
| --- | --- | --- |
| `/usr/lib/peel/azahar_libretro.so` | `951ac3bff02d6b23120065f4d17d80bf74c4dc4d4bcdc901271175a5d8a4b96b` | `a8d927c2c6a65b906c26b91efdb448b0bfb8911bdeab62e574d59160c2c059fc` |
| `/usr/lib/peel/mesa/libgallium-26.3.1.so` | `8f90ac0d1667358af2a8d8952d971722f3f30803807b86c1c4bc215c2033e96f` | `8b1bdad76e3b0321a69a901af63995e0f00ecea719bdd24773369b515a956b38` |
| `/usr/lib/peel/peel` | `2ce44f9ae6df80672d76d5719eeb32966b13ed0b4a9e6e4516cb07b75471147a` | `c5d15d926bb65e98765768f6e42177793066af0ae87bf15f2cb976e0440fe083` |
| `/usr/bin/banana-ui` | `ef1626625d1b3d9c4a87472d0911a4cda1bbe6d9b55a4893fa367dde7833b0a1` | `b98851d58a4f82cc902ee197ee8d2d37d4e3dd84db270581b2d623a041f9d45b` |
| `/usr/share/banana/lang/ko.tsv` | `96f2591b8d1d6da6e26c3019d97092d03c9b33052f821bbc92fe2fd7db90deab` | `ebba989f1286eceb50fb86df69819eecca52505a4572d0eb03d656414686d325` |
| `/usr/libexec/banana/run-peel` | md5 `75694f3ab0b9767cbdfabd95303d0833` | md5 `c55a1bbb34dd54467fe9c95f39d787bc` |

plus `/etc/banana/version` and `/usr/lib/peel/peel-runtime.json`. Kernel, device tree and modules are the v8.0 files.

- `core/`: patches 06..11 in build order (applied to the 8.1 core tree), `core-8.1-to-8.2.patch` (06..11 in one file) and `core-published-source-to-8.2.patch` (the whole way from the v8.0 source archive's `core/`).
- `mesa/mesa26-panfrost-jm-overlap.patch`: the driver change (switch `PAN_JM_OVERLAP`, unset = v8.1 behaviour). The v8.1 keep-range patch is in `tools/peeledos/v8.1/mesa/`.
- `menu/`: the two menu patches; their result is already applied in `ui/` and `tools/peeledos/tests/` of this commit (the `run-peel` hunks are superseded by the committed launcher).
- `peel/peel-screen-fit.patch`: the frontend change, against `peel/peel.c` of the v8.0 source archive.
- The launcher turns on `PEEL_GL_FS_CONFIG_HOIST=1` (core) and `PAN_JM_OVERLAP=1` (driver, Peel process only) unless `/data/banana/settings.conf` says `peel_fs_hoist = off` or `peel_gpu_overlap = off`.
- Keep `-DSHADER_CACHE_VERSION_PIN=b82e1fb660199119d9179f90487cd2f9` and do not touch dynarmic. Build the 8.2 core with `build-core-8.2.sh` from the `peel-8.2-source.tar.gz` release asset, which also explains the verification (`VERIFY.txt`).
