# How to build a QNX 8.0 image from scratch for Raspberry Pi 4 Model B

[← QNX](README.md) · Hands-on with the result: [Home Lab guide 3](../../01_Home-Lab/03-Raspberry-Pi-QNX.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

This page builds a bootable QNX 8.0 system for a **Raspberry Pi 4 Model B**, writes it to a microSD card and boots it. Everything here uses QNX's **free non-commercial licence** ("QNX Everywhere").

![QNX on Raspberry Pi 4: build, SD card and boot flow](QNX_RPi4_Build_and_Boot.png)

## Three ways to get QNX onto a Pi 4

| Route | What you build | Effort | Use it when |
|---|---|---|---|
| **A. Quick Start Target Image (QSTI)** | Nothing: QNX's ready-made `.img` | 15 min | You just want QNX running today |
| **B. Custom Target Image (CTI)**: *recommended "from scratch"* | The **complete SD-card image**: boot + system + data partitions, drivers, network, SSH, graphics | 1–2 h (first build ~30 min+) | You want your own image you can change and rebuild |
| **C. Board Support Package (BSP)** | Only the **boot image (IFS)**: kernel, startup code and drivers listed in a buildfile | 1–2 h | You want to understand how a QNX image is put together, step by step ([how the IFS works](#c7-how-the-ifs-works), [split-IFS boot-time lab](IFS-Split-Boot-Time-Lab.md)) |

Do **B** to get a full working system, then **C** to learn what's inside.

### Compare the three routes in detail

| | **A. QSTI** (Quick Start Target Image) | **B. CTI** (Custom Target Image) | **C. BSP** (Board Support Package) |
|---|---|---|---|
| **What you build** | Nothing: download QNX's ready-made image | The **whole SD-card image** | The **BSP source** (startup code + drivers), then the **IFS** |
| **Output file** | QNX's `.img` | `build/rpi4/rpi4.img` | `images/ifs-rpi4.bin` |
| **Main command** | none (flash only) | `make TARGET=rpi4` | `make` (compiles the BSP, then runs `mkifs`) |
| **Contains an IFS?** | Yes, ready-made | Yes: the QNX boot image on the FAT boot partition | The IFS **is** the output |
| **What else is on the card** | System + data partitions, network, SSH, graphics | System + data partitions (QNX6 filesystem), network, SSH, tools and libraries you choose | Only the Pi firmware, `config.txt` and the IFS (you copy them onto a FAT card) |
| **Do you compile BSP source?** | No | No: assembled from QNX packages downloaded with your licence | **Yes** |
| **Can you customise it?** | No | Yes: packages, partition sizes, your own programs | Yes, at the lowest level: startup, drivers, boot script, file list |
| **Build host** | None (Windows is fine for flashing) | **Linux only**: Ubuntu PC, WSL2 or Ubuntu in VirtualBox ([B0](#b0-set-up-ubuntu-in-oracle-virtualbox-if-you-have-no-linux-pc)) | Linux or Windows with QNX SDP 8.0 + the Pi 4 BSP |
| **Time** | ~15 min | 1–2 h (first build ~30 min+) | 1–2 h |
| **Result on the Pi** | Full system: HDMI login, SSH | Full system: SSH, files persist across reboots | Minimal system running from RAM; shell on the serial console |
| **What you learn** | How QNX feels to use | How a complete product image is assembled | How the boot image is made: startup, system page, drivers, buildfile |
| **Used by these pages** | [Home Lab guide 3](../../01_Home-Lab/03-Raspberry-Pi-QNX.md) | [Command reference](QNX-Commands.md) and its security checks | [IFS split lab](IFS-Split-Boot-Time-Lab.md), [Learn internals, Track A](Learn-QNX-Internals.md#track-a-study-and-change-the-bsp-code-for-your-board-only) |

**In one line:** the **BSP** is the board code, the **IFS** is the boot image made from it (Route C stops here), and the **CTI** wraps an IFS into a full disk image with real filesystems (Route B). Route A is in [Home Lab guide 3](../../01_Home-Lab/03-Raspberry-Pi-QNX.md#install).

## What you need

| Item | Notes |
|---|---|
| Raspberry Pi 4 Model B, **2 GB or more** | The QNX BSP does **not** support the 1 GB Pi 4. QNX recommends 8 GB for the quick-start image with graphics |
| microSD card, **32 GB**, Class 10 / UHS-1 | A good brand; you'll rewrite it many times |
| 5 V / 3 A USB-C power supply | |
| micro-HDMI cable + monitor + **USB** keyboard | For the first boot (Bluetooth keyboards are not supported). Use the **HDMI 0** port next to USB-C |
| Ethernet cable | SSH and package downloads |
| Optional: 3.3 V USB-UART adapter | Serial console on GPIO pins 8/10/6 (see [Connections](../../01_Home-Lab/Connections.md#usb-uart--raspberry-pi-4-c10-c11)) |
| **Build host: x86-64 Linux** | The CTI can **only** be built on Linux. Ubuntu works well; on Windows use **WSL2 with Ubuntu** (see the note below) |
| Free myQNX account + **non-commercial licence** | From qnx.com/getqnx; accept and deploy it |
| **QNX Software Center (QSC)** for Linux | Installs licences, the SDP and BSP packages; the CTI uses its command-line tool |
| About **10 GB** free disk space | For the CTI build |

**Windows users:** QNX's docs state Linux as the host. **WSL2 + Ubuntu 22.04/24.04** gives you that Linux on your Windows laptop, but QNX doesn't list it explicitly, so I haven't confirmed it. If anything fails in WSL, use a Linux PC or a Linux VM. Keep the build inside the WSL home folder (`~/`), not under `/mnt/c`, because it's much faster.

**Oracle VirtualBox (or VMware) also works:** an Ubuntu VM is a real Linux host, which is all the CTI asks for. Follow **[B0. Set up Ubuntu in Oracle VirtualBox](#b0-set-up-ubuntu-in-oracle-virtualbox-if-you-have-no-linux-pc)** below.

---

## Route B: build the full image with the Custom Target Image (CTI)

### B0. Set up Ubuntu in Oracle VirtualBox (if you have no Linux PC)

An Ubuntu VM on your Windows laptop is enough for Route B (CTI) and Route C (BSP). QNX SDP 8.0.5 lists Ubuntu Desktop 22.04 and 24.04 LTS as supported 64-bit hosts. QNX's docs don't mention running the host in a VM either way, so this setup is **not tested by QNX or by me**; nothing in the build needs real hardware, though.

**1. Check the laptop**

| Need | Why |
|---|---|
| Free disk on Windows: **100 GB+** | VM disk (Ubuntu + QNX SDP + CTI build) plus room for snapshots |
| RAM: 16 GB in the laptop (8 GB for the VM) | The CTI build compiles many packages in parallel |
| CPU virtualisation (VT-x / AMD-V) **enabled in BIOS/UEFI** | Without it, 64-bit Ubuntu won't start. Check Task Manager → Performance → CPU → "Virtualization: Enabled" |

**2. Create the VM** (VirtualBox → *New*)

| Setting | Value |
|---|---|
| ISO | Ubuntu Desktop 24.04 LTS (or 22.04), 64-bit |
| Base memory | **8192 MB** (6144 MB minimum) |
| Processors | **4** or more (half your cores) |
| Hard disk | **100 GB, dynamically allocated** (VDI): grows only as it's used |
| Network | **NAT** (default): internet for package downloads and myQNX |
| Display | 128 MB video memory (comfort only; the build has no graphics needs) |

Install Ubuntu normally. Then in Ubuntu:
```bash
sudo apt update && sudo apt full-upgrade -y
sudo apt install -y build-essential dkms linux-headers-$(uname -r) bzip2
```

**3. Install the Guest Additions** (shared folders, clipboard, screen size)

VirtualBox menu **Devices → Insert Guest Additions CD image…**, then:
```bash
cd /media/$USER/VBox_GAs_*/ && sudo ./VBoxLinuxAdditions.run
sudo usermod -aG vboxsf $USER          # allow your user to use shared folders
sudo reboot
```

**4. Add one shared folder, only for finished images**

VM **Settings → Shared Folders → +**: Folder path `D:\QNX-Out` (create it on Windows first), Folder name `qnxout`, tick **Auto-mount**. In Ubuntu it appears as `/media/sf_qnxout`.
Use it only to **copy results out**. Build on the VM's own disk (`~/qnx/...`): shared folders are slow and can break file permissions.

**5. Check the VM**
```bash
nproc            # should show the CPUs you gave it
free -h          # ~8 GB
df -h ~          # plenty of free space
ping -c 2 gitlab.com
ls /media/sf_qnxout   # works after the reboot (empty is fine)
```

**6. Take a snapshot**

VirtualBox **Machine → Take Snapshot** → "clean Ubuntu". If a later step breaks the VM, restore it in a minute.

**7. Continue with B1** inside the VM. Everything from B1 to B6 runs in the VM's terminal. Keep `options_file` (your myQNX login) inside the VM, with `chmod 600`.

**8. After the build** (B7), copy the image out and flash it on Windows:
```bash
cp ~/qnx-cti/build/rpi4/rpi4.img /media/sf_qnxout/          # the clone from B3
```
Then use Raspberry Pi Imager **on Windows** with `D:\QNX-Out\rpi4.img`. Writing the SD card from inside the VM is possible (USB passthrough), but needs more setup and risks picking the wrong disk.

**9. Serial console and SSH stay on Windows.** Open the USB-UART (cable C10) with PuTTY or Tera Term on Windows; you don't need to pass it into the VM. SSH to the Pi from Windows (`ssh -m hmac-sha2-256 qnxuser@qnxpi.local`) or from the VM. With NAT, the VM can reach the Pi, but the Pi can't open connections back into the VM.

**If the VM is very slow:** when Hyper-V or WSL2 is enabled in Windows, VirtualBox runs on top of Hyper-V. A small **green turtle** icon in the VM's status bar shows this. Either turn off Hyper-V/WSL2 features (Windows Features), or use WSL2 for the build instead of VirtualBox.

### B1. Prepare the Linux host (once)

```bash
sudo apt update
sudo apt install -y automake bridge-utils cmake curl g++ git imagemagick libglib2.0-bin libglib2.0-dev \
    libssl-dev libtool libwayland-bin libzstd-dev lua-zlib lua-zlib-dev make ncat ninja-build \
    pax-utils pkg-config python3-pip sassc scdoc texinfo unzip wget
pip3 install gi-docgen markdown packaging pygments strenum toml tomli typogrify
# Ubuntu 24.04 blocks system-wide pip: use  pip3 install --user ...  or a venv if it complains
```

### B2. Licence and QNX Software Center (once)

1. Create a myQNX account, request the **free non-commercial licence** (qnx.com/getqnx), then **accept and deploy** it in your myQNX licence page (it can take up to an hour to appear).
2. Download and install the **QNX Software Center for Linux**, log in, and check that your licence is listed.
3. Note where the command-line tool `qnxsoftwarecenter_clt` was installed (default `~/qnx/qnxsoftwarecenter/`).

### B3. Get the build system

```bash
cd ~
git clone https://gitlab.com/qnx/custom-target-image-builds/repo.git qnx-cti
cd qnx-cti
export QSC_CLT_PATH=$HOME/qnx/qnxsoftwarecenter/qnxsoftwarecenter_clt     # adjust to your install
```

> The older `raspberry-pi-4-qnx-8.0` repository is **archived**. Use `custom-target-image-builds/repo`, which supports `rpi4`, `rpi5` and `qemu`.

### B4. Give the build your myQNX login

Create a file named **`options_file`** in the repo folder:

```
-myqnx.user
your.email@example.com
-myqnx.password
your-password
```

⚠ This file holds your password. **Never commit it**:
```bash
chmod 600 options_file
echo options_file >> .git/info/exclude
```

### B5. Choose the partition sizes (optional)

Edit `targets/rpi4/mkqnximage.config`. The line `OPT_PART_SIZES` sets **boot:system:data** sizes in units of 2048 × 512-byte sectors (1 MB). QNX's example `'800:10240:32000'` is sized for a 32 GB card; for 64 GB use about `'800:10240:64000'`.

### B6. Build

```bash
make TARGET=rpi4
```

- The first build downloads its own private copy of QNX SDP 8.0 into the project (using your licence), the Raspberry Pi firmware from GitHub and some open-source components. It takes **30 minutes or more**.
- Later builds reuse what was downloaded and are much faster.
- Result: **`build/rpi4/rpi4.img`**

```bash
ls -lh build/rpi4/rpi4.img
```

If it fails while installing packages ("Failed to synchronize repositories ..."), check `options_file`, your licence deployment and `QSC_CLT_PATH`. The CTI guide has a troubleshooting page.

### B7. Write the image to the microSD card

**Easiest (Windows or Linux): Raspberry Pi Imager**
1. Copy the image to Windows. From WSL: `cp build/rpi4/rpi4.img /mnt/c/Users/<you>/Downloads/`. From the VirtualBox VM: `cp build/rpi4/rpi4.img /media/sf_qnxout/` (see [B0](#b0-set-up-ubuntu-in-oracle-virtualbox-if-you-have-no-linux-pc), step 8).
2. Raspberry Pi Imager → **Device:** Raspberry Pi 4 → **OS:** *Use custom* → pick `rpi4.img` → **Storage:** your SD card → *Next*.
3. When it asks about OS customisation, choose **No**. Those settings are for Raspberry Pi OS, not QNX.

**Linux command line (dd)**
```bash
lsblk                                   # find the card, e.g. /dev/sdb  (check the size!)
sudo umount /dev/sdb?*                  # unmount its partitions
sudo dd if=build/rpi4/rpi4.img of=/dev/sdb bs=4M status=progress conv=fsync
sync
```
⚠ `dd` to the wrong device erases that disk. Double-check the device name.

After writing, re-insert the card: you should see a FAT **boot** partition with `config.txt`, the `start4*.elf` / `fixup4*.dat` firmware files and the QNX boot image.

### B8. First boot

1. Insert the card into the Pi 4. Connect **HDMI 0**, a USB keyboard and Ethernet, then power on.
2. A colourful **splash screen** means QNX booted. (If you only see the Raspberry Pi firmware's boot message, the image didn't start; see [Troubleshooting](#troubleshooting).)
3. Log in at the terminal with **`qnxuser` / `qnxuser`**.
4. Change the password straight away: `passwd`
5. Check the system:
   ```bash
   uname -a              # QNX ... 8.0 ... aarch64le
   pidin info            # CPU, RAM, boot time
   df                    # /boot (FAT) and the QNX6 partitions
   ifconfig              # IP address
   ```
6. From the laptop: `ssh qnxuser@qnxpi.local`. On Windows OpenSSH use `ssh -m hmac-sha2-256 qnxuser@qnxpi.local`, or put `MACs hmac-sha2-256` in `C:\Users\<you>\.ssh\config`.
7. Reserve the Pi's address as **10.10.0.11** on your lab router ([Home Lab network plan](../../01_Home-Lab/01-Lab-Setup.md#2-network-plan)).

`root` / `root` also exists for admin work (use `su`). Root login over SSH is disabled by default.

### B9. Change the image and rebuild

| You want to | Change | Then |
|---|---|---|
| Bigger data partition | `OPT_PART_SIZES` in `targets/rpi4/mkqnximage.config` | `make TARGET=rpi4` |
| More QNX packages (tools, libraries) | add package IDs to `qsc_install_packages.list`, then include their files via the **snippets** buildfiles | `make clean_qnx800 && make qnx800 && make TARGET=rpi4` |
| Your own program or config files | put pre-built binaries/config under **`system/`** (and reference them in the snippets if needed) | `make TARGET=rpi4` |
| Open-source software built into the image | the **`src/`** Makefile | `make TARGET=rpi4` |
| Boot files (firmware, `config.txt`) | **`boot/`** | `make TARGET=rpi4` |

Folder map of the CTI repo:

| Folder | Role |
|---|---|
| `targets/rpi4/` | Everything specific to the Pi 4, including `mkqnximage.config` |
| `boot/` | Files for the FAT boot partition; downloads the Pi firmware |
| `snippets/` | Pieces of **buildfiles** that are combined into the boot, system and data partition builds |
| `system/` | Pre-built binaries, configuration files and assets for the system partition |
| `src/` | Open-source projects downloaded and built for the image |
| `assets/` | Fonts, icons and other assets |

---

## Route C: build the boot image yourself with the BSP

This shows what a QNX image **is**: one **IFS** (image filesystem) file that holds the startup code, the microkernel, the drivers and a start-up script, all described in a text **buildfile** and packed by **`mkifs`**.

### C1. Install the SDP and the Pi 4 BSP

1. In the **QNX Software Center**: install **QNX SDP 8.0** (`com.qnx.qnx800`), then search for "Raspberry Pi" and install **QNX SDP 8.0 BSP for Raspberry Pi BCM2711 R-PI4** (`com.qnx.qnx800.bsp.hw.raspberrypi_bcm2711_rpi4`).
2. Extract the BSP archive into a working directory. The Software Center shows where it installed the `.zip`; the path below is an example:
   ```bash
   mkdir -p ~/qnx/bsp/rpi4 && cd ~/qnx/bsp/rpi4
   unzip ~/qnx800/bsp/BSP_raspberrypi-bcm2711-rpi4*.zip     # file name varies by version
   export BSP_ROOT_DIR=$PWD
   ```
3. Load the QNX build environment in every new terminal:
   ```bash
   source ~/qnx800/qnxsdp-env.sh            # Windows: run qnxsdp-env.bat, then 'bash'
   ```

### C2. Build the IFS

```bash
cd $BSP_ROOT_DIR/images && make clean
cd $BSP_ROOT_DIR && make
ls -l $BSP_ROOT_DIR/images/ifs-rpi4.bin
```

`make` builds the BSP's drivers and startup code from source, installs them under `$BSP_ROOT_DIR/install`, then runs (in `images/`):
```bash
mkifs -v -r../install rpi4.build ifs-rpi4.bin
```

### C3. Understand the buildfile (`images/rpi4.build`)

The real file is in your BSP. Its **structure** looks like this (shortened and **illustrative**: driver names, options and the file list differ between BSP versions, so always start from your BSP's own `rpi4.build`):

```text
[image=0x80000]
[virtual=aarch64le,raw] .bootstrap = {
    startup-bcm2711-rpi4 -v              # board startup: CPU, memory map, timers, system page
    PATH=/proc/boot procnto-smp-instr    # the QNX microkernel + process manager
}
[+script] .script = {
    procmgr_symlink ../../proc/boot/libc.so /usr/lib/ldqnx-64.so.2
    <serial driver> -b115200 ... &       # serial console driver (name from your rpi4.build)
    waitfor /dev/ser1
    reopen /dev/ser1
    ...                                  # SD card, USB, network drivers
    [+session] ksh &                     # a shell on the console
}
# files copied into the image (looked up on the -r path and $QNX_TARGET):
libc.so
<serial driver>
ksh
ls
pidin
...
```

| Part | Meaning |
|---|---|
| `[virtual=aarch64le,raw] .bootstrap` | Start-up program + kernel, for 64-bit little-endian Arm, as a raw binary the Pi firmware can jump to |
| `[+script] .script` | Commands run by the kernel at boot, in order: start drivers, wait for their devices, start a shell |
| plain file names | Binaries and libraries packed into `/proc/boot` inside the image |

### C4. Prepare the SD card

1. Format the card as **one FAT32 partition** (MBR). The easiest way is Raspberry Pi Imager → *Erase*, or Windows Disk Management.
2. Copy the **Raspberry Pi firmware** files from the `boot` folder of github.com/raspberrypi/firmware (use the revision named in the BSP release notes):
   `bcm2711-rpi-4-b.dtb`, `start4.elf`, `start4x.elf`, `start4cd.elf`, `start4db.elf`, `fixup4.dat`, `fixup4x.dat`, `fixup4cd.dat`, `fixup4db.dat`
3. Create **`config.txt`** on the card:
   ```ini
   [rpi4]
   arm_64bit=1
   force_turbo=1
   enable_uart=1
   gpu_mem=16
   max_framebuffers=2
   kernel=ifs-rpi4.bin
   ```
4. Copy the image:
   ```bash
   cp $BSP_ROOT_DIR/images/ifs-rpi4.bin /media/$USER/<card>/      # name must be exactly ifs-rpi4.bin
   ```

The card now holds only firmware + `config.txt` + `ifs-rpi4.bin`. There is no QNX6 partition: everything runs from the IFS in RAM.

### C5. Boot and check (serial console)

Connect a USB-UART (TX→pin 10, RX→pin 8, GND→pin 6), open it at **115200 8N1**, power on. You should see the startup messages and a shell prompt:
```bash
uname -a
pidin            # procnto, the drivers from the script, your shell
ls /proc/boot    # exactly the files you listed in the buildfile
```

### C6. Add your own program to the IFS

```bash
cat > hello.c <<'EOF'
#include <stdio.h>
int main(void) { printf("Hello from my own QNX image!\n"); return 0; }
EOF
qcc -Vgcc_ntoaarch64le -o hello hello.c
cp hello $BSP_ROOT_DIR/install/aarch64le/usr/bin/
```
Add a line `hello` to the file list in `rpi4.build` (and, to run it automatically, `hello` near the end of the `.script` block). Then rebuild with `make` in `$BSP_ROOT_DIR/images`, copy the new `ifs-rpi4.bin` to the card, and boot. Your message appears on the console.

### C7. How the IFS works

The file you just built, `ifs-rpi4.bin`, is an **image filesystem (IFS)**: one read-only image that holds the startup program, the kernel, the boot script, and the drivers, programs and data files the system needs to start. After boot its contents appear as an ordinary read-only directory, **`/proc/boot`**. ([Image Filesystem (IFS)](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_ifs.html), [OS images](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/os_images/images_about.html))

![How the IFS is built, loaded and used on the Pi 4, in QNX's six boot steps](QNX_IFS_Boot_Flow.png)

**The boot process, step by step.** The numbering follows QNX's [The boot process](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_startup_sequence.html):

| QNX step | What QNX says happens | On your Pi 4 |
|---|---|---|
| ① **Hardware** | The board checks and initialises itself, then passes control to software at a fixed location | Boot ROM + EEPROM bootloader find the SD card |
| ② **IPL** | Sets up the minimum hardware, finds the IFS, loads it and jumps to the startup program | **The Pi firmware does this**: `start4.elf` reads `config.txt` and copies `kernel=ifs-rpi4.bin` into RAM. There is no QNX IPL on the Pi |
| ③ **Startup** | Configures timers, interrupt and cache controllers; hands over to the kernel | `startup-bcm2711-rpi4`; also decompresses the image if you built it with `+compress` |
| ④ **Kernel** | `procnto` (kernel + process manager) sets itself up, then runs the buildfile's script | `procnto-smp-instr`; the IFS is now visible at `/proc/boot` |
| ⑤ **Buildfile** | The script starts drivers and processes in order. The system counts as booted when every command has finished | The `.script` block of `rpi4.build`: serial console, SD card, network, shell |
| ⑥ **SLM** | System Launch and Monitor starts large multi-process applications in a set order, without editing the buildfile | Optional; not in the basic BSP image |

For the same flow broken into **20 detailed steps**, with how to verify each one on the Pi 4 and the Dragon Q6A, see **[QNX boot sequence in 20 steps](QNX-Boot-Sequence.md)**.

**What to know about the IFS:**

- **Runtime access:** `/proc/boot` behaves like any POSIX directory: `ls /proc/boot`, `cat /proc/boot/.script`. A small directory table inside the image tells the process manager where each file is in memory.
- **Read-only:** to change a file, edit the buildfile and rebuild. Anything that must be written or kept (logs, settings, user data) goes on a second filesystem: the QNX6 data partition of the CTI image, or a FAT partition mounted with `fs-dos`, as in [L3 of the lab](IFS-Split-Boot-Time-Lab.md#l3-variant-b-write-the-split-buildfiles).
- **Building:** `mkifs` (make image filesystem) reads the **buildfile** and its command-line options and writes the image ([Building an OS image](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/os_images/image_build.html)). `[+compress]` on the `[virtual=…]` line compresses everything except the startup code and its header, which are needed to decompress the rest ([The bootstrap file](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/buildfiles/nto_bootstrap.html)).
- **Size is boot time:** copying the IFS into RAM is usually the longest part of the kernel boot, and a very large image can take several seconds. Keep it small. Compression makes the file smaller but costs decompression time, so measure both ([Image Filesystem (IFS)](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_ifs.html)).
- **Several images:** a **primary IFS** holds the kernel plus only what an essential service needs to come up fast. A **secondary IFS** holds the rest and is loaded later, for example with `mount_ifs`, which loads an IFS file from a block device into RAM and mounts it.
- **IFS vs. other images:** an IFS is the **bootable OS image**. `mkefs` builds a **flash filesystem** image for raw flash, and `mkqfs` builds other QNX filesystem images. Those are for larger or writable storage. See [Combining multiple image files](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/os_images/multiple_images_combine.html).

### C8. Try it: split the IFS and measure the boot time

Follow the lab: **[Split the IFS and measure the boot time](IFS-Split-Boot-Time-Lab.md)**. You build the BSP image three ways: single image, primary + secondary, and compressed primary + secondary. A script on your laptop timestamps the Pi's serial console over 10 power cycles each, and you compare when the critical function is ready and when the whole system is ready.

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Rainbow screen or Raspberry Pi firmware message, no QNX | `config.txt` wrong, or `kernel=` name doesn't match the file | Check `arm_64bit=1` and `kernel=ifs-rpi4.bin`, the file name, and that all `start4*/fixup4*` files are present |
| Nothing on HDMI | Monitor on HDMI 1 | Use **HDMI 0** (next to USB-C), or watch the serial console |
| Nothing on the serial console | TX/RX swapped, no GND, `enable_uart=1` missing | See [Connections](../../01_Home-Lab/Connections.md) |
| CTI build fails at package install | Credentials, licence not deployed, wrong `QSC_CLT_PATH` | Fix `options_file` / licence; `make clean_qnx800 && make qnx800` |
| `ssh` from Windows refuses the connection (MAC error) | OpenSSH MAC negotiation | `ssh -m hmac-sha2-256 qnxuser@qnxpi.local` |
| Board resets under load | Power supply | Official 5 V / 3 A supply |
| Pi 4 with 1 GB RAM won't boot QNX | Not supported by the BSP | Use a 2/4/8 GB Pi 4 |

## Security checklist for your image

- [ ] Change the default `qnxuser` and `root` passwords on first boot (or in the image build).
- [ ] The quick-start image enables **`qconn`** (remote debug agent) by default for development. Turn it off for anything beyond your isolated lab network.
- [ ] Keep root login over SSH disabled; use key-based SSH.
- [ ] Remove tools you don't need from the image (smaller attack surface, faster boot).
- [ ] Next steps toward production hardening: security policies (`secpol`), process abilities and pathtrust; see the [QNX security page](README.md#security-features-qnx-71--80).
- [ ] The Pi 4 is a **development board**: there's no verified boot chain here, unlike secure-boot SoCs (see [Secure Boot](../../03_Security-Architecture/Security-Concepts/Secure-Boot.md)).

## References

- QNX Everywhere documentation: https://www.qnx.com/developers/docs/qnxeverywhere/
  - Custom Target Image guide (prerequisites, getting started, customisation, troubleshooting)
  - Quick Start Target Image guide (flashing, first boot, interacting with the system)
- CTI repository: https://gitlab.com/qnx/custom-target-image-builds/repo
- QNX SDP 8.0 BSP User's Guide: Raspberry Pi 4 (build, SD card, transfer): https://www.qnx.com/developers/docs/BSP8.0/
- QNX, *The boot process* (six boot steps): https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_startup_sequence.html
- QNX, *Image Filesystem (IFS)*: https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_ifs.html
- QNX Boot Optimization Guide: https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.fastboot/topic/fb_about.html
- `mkifs` and buildfile reference: https://www.qnx.com/developers/docs/8.0/ (Utilities Reference → mkifs; Building Embedded Systems)
- Raspberry Pi firmware: https://github.com/raspberrypi/firmware
- QNX developer blog (headless Pi, Pi 400 custom image): https://devblog.qnx.com/
