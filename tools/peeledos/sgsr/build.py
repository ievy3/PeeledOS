"""Apply the optional SGSR OpenGL patch to an r12 source copy and build its core."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess

HERE=Path(__file__).resolve().parent
CACHE_PIN="b82e1fb660199119d9179f90487cd2f9"

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path,help="isolated r12 source directory containing core/")
    parser.add_argument("settings",type=Path,help="rt11/r12 build-command JSON")
    parser.add_argument("build",type=Path)
    args=parser.parse_args()
    source=args.source.resolve()
    build=args.build.resolve()
    options=json.loads(args.settings.read_text(encoding="utf-8"))["cache"]
    if options.get("SHADER_CACHE_VERSION_PIN")!=CACHE_PIN or options.get("ENABLE_BUILTIN_KEYBLOB")!="OFF":
        parser.error("Keep the r12 shader-cache pin and disabled built-in key blobs")
    patch=HERE/"peel-sgsr.patch"
    command=["patch","-p1","--batch","--fuzz=0","-i",str(patch)]
    reverse=subprocess.run([*command,"--reverse","--force","--dry-run"],cwd=source/"core",capture_output=True)
    if reverse.returncode:
        subprocess.run([*command,"--forward","--dry-run"],cwd=source/"core",check=True)
        subprocess.run([*command,"--forward"],cwd=source/"core",check=True)
    options=dict(options,CMAKE_TOOLCHAIN_FILE=str(source/"aarch64.cmake"))
    subprocess.run(["cmake","-S",str(source/"core"),"-B",str(build),"-G","Ninja",*[f"-D{k}={v}" for k,v in options.items()]],check=True)
    subprocess.run(["cmake","--build",str(build),"--target","azahar_libretro","--parallel","6"],check=True)
    shutil.copy2(build/"bin/Release/azahar_libretro.so",build/"azahar_libretro-sgsr.so")

if __name__=="__main__":main()
