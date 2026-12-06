#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 3 ]]; then
    echo "Usage: bash $0 MESA_26_3_1_SOURCE AARCH64_CROSS_FILE BUILD_DIR" >&2
    exit 2
fi

here=$(cd "$(dirname "$0")" && pwd)
source=$(realpath -e "$1")
cross=$(realpath -e "$2")
mkdir -p "$3"
work=$(realpath -e "$3")
test "$(cat "$source/VERSION")" = 26.3.1
for tool in mesa_clc vtn_bindgen2 panfrost_compile; do
    command -v "$tool" >/dev/null || { echo "Missing native Mesa tool: $tool" >&2; exit 1; }
done

(
    cd "$source"
    for patch in "$here/mesa-26.3.1-panfrost.patch" "$here/r14/mesa-bocache-glthread.patch"; do
    if ! git apply --reverse --check "$patch" 2>/dev/null; then
        git apply "$patch"
    fi
    done
)

meson setup "$work/build" "$source" --cross-file "$cross" \
    --prefix /usr --libdir lib --buildtype release -Db_ndebug=true \
    -Dgallium-drivers=panfrost -Dvulkan-drivers= -Dplatforms= \
    -Dllvm=disabled -Dglx=disabled -Dglvnd=disabled -Degl=enabled \
    -Dgbm=enabled -Dopengl=true -Dgles1=disabled -Dgles2=enabled \
    -Dgallium-va=disabled -Dgallium-rusticl=false -Dmicrosoft-clc=disabled \
    -Dvideo-codecs= -Dxmlconfig=disabled -Dexpat=disabled -Dzstd=disabled \
    -Dvalgrind=disabled -Dlibunwind=disabled -Dlmsensors=disabled \
    -Dbuild-tests=false -Dtools= -Dmesa-clc=system -Dprecomp-compiler=system \
    -Dinstall-mesa-clc=false -Dinstall-precomp-compiler=false
meson compile -C "$work/build"
DESTDIR="$work/stage" meson install -C "$work/build" --no-rebuild --strip
