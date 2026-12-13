#!/usr/bin/env bash
# Boot the kernel in QEMU on the serial console (exit QEMU: Ctrl-A then X).
#   ./run_qemu.sh tiny|busybox [--gdb] [extra kernel args...]
#   --gdb : QEMU waits for GDB on tcp::1234 (see Linux-Kernel-QEMU-Lab.md)
set -euo pipefail
MODE="${1:-tiny}"; shift || true
WORK="${WORK:-$HOME/kernel-lab}"
GDB=()
if [ "${1:-}" = "--gdb" ]; then GDB=(-s -S); shift; fi
exec qemu-system-x86_64 -m 256M -smp 1 \
  -kernel "$WORK/linux/arch/x86/boot/bzImage" \
  -initrd "$WORK/initramfs-$MODE.cpio.gz" \
  -nographic -no-reboot "${GDB[@]}" \
  -append "console=ttyS0 panic=-1 nokaslr $*"
