#!/usr/bin/env bash
# Build the split-IFS lab images on the QNX host (Linux or WSL2).
# Needs: source ~/qnx800/qnxsdp-env.sh ; export BSP_ROOT_DIR=<your extracted BSP>
#        ; BSP already built once with 'make' (so $BSP_ROOT_DIR/install exists)
set -euo pipefail
: "${QNX_TARGET:?run: source ~/qnx800/qnxsdp-env.sh}"
: "${BSP_ROOT_DIR:?export BSP_ROOT_DIR=<path to the extracted Pi 4 BSP>}"
cd "$(dirname "$0")"

# 32 MB of random data: random so that compression cannot hide its size
[ -f payload.bin ] || head -c 32M /dev/urandom > payload.bin

qcc -Vgcc_ntoaarch64le -O2 -Wall -o bootmark bootmark.c

# primary: bootable (has [virtual=aarch64le,raw]) -> the Pi firmware loads it
mkifs -v -r"$BSP_ROOT_DIR/install" primary.build ifs-rpi4.bin
# secondary: not bootable (no bootstrap) -> tell mkifs the CPU type
PROCESSOR=aarch64le mkifs -v -r"$BSP_ROOT_DIR/install" secondary.build secondary.ifs

echo; ls -l ifs-rpi4.bin secondary.ifs
echo "Copy BOTH files to the FAT partition of the SD card (config.txt keeps kernel=ifs-rpi4.bin)."
