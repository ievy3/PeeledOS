#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 7 ]]; then
    echo "Usage: bash $0 BASE_CARD.img.gz BASE.update.tar ZRAM.update.tar MESA_DESTDIR PEEL_RUNTIME_DIR ARM64_BANANA_UI OUTPUT_DIR" >&2
    exit 2
fi

repo=$(cd "$(dirname "$0")/../.." && pwd)
version=$(cat "$repo/VERSION")
card_archive=$(realpath -e "$1")
base_archive=$(realpath -e "$2")
kernel_archive=$(realpath -e "$3")
mesa_lib=$(realpath -e "$4/usr/lib")
peel_runtime=$(realpath -e "$5")
menu_binary=$(realpath -e "$6")
mkdir -p "$7"
output=$(realpath -e "$7")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

image="PeeledOS-${version##*-peeled.}-rgds-plus.img.gz"
package="banana-rgds-plus-$version.update"
for name in "$image" "$package.tar" SHA256SUMS SHA256SUMS-rgds-plus.txt; do
    if [[ -e "$output/$name" ]]; then
        echo "Output already exists: $output/$name" >&2
        exit 1
    fi
done

dtb=rk3568-anbernic-rg-ds-plus.dtb
for kind in base kernel; do
    mkdir "$work/$kind"
    archive=$base_archive
    [[ $kind != kernel ]] || archive=$kernel_archive
    tar -xf "$archive" -C "$work/$kind" --strip-components=1
    (
        cd "$work/$kind"
        test "$(cat board)" = rgds-plus
        sha256sum --check sha256sums
        test -s Image && test -s "$dtb" && test -s rootfs.squashfs
    )
done

unsquashfs -no-progress -d "$work/rootfs" "$work/base/rootfs.squashfs"
unsquashfs -no-progress -d "$work/kernel-root" "$work/kernel/rootfs.squashfs" lib/modules
root="$work/rootfs"
mv "$root/lib/modules" "$work/base-modules"
cp -a "$work/kernel-root/lib/modules" "$root/lib/"
install -m 0755 "$repo/system/rootfs/etc/init.d/rcS" "$root/etc/init.d/rcS"
install -m 0755 "$repo/system/rootfs/usr/libexec/banana/zram" "$root/usr/libexec/banana/zram"
install -m 0755 "$repo/system/rootfs/usr/libexec/banana/update" "$root/usr/libexec/banana/update"
install -m 0755 "$menu_binary" "$root/usr/bin/banana-ui"
install -D -m 0644 "$repo/system/rootfs/usr/share/licenses/banana-ui/Zstandard.txt" "$root/usr/share/licenses/banana-ui/Zstandard.txt"
install -D -m 0644 "$repo/ui/assets/lang/ko.tsv" "$root/usr/share/banana/lang/ko.tsv"
credits="$root/etc/banana/credits.txt"
{
    cat "$repo/tools/peeledos/credits.txt"
    if [[ -f "$credits" ]]; then
        printf '\n'
        sed 's/^\[/[BananaOS /' "$credits"
    fi
} > "$work/credits.txt"
install -m 0644 "$work/credits.txt" "$credits"
install -d "$root/usr/share/banana/splash/peeled"
for asset in logo console-dark console-light; do
    install -m 0644 "$repo/ui/assets/rnds/$asset@"{1x,1.6x}.png "$root/usr/share/banana/rnds/"
done
install -m 0644 "$repo/ui/assets/rnds/systems.cfg" "$root/usr/share/banana/rnds/systems.cfg"
install -D -m 0644 "$repo/ui/assets/rnds/icons/3ds.png" "$root/usr/share/banana/rnds/icons/3ds.png"
install -m 0644 "$repo/ui/assets/splash/peeled/"*.png "$root/usr/share/banana/splash/peeled/"
printf '%s\n' "$version" > "$root/etc/banana/version"

# Swap the EGL, GLES, GBM and Gallium runtime as a set.
test -s "$mesa_lib/libgallium-26.3.1.so"
test -s "$mesa_lib/gbm/dri_gbm.so"
for library in EGL GLESv2 gbm; do
    test -L "$mesa_lib/lib$library.so"
    cp -a "$mesa_lib/lib$library.so"* "$root/usr/lib/"
