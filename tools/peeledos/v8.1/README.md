# PeeledOS v8.1 changes (tools/peeledos/v8.1)

v8.1 replaces three runtime files of v8.0 and nothing else of the system:

| File in the root filesystem | v8.0 | v8.1 |
| --- | --- | --- |
| `/usr/lib/peel/azahar_libretro.so` | `3048dd92e4e52ea3b9858297a14f89994d133b15351611f17c308ba628ce9694` | `951ac3bff02d6b23120065f4d17d80bf74c4dc4d4bcdc901271175a5d8a4b96b` |
| `/usr/lib/peel/mesa/libgallium-26.3.1.so` | `c6c336f0a7018aed4bcfa45818d910021985accd0003a4f5d8cf7c55da3cd661` | `8f90ac0d1667358af2a8d8952d971722f3f30803807b86c1c4bc215c2033e96f` |
| `/usr/libexec/banana/run-peel` | md5 `e3288f1e897f4c74d55b63b57b2712a2` | md5 `75694f3ab0b9767cbdfabd95303d0833` |

plus `/etc/banana/version` and `/usr/lib/peel/peel-runtime.json`. Kernel, device tree, `banana-ui` and the Peel frontend are the v8.0 files.

- `core/` holds the core patches in build order (applied on top of `tools/peeledos/r14/r13-to-r14.patch`); `core-r14-to-8.1.patch` is the five 8.1 patches in one file and `core-published-source-to-8.1.patch` is the whole way from the v8.0 source archive's `core/`.
- `mesa/mesa26-glthread-keep-index-range.patch` is the Mesa change (one file, `src/mesa/main/glthread_draw.c`).
- Keep `-DSHADER_CACHE_VERSION_PIN=b82e1fb660199119d9179f90487cd2f9` and do not touch dynarmic. `build-peel.py` applies `r13-to-r14.patch` once and stops on a tree that already has the 8.1 patches: build the 8.1 core with `build-core-8.1.sh` from the source archive.
- The `peel-8.1-source.tar.gz` release asset explains the verification (`VERIFY.txt`) and the build.
