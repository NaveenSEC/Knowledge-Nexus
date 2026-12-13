#!/usr/bin/env bash
# Create an initramfs.
#   ./make_initramfs.sh tiny     -> /init = init.c (prints a message, powers off)
#   ./make_initramfs.sh busybox  -> /init = BusyBox shell script (interactive shell)
# Optional: EXTRA=path/to/file.ko to copy a kernel module into /lib/
set -euo pipefail
MODE="${1:-tiny}"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="${WORK:-$HOME/kernel-lab}"
ROOT="$WORK/rootfs-$MODE"
rm -rf "$ROOT"; mkdir -p "$ROOT"/{bin,sbin,dev,proc,sys,tmp,lib}
if [ "$MODE" = "tiny" ]; then
  gcc -static -Os -o "$ROOT/init" "$HERE/init.c"
else
  cp "$(command -v busybox)" "$ROOT/bin/busybox"      # needs the static busybox (busybox-static)
  for t in sh ls cat echo mount dmesg ps uname insmod rmmod lsmod poweroff free top grep head sleep; do
    ln -s busybox "$ROOT/bin/$t"; done
  cat > "$ROOT/init" <<'INIT'
#!/bin/sh
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev 2>/dev/null
echo "=== BusyBox shell on Linux $(uname -r). Try: dmesg | head, cat /proc/interrupts, ls /sys/bus, ps. 'poweroff -f' to exit ==="
[ -n "$(ls /lib/*.ko 2>/dev/null)" ] && echo "Modules in /lib: $(ls /lib/*.ko)"
if [ -x /lib/autorun.sh ]; then /lib/autorun.sh; poweroff -f; fi
exec /bin/sh
INIT
  chmod +x "$ROOT/init"
  [ -n "${EXTRA:-}" ] && cp $EXTRA "$ROOT/lib/"
fi
(cd "$ROOT" && find . | cpio -o -H newc 2>/dev/null | gzip -9) > "$WORK/initramfs-$MODE.cpio.gz"
ls -lh "$WORK/initramfs-$MODE.cpio.gz"