done
cp -a "$mesa_lib/libgallium-26.3.1.so" "$root/usr/lib/"
cp -a "$mesa_lib/gbm/dri_gbm.so" "$root/usr/lib/gbm/"
rm -f "$root/usr/lib/libgallium-25.0.7.so"

test -s "$peel_runtime/peel" && test -s "$peel_runtime/azahar_libretro.so"
install -d "$root/usr/lib/peel" "$root/usr/share/licenses/peel"
install -m 0755 "$peel_runtime/peel" "$root/usr/lib/peel/peel"
install -m 0644 "$peel_runtime/azahar_libretro.so" "$root/usr/lib/peel/azahar_libretro.so"
install -m 0644 "$peel_runtime/LICENSE.txt" "$root/usr/share/licenses/peel/Azahar.txt"
install -m 0644 "$repo/tools/peeledos/peel-core-options.cfg" "$root/usr/lib/peel/core-options.cfg"
install -m 0755 "$repo/system/rootfs/usr/libexec/banana/run-peel" "$root/usr/libexec/banana/run-peel"
if grep -qxF '[3ds]' "$root/etc/banana/systems.conf"; then
    echo "Base image already defines the 3DS shelf" >&2
    exit 1
fi
printf '\n' >> "$root/etc/banana/systems.conf"
cat "$repo/tools/peeledos/peel.system" >> "$root/etc/banana/systems.conf"
printf '\n' >> "$root/etc/banana/systems.history"
cat "$repo/tools/peeledos/peel.history" >> "$root/etc/banana/systems.history"

mkdir "$work/$package"
slot="$work/$package"
cp "$work/kernel/"{Image,"$dtb",board} "$slot/"
printf '%s\n' "$version" > "$slot/VERSION"
mksquashfs "$root" "$slot/rootfs.squashfs" -comp lz4 -Xhc -b 131072 -noappend -no-progress
test "$(stat -c %s "$slot/rootfs.squashfs")" -le 268435456
( cd "$slot" && sha256sum Image "$dtb" rootfs.squashfs > sha256sums )
tar -C "$work" -cf "$work/$package.tar" "$package"

# Preserve the original card's GPT, U-Boot and second boot slot.
card="$work/card.img"
gzip -dc "$card_archive" > "$card"
sfdisk --json "$card" | python3 -c '
import json
import sys

table = json.load(sys.stdin)["partitiontable"]
parts = [(p["name"], p["start"], p["size"]) for p in table["partitions"]]
expected = [("boot", 32768, 131072),
            ("banana-root-a", 163840, 524288),
            ("banana-root-b", 688128, 524288)]
if table["sectorsize"] != 512 or parts != expected:
    sys.exit("Unexpected RG DS Plus card layout")
'
mtype -i "$card@@16M" ::/extlinux/extlinux.conf > "$work/extlinux.conf"
sed "s/@DTB@/${dtb%.dtb}/g" "$repo/buildroot/board/rgds/extlinux.conf.in" | diff - "$work/extlinux.conf"
for file in Image "$dtb"; do
    mcopy -o -i "$card@@16M" "$slot/$file" "::/a/$file"
    mtype -i "$card@@16M" "::/a/$file" | cmp - "$slot/$file"
done
dd if=/dev/zero of="$card" bs=1M seek=80 count=256 conv=notrunc status=none
dd if="$slot/rootfs.squashfs" of="$card" bs=1M seek=80 conv=notrunc status=none
cmp -n "$(stat -c %s "$slot/rootfs.squashfs")" -i 83886080:0 "$card" "$slot/rootfs.squashfs"
sfdisk --verify "$card"
gzip -n -6 -c "$card" > "$work/$image"
gzip -dc "$work/$image" | cmp - "$card"
( cd "$work" && sha256sum "$image" "$package.tar" > SHA256SUMS )
( cd "$work" && sha256sum "$package.tar" > SHA256SUMS-rgds-plus.txt )
cp "$work/"{"$image","$package.tar",SHA256SUMS,SHA256SUMS-rgds-plus.txt} "$output/"
