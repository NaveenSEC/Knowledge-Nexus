#!/usr/bin/env bash
# Build the lab extras with the toolchain of an already-built Buildroot tree.
#   ./make_extras.sh ~/br/buildroot/output
# Produces:
#   overlay/usr/bin/bootmark      (add overlay/ as BR2_ROOTFS_OVERLAY, then 'make' in Buildroot)
#   initramfs.cpio.gz             (variant C: copy to the SD card's boot partition)
set -euo pipefail
BR_OUT=${1:?usage: $0 <buildroot output dir>}
cd "$(dirname "$0")"

CC=$(ls "$BR_OUT"/host/bin/aarch64-buildroot-linux-*-gcc 2>/dev/null | head -n1 || true)
[ -n "$CC" ] || { echo "no Buildroot aarch64 gcc in $BR_OUT/host/bin (build Buildroot first)"; exit 1; }
echo "using $CC"

mkdir -p overlay/usr/bin
"$CC" -O2 -Wall -o overlay/usr/bin/bootmark bootmark.c

# ---- early initramfs: busybox + its libraries + bootmark + /init ----
R=initramfs-root
rm -rf "$R"; mkdir -p "$R"/{bin,sbin,lib,proc,sys,dev,newroot}
cp "$BR_OUT/target/bin/busybox" "$R/bin/"
for a in sh mount umount sleep switch_root cat echo; do ln -sf busybox "$R/bin/$a"; done
ln -sf ../bin/switch_root "$R/sbin/switch_root"
cp overlay/usr/bin/bootmark "$R/bin/"
# C library + dynamic loader from the Buildroot target (keeps it simple; a few MB)
cp -a "$BR_OUT"/target/lib/ld-*.so* "$R/lib/" 2>/dev/null || true
cp -a "$BR_OUT"/target/lib/libc.so* "$BR_OUT"/target/lib/libm.so* "$R/lib/" 2>/dev/null || true
[ -d "$BR_OUT/target/lib64" ] && ln -sf lib "$R/lib64"
cp init "$R/init"; chmod +x "$R/init"

( cd "$R" && find . | cpio -o -H newc --quiet ) | gzip -9 > initramfs.cpio.gz
ls -l overlay/usr/bin/bootmark initramfs.cpio.gz
echo "next: Buildroot 'make menuconfig' -> System configuration -> Root filesystem overlay = $(pwd)/overlay ; then 'make'"
