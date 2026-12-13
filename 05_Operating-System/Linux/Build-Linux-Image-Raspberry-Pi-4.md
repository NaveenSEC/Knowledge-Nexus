# How to build a Linux image from scratch for Raspberry Pi 4 Model B (and measure its boot time)

[← Linux](README.md) · Same structure as the [QNX page](../QNX/Build-QNX-Image-Raspberry-Pi-4.md) · Hands-on hardening: [Home Lab guide 2](../../01_Home-Lab/02-Raspberry-Pi-Linux.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

This page builds a small Linux system for a **Raspberry Pi 4 Model B** with **Buildroot**, writes it to a microSD card and boots it. It then explains the boot flow step by step and finishes with a **boot-time lab**. The lab's variant C is the Linux version of the QNX split-IFS experiment: a tiny early **initramfs** starts the critical function before the full root filesystem is mounted.

![Linux on Raspberry Pi 4: build, boot flow and measuring points](Linux_Pi4_Boot_Flow.png)

## Three ways to get Linux onto a Pi 4

| Route | What you build | Effort | Use it when |
|---|---|---|---|
| **A. Raspberry Pi OS Lite** | Nothing: the ready-made image, written with Raspberry Pi Imager | 15 min | You want a normal Linux today (this is what [Home Lab guide 2](../../01_Home-Lab/02-Raspberry-Pi-Linux.md) uses) |
| **B. Buildroot**: *recommended "from scratch"* | The **complete SD-card image**: toolchain, kernel, BusyBox, root filesystem, all from source | 1–2 h (first build is the long part) | You want a small image you understand completely, like an ECU or gateway image |
| **C. Yocto / OpenEmbedded** (`meta-raspberrypi`, `MACHINE=raspberrypi4-64`) | A distribution with packages, SDK and update tooling | Half a day+, lots of disk | You need what production automotive Linux projects use; do it after B |

## What you need

| Item | Notes |
|---|---|
| Raspberry Pi 4 Model B (any RAM size) | Unlike QNX, Linux also runs on the 1 GB model |
| microSD card, 8 GB or more | The Buildroot image is small |
| 3.3 V USB-UART on pins 8/10/6 | Cable **C10/C11** in [Connections](../../01_Home-Lab/Connections.md); needed for the boot-time lab |
| **Build host: x86-64 Linux** | Ubuntu in WSL2 or in Oracle VirtualBox works; build on the Linux disk, not on a shared or `/mnt/c` folder |
| About 15 GB free disk, 4+ CPU cores | Buildroot downloads all sources and builds its own cross-compiler |

## Route B: build with Buildroot

### B1. Prepare the host (once)

```bash
sudo apt update
sudo apt install -y build-essential git rsync bc cpio unzip file wget python3 libncurses-dev
```

### B2. Get Buildroot

```bash
mkdir -p ~/br && cd ~/br
git clone https://git.buildroot.net/buildroot
cd buildroot
git branch -r | grep -E '\.x$' | tail -3     # long-term branches, one made each February
git checkout <latest>.x                      # e.g. origin/2026.02.x, if listed
```

### B3. Configure for the Pi 4 (64-bit)

```bash
make raspberrypi4_64_defconfig
make menuconfig          # optional: System configuration -> Root password, hostname, ...
```

The `raspberrypi4_64_defconfig` is the Buildroot configuration for the Pi 4 Model B in 64-bit mode. The board notes are in `board/raspberrypi/readme.txt`.

### B4. Build

```bash
make 2>&1 | tee build.log         # first build: toolchain + kernel + packages
ls -l output/images/sdcard.img
```

`output/images/` also holds the pieces the image is made from: `Image` (kernel), `bcm2711-rpi-4-b.dtb`, the `rpi-firmware/` files (`start4.elf`, `fixup4.dat`, `config.txt`, `cmdline.txt`, `overlays/`) and `rootfs.ext4`.

### B5. Write the card

- **Windows:** Raspberry Pi Imager → *Choose OS* → *Use custom* → `sdcard.img`. From WSL the file is at `\\wsl$\Ubuntu\home\<you>\br\buildroot\output\images\`.
- **Linux:** `sudo dd if=output/images/sdcard.img of=/dev/sdX bs=4M conv=fsync status=progress`. Check `/dev/sdX` with `lsblk` first: `dd` overwrites whatever you point it at.

The card now has two partitions:
- **p1** (FAT, boot): firmware, `config.txt`, `cmdline.txt`, `Image` and the device tree.
- **p2** (ext4): the root filesystem.

### B6. First boot

Open the serial console at **115200 8N1** and power on. Buildroot starts a login on the serial port and on HDMI. Log in as **`root`**: by default there is **no password**, so set one with `passwd` or in `menuconfig`.

```bash
uname -a                 # aarch64 kernel built by you
cat /proc/cmdline        # root=/dev/mmcblk0p2 rootwait console=...
dmesg | head -30         # kernel messages with [seconds.micro] timestamps
ls /etc/init.d           # BusyBox init scripts: rcS, S01..., S99...
```

### B7. Change the image and rebuild

| You want | Do |
|---|---|
| Add a package (e.g. dropbear SSH, can-utils) | `make menuconfig` → Target packages → `make` |
| Add your own files | Put them in a folder and set *System configuration → Root filesystem overlay* to it |
| Change the kernel config | `make linux-menuconfig` → `make` |
| Start over cleanly | `make clean && make` (keeps the downloads in `dl/`) |

---

## How Linux boots on the Pi 4

| Step | What happens | On your card |
|---|---|---|
| ① **Hardware** | The boot ROM and the EEPROM bootloader find the SD card | Pi 4 EEPROM |
| ② **Firmware (loader)** | `start4.elf` reads `config.txt`, then loads the kernel, device tree, overlays and the command line into RAM. With `initramfs <file> followkernel` it also loads an initramfs right after the kernel | p1: `start4.elf`, `config.txt`, `Image`, `.dtb`, `cmdline.txt` |
| ③ **Kernel** | Sets up the MMU, runs the driver initialisation (*initcalls*), finds the root device given by `root=` in `cmdline.txt` | `Image` |
| ④ **Early user space** (optional) | If there is an initramfs, the kernel runs its `/init` first. It can do work early, then mount the real root and `switch_root` to it | `initramfs.cpio.gz` (lab variant C) |
| ⑤ **init** | `/sbin/init` is PID 1. Buildroot uses **BusyBox init**: `/etc/inittab` → `/etc/init.d/rcS` runs `S01…S99` in order. Bigger distributions use **systemd**, which starts units in parallel | p2 |
| ⑥ **Applications** | Login, network, your services | p2 |

The `initramfs` option, and the `kernel` option that chooses the kernel file, are described in the [Raspberry Pi `config.txt` documentation](https://www.raspberrypi.com/documentation/computers/config_txt.html).

**QNX comparison:** QNX puts kernel, drivers and the boot script into **one IFS**. Linux keeps the kernel separate, and finds drivers and programs on a root filesystem. The early initramfs plays the role of QNX's small primary IFS.

---

## Lab: measure and shorten the boot time

**Goal:** measure power-on → *critical function ready* and power-on → *system fully up* for three versions of the same image.

| Variant | Change | Critical function starts in |
|---|---|---|
| **A. default** | Buildroot image + lab overlay | `S01critical`, the first init script on the root filesystem |
| **B. quiet** | `quiet` added to `cmdline.txt` | as A |
| **C. initramfs** | B + a tiny initramfs loaded by the firmware | the initramfs `/init`, **before** the root filesystem is mounted |

### Files in [`boot-time-lab/`](boot-time-lab/)

| File | What it is |
|---|---|
| [`bootmark.c`](boot-time-lab/bootmark.c) | Prints `MARK_<name> t=<ms>` using `CLOCK_BOOTTIME` (time since the kernel's clock started) |
| [`overlay/etc/init.d/S01critical`, `S99fullready`](boot-time-lab/overlay/etc/init.d/) | First and last init scripts: print `MARK_CRITICAL_READY` and `MARK_FULL_READY` |
| [`init`](boot-time-lab/init) | `/init` of the early initramfs: critical function, mount p2, `switch_root` |
| [`make_extras.sh`](boot-time-lab/make_extras.sh) | Builds `bootmark` with Buildroot's cross-compiler and packs `initramfs.cpio.gz` |
| [`boot_times.py`](../boot-timing/boot_times.py) | Shared laptop script: times the console lines over N power cycles |

### L1. Build the extras (once)

```bash
cd <repo>/05_Operating-System/Linux/boot-time-lab
./make_extras.sh ~/br/buildroot/output
cd ~/br/buildroot && make menuconfig      # System configuration -> Root filesystem overlay directories
                                          #   = <repo>/05_Operating-System/Linux/boot-time-lab/overlay
make                                      # rebuilds sdcard.img with bootmark + the two init scripts
```
Write the new `sdcard.img` to the card. On the FAT partition, add to `config.txt` and keep it for all variants:
```ini
uart_2ndstage=1      # firmware prints on the UART -> T0 close to power-on
```

### L2. Measure A, B and C

```bash
pip install pyserial
python boot_times.py --port COM5 --label default --runs 10
```
**B:** edit `cmdline.txt` on the FAT partition. It's one line; add ` quiet` at the end. Then:
```bash
python boot_times.py --port COM5 --label quiet --runs 10
```
**C:** copy `initramfs.cpio.gz` to the FAT partition and add this line to `config.txt`:
```ini
initramfs initramfs.cpio.gz followkernel
```
```bash
python boot_times.py --port COM5 --label initramfs --runs 10
python boot_times.py --compare
```

### L3. Record and interpret

| Marker (ms from T0, median of 10) | A. default | B. quiet | C. initramfs |
|---|---|---|---|
| INITRAMFS_START | — | — | |
| CRITICAL_READY | | | |
| ROOTFS_MOUNTED | — | — | |
| FULL_READY | | | |

- **B vs A:** at 115200 baud every console line costs time, and the kernel prints many. Android's boot-time guide gives a real-world example: removing bootloader UART logging saved about 1.6 s on a Pixel ([Optimize boot times](https://source.android.com/docs/core/perf/boot-times)).
- **C vs B:** `CRITICAL_READY` should come before the SD card's root partition is even mounted. The script records the first `CRITICAL_READY` it sees, which in C is the initramfs one. `FULL_READY` gets a little later, because of the extra `switch_root` step. Same trade-off as the QNX split: the critical part moves earlier, and the total doesn't shrink.
- **Inside one boot:** `dmesg` timestamps show the kernel stages. Add `initcall_debug` to `cmdline.txt` to see which drivers take long. On a systemd image (Raspberry Pi OS), use `systemd-analyze`, `systemd-analyze blame` and `systemd-analyze critical-chain`.
- Look at min–max, not only the median.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Nothing on the serial console | TX/RX swapped, missing GND, wrong port | [Connections](../../01_Home-Lab/Connections.md); 115200 8N1 |
| Kernel panic: *VFS: unable to mount root fs* | Wrong `root=` in `cmdline.txt`, or the card was written incompletely | `root=/dev/mmcblk0p2 rootwait`; rewrite the card |
| Variant C stops at *cannot mount /dev/mmcblk0p2* | SD driver not ready, or a different device name | Wait longer in `init`; check the name with `ls /dev/mmcblk*` from the shell it drops to |
| Variant C: `not found` errors for busybox | A library is missing from the initramfs | Copy the missing `.so` from `output/target/lib` in `make_extras.sh` |
| Buildroot build fails early | Missing host package | Install the B1 packages; read the end of `build.log` |

## Security checklist

- [ ] Set a **root password** (Buildroot's default has none), or disable root login on the serial console.
- [ ] Add SSH (dropbear or OpenSSH) **with keys only** if you need remote access.
- [ ] Mount the root filesystem **read-only** in production and keep writable data on a separate partition.
- [ ] Next steps: dm-verity for the root filesystem and a verified boot chain. The Pi 4 has no secure boot chain in this setup; see [Linux security](README.md#integrity-and-boot) and [Secure Boot](../../03_Security-Architecture/Security-Concepts/Secure-Boot.md).
- [ ] Remove `uart_2ndstage=1` and the lab markers from anything beyond the lab.

## References

- Buildroot manual: https://buildroot.org/downloads/manual/manual.html · Raspberry Pi board notes: `board/raspberrypi/readme.txt` in the Buildroot tree
- Raspberry Pi `config.txt` (`kernel`, `initramfs`, `uart_2ndstage`, `enable_uart`): https://www.raspberrypi.com/documentation/computers/config_txt.html
- Linux kernel: *Using the initial RAM disk* and early user space: https://docs.kernel.org/admin-guide/initrd.html
- Android boot-time guide (UART logging and other measured savings): https://source.android.com/docs/core/perf/boot-times
- Yocto `meta-raspberrypi`: https://git.yoctoproject.org/meta-raspberrypi
