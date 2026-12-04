"""Build Peel r12 from the unpacked rt11 release sources and build settings."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
CORE_PATCHES = (
    "peel-native-downscale.patch",
    "peel-box-downscale.patch",
    "peel-smtiv-kr-ghosting.patch",
)
CACHE_PIN = "b82e1fb660199119d9179f90487cd2f9"


def apply_patch(source, name):
    args = ["patch", "-p1", "--batch", "--fuzz=0", "-i", str(HERE / name)]
    reverse = subprocess.run(
        [*args, "--reverse", "--force", "--dry-run"], cwd=source, capture_output=True
    )
    if reverse.returncode:
        subprocess.run([*args, "--forward", "--dry-run"], cwd=source, check=True)
        subprocess.run([*args, "--forward"], cwd=source, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="unpacked rt11 directory with core/ and peel/")
    parser.add_argument("settings", type=Path, help="rt11-build-command.json")
    parser.add_argument("build", type=Path)
    parser.add_argument("--frontend-only", action="store_true", help="reuse the already verified r12 core")
    parser.add_argument("--cc", default="aarch64-linux-gnu-gcc")
    parser.add_argument("--strip", default="aarch64-linux-gnu-strip")
    args = parser.parse_args()
    source = args.source.resolve()
    build = args.build.resolve()
    settings = json.loads(args.settings.read_text(encoding="utf-8"))
    options = settings["cache"]
    if options.get("SHADER_CACHE_VERSION_PIN") != CACHE_PIN or options.get("ENABLE_BUILTIN_KEYBLOB") != "OFF":
        parser.error("r12 requires the rt11 shader-cache pin and disabled built-in key blobs")
    for name in CORE_PATCHES:
        apply_patch(source / "core", name)
    apply_patch(source, "peel-menu-language.patch")
    build.mkdir(parents=True, exist_ok=True)
    if not args.frontend_only:
        options = dict(options, CMAKE_TOOLCHAIN_FILE=str(source / "aarch64.cmake"))
        subprocess.run(["cmake", "-S", str(source / "core"), "-B", str(build / "core"),
                        "-G", settings["generator"], *[f"-D{k}={v}" for k, v in options.items()]], check=True)
        subprocess.run(["cmake", "--build", str(build / "core"), "--target", settings["target"],
                        "--parallel", str(settings["jobs"])], check=True)
        shutil.copy2(build / "core/bin/Release/azahar_libretro.so", build / "azahar_libretro.so")

    # Copy only architecture-neutral headers, as in the rt11 frontend build.
    inc = build / "include"
    inc.mkdir(exist_ok=True)
    for name in ("alsa", "libdrm"):
        shutil.copytree(Path("/usr/include") / name, inc / name, dirs_exist_ok=True)
    for name in ("xf86drm.h", "xf86drmMode.h"):
        shutil.copy2(Path("/usr/include") / name, inc / name)
    subprocess.run([args.cc, "-O2", "-mcpu=cortex-a55", "-o", str(build / "peel"),
                    str(source / "peel/peel.c"),
                    "-I" + str(source / "core/externals/libretro-common/libretro-common/include"),
                    "-isystem", str(inc), "-isystem", str(inc / "libdrm"),
                    "-L/usr/lib/aarch64-linux-gnu", "-ldrm", "-lasound", "-ldl", "-lm", "-lpthread"], check=True)
    subprocess.run([args.strip, str(build / "peel")], check=True)


if __name__ == "__main__":
    main()
