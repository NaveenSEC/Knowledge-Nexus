#!/usr/bin/env bash
# Build a small Linux kernel for QEMU (x86_64).
#   ./build_kernel.sh tiny   -> smallest bootable kernel (~0.9 MB, ~1.5 min on 2 cores)
#   ./build_kernel.sh lab    -> tiny + modules + debug info + ACPI (for BusyBox shell, modules, GDB)
# Needs: git gcc make flex bison bc libelf-dev libssl-dev (Ubuntu: see Linux-Kernel-QEMU-Lab.md)
set -euo pipefail
MODE="${1:-tiny}"
KVER="${KVER:-v6.12}"
WORK="${WORK:-$HOME/kernel-lab}"
mkdir -p "$WORK"; cd "$WORK"
[ -d linux ] || git clone --depth 1 --branch "$KVER" https://github.com/torvalds/linux.git linux
cd linux
make tinyconfig
CFG=./scripts/config
# What a boot to a serial console with an initramfs needs
$CFG --enable 64BIT --enable PRINTK --enable TTY \
     --enable SERIAL_8250 --enable SERIAL_8250_CONSOLE \
     --enable BLK_DEV_INITRD --enable RD_GZIP \
     --enable BINFMT_ELF --enable BINFMT_SCRIPT \
     --enable PROC_FS --enable SYSFS --enable DEVTMPFS --enable DEVTMPFS_MOUNT
if [ "$MODE" = "lab" ]; then
  # BusyBox shell, loadable modules, symbols, GDB debugging, clean power-off
  $CFG --enable MODULES --enable MODULE_UNLOAD --enable FUTEX --enable EPOLL \
       --enable SIGNALFD --enable TIMERFD --enable EVENTFD --enable SHMEM --enable TMPFS \
       --enable MULTIUSER --enable KALLSYMS --enable DEBUG_KERNEL \
       --enable DEBUG_INFO_DWARF_TOOLCHAIN_DEFAULT --disable DEBUG_INFO_REDUCED --enable GDB_SCRIPTS \
       --enable ACPI --enable PCI
fi
make olddefconfig
make -j"$(nproc)" bzImage
[ "$MODE" = "lab" ] && make -j"$(nproc)" modules   # creates Module.symvers for out-of-tree modules
ls -lh arch/x86/boot/bzImage
