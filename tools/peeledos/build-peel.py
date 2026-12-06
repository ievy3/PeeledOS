"""Build the PeeledOS v8.0 Peel runtime: r14 plus SGSR 1 presentation and Zest frame generation.

Start from the unpacked Peel r12 source (core/ and peel/) and its rt11 build settings.
The script applies the r12 patches, the SGSR core patch and the Zest frontend patch,
each with zero fuzz, and keeps the r12 shader-cache pin and disabled built-in key blobs.
"""

import argparse
from datetime import datetime
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
MANIFEST = json.loads((HERE / "peel-runtime.json").read_text(encoding="utf-8"))
# The Zest implementation compiled into Peel comes from peel-runtime.json ("zest_variant"): any
# directory under zest/ with framegen.c and its *.comp shaders: "light" (shipped in v7.9),
# "original" (one pass) or "new" (3-pass, too heavy on Mali-G52). The packager checks the matching frontend hash.
ZEST_VARIANT = MANIFEST["zest_variant"]
# The core embeds its configure time. Default SOURCE_DATE_EPOCH to the release core's build date
# so a rebuild from the same source path reproduces the recorded SHA-256 (see BUILD.md).
CORE_BUILD_DATE = MANIFEST.get("core_build_date")

_spec = importlib.util.spec_from_file_location("build_r12", HERE / "build-r12.py")
r12 = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(r12)


def apply_patch(source, patch):
    """Apply a patch once with zero fuzz; accept a tree where it is already applied."""
    args = ["patch", "-p1", "--batch", "--fuzz=0", "-i", str(patch)]
    reverse = subprocess.run([*args, "--reverse", "--force", "--dry-run"], cwd=source, capture_output=True)
    if reverse.returncode:
        subprocess.run([*args, "--forward", "--dry-run"], cwd=source, check=True)
        subprocess.run([*args, "--forward"], cwd=source, check=True)


def shader_includes(variant_dir, out):
    """Turn each compute shader into a C string literal include, as the Zest Makefile does."""
    out.mkdir(parents=True, exist_ok=True)
    shaders = sorted(variant_dir.glob("*.comp"))
    if not shaders:
        raise SystemExit(f"No Zest shaders in {variant_dir}")
    for shader in shaders:
        (out / (shader.stem + ".inc")).write_text(json.dumps(shader.read_text(encoding="utf-8")) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", type=Path, help="unpacked Peel r12 source directory with core/ and peel/")
    parser.add_argument("settings", type=Path, help="rt11-build-command.json")
    parser.add_argument("build", type=Path)
    parser.add_argument("--gles-lib-dir", type=Path, required=True,
                        help="AArch64 directory with libGLESv2.so.2 to link against (the dedicated Mesa stage)")
    parser.add_argument("--gles-include", type=Path,
                        help="directory with GLES3/gl31.h (default: <source>/mesa/include)")
    parser.add_argument("--frontend-only", action="store_true", help="reuse an already verified core")
    variants = sorted(d.name for d in (HERE / "zest").iterdir() if (d / "framegen.c").is_file())
    parser.add_argument("--zest", choices=variants, default=ZEST_VARIANT,
                        help="Zest implementation directory under zest/ (default from peel-runtime.json)")
    parser.add_argument("--cc", default="aarch64-linux-gnu-gcc")
    parser.add_argument("--strip", default="aarch64-linux-gnu-strip")
    args = parser.parse_args()
    source = args.source.resolve()
    build = args.build.resolve()
    gles_include = (args.gles_include or source / "mesa/include").resolve()
    gles_lib = args.gles_lib_dir.resolve()
    if not (gles_include / "GLES3/gl31.h").is_file():
        parser.error(f"GLES3/gl31.h not found under {gles_include}")
    if not (gles_lib / "libGLESv2.so.2").exists():
        parser.error(f"libGLESv2.so.2 not found in {gles_lib}")
    settings = json.loads(args.settings.read_text(encoding="utf-8"))
    options = settings["cache"]
    if options.get("SHADER_CACHE_VERSION_PIN") != r12.CACHE_PIN or options.get("ENABLE_BUILTIN_KEYBLOB") != "OFF":
        parser.error("Peel requires the r12 shader-cache pin and disabled built-in key blobs")

    for name in r12.CORE_PATCHES:
        apply_patch(source / "core", HERE / name)
    apply_patch(source / "core", HERE / "sgsr/peel-sgsr.patch")
    apply_patch(source / "core", HERE / "r14/r13-to-r14.patch")
    apply_patch(source, HERE / "peel-menu-language.patch")
    apply_patch(source, HERE / "zest/peel-framegen.patch")

    build.mkdir(parents=True, exist_ok=True)
    if not args.frontend_only:
        env = dict(os.environ)
        if CORE_BUILD_DATE and "SOURCE_DATE_EPOCH" not in env:
            stamp = datetime.fromisoformat(CORE_BUILD_DATE.replace("Z", "+00:00"))
            env["SOURCE_DATE_EPOCH"] = str(int(stamp.timestamp()))
        core_options = dict(options, CMAKE_TOOLCHAIN_FILE=str(source / "aarch64.cmake"))
        subprocess.run(["cmake", "-S", str(source / "core"), "-B", str(build / "core"),
                        "-G", settings["generator"], *[f"-D{k}={v}" for k, v in core_options.items()]],
                       check=True, env=env)
        subprocess.run(["cmake", "--build", str(build / "core"), "--target", settings["target"],
                        "--parallel", str(settings["jobs"])], check=True, env=env)
        shutil.copy2(build / "core/bin/Release/azahar_libretro.so", build / "azahar_libretro.so")

    # Architecture-neutral headers only, as in the r12 frontend build.
    inc = build / "include"
    inc.mkdir(exist_ok=True)
    for name in ("alsa", "libdrm"):
        shutil.copytree(Path("/usr/include") / name, inc / name, dirs_exist_ok=True)
    for name in ("xf86drm.h", "xf86drmMode.h"):
        shutil.copy2(Path("/usr/include") / name, inc / name)
    variant = HERE / "zest" / args.zest
    zest_inc = build / "zest"
    if zest_inc.exists():
        shutil.rmtree(zest_inc)
    shader_includes(variant, zest_inc)
    shutil.copy2(variant / "framegen.c", zest_inc / "framegen.c")
    shutil.copy2(HERE / "zest/framegen.h", zest_inc / "framegen.h")
    subprocess.run([args.cc, "-O2", "-mcpu=cortex-a55", "-o", str(build / "peel"),
                    str(source / "peel/peel.c"), str(zest_inc / "framegen.c"),
                    "-I" + str(zest_inc),
                    "-I" + str(source / "core/externals/libretro-common/libretro-common/include"),
                    "-isystem", str(gles_include),
                    "-isystem", str(inc), "-isystem", str(inc / "libdrm"),
                    "-L/usr/lib/aarch64-linux-gnu", "-L" + str(gles_lib), "-Wl,--allow-shlib-undefined",
                    "-l:libGLESv2.so.2", "-ldrm", "-lasound", "-ldl", "-lm", "-lpthread"], check=True)
    subprocess.run([args.strip, str(build / "peel")], check=True)
    (build / "zest-variant.txt").write_text(args.zest + "\n")


if __name__ == "__main__":
    main()
