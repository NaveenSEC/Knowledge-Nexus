# Lab: split the QNX IFS and measure the boot time (Raspberry Pi 4)

[← Build a QNX image](Build-QNX-Image-Raspberry-Pi-4.md#c7-how-the-ifs-works) · [← QNX](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

**Goal:** split one big boot image into a small **primary IFS** (kernel + the critical function) and a **secondary IFS** (everything else), then measure how much earlier the critical function is ready.

**Before you start:** Route C of [Build a QNX image](Build-QNX-Image-Raspberry-Pi-4.md#route-c-build-the-boot-image-yourself-with-the-bsp) works on your Pi 4, and you understand [how the IFS works](Build-QNX-Image-Raspberry-Pi-4.md#c7-how-the-ifs-works).

![Single vs split IFS and the measuring points](QNX_IFS_Split_Boot_Time.png)

## The idea

QNX describes two kinds of image:

- The **primary IFS** holds the kernel and only what one essential service needs to come up quickly. QNX's example of such a service is a camera.
- The **secondary IFS** holds the rest and loads once that service is running.

The reason is copy time. Loading the IFS into RAM is usually the longest part of the kernel boot, and it grows with the image size. ([Image Filesystem (IFS)](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_ifs.html), [About the System Startup Sequence](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.fastboot/topic/fb_system_startup_architecture.html))

On the Pi 4 the **Pi firmware** (`start4.elf`) does the copying, because there is no QNX IPL. It loads the whole `ifs-rpi4.bin` before QNX runs a single instruction, so a smaller primary IFS means QNX starts sooner. The secondary IFS is then loaded by QNX itself, from the SD card, with **`mount_ifs`**. That utility loads an image from a block device into memory, decompresses it if needed and mounts it ([mount_ifs](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/m/mount_ifs.html)).

| Variant | Primary (loaded by Pi firmware) | Secondary (loaded by QNX) |
|---|---|---|
| **A. single** | everything + 32 MB payload | none |
| **B. split** | kernel, console, critical app, SD + FAT driver, `mount_ifs` | tools, network, … + 32 MB payload |
| **C. split-compress** (optional) | B with `[virtual=aarch64le,raw +compress]` | as B |

The **32 MB random payload** is a stand-in for large content (maps, models, assets). It makes the difference big enough to see over the run-to-run noise. It's random so that compression can't shrink it.

## Files in [`ifs-split-lab/`](ifs-split-lab/)

| File | What it is |
|---|---|
| [`primary.build`](ifs-split-lab/primary.build) | Skeleton primary buildfile with the markers, SD/FAT mount and `mount_ifs` |
| [`secondary.build`](ifs-split-lab/secondary.build) | Skeleton secondary buildfile (`[prefix=/ifs2]`, marker file, payload) |
| [`bootmark.c`](ifs-split-lab/bootmark.c) | Prints `MARK_<name> t=<ms>` using `ClockCycles()` |
| [`build.sh`](ifs-split-lab/build.sh) | Creates the payload, builds `bootmark`, runs `mkifs` for both images |
| [`boot_times.py`](../boot-timing/boot_times.py) (shared with the Linux and AUTOSAR labs) | Laptop side: timestamps console lines over N power cycles, writes CSV, prints medians |

⚠ The two buildfiles are **skeletons**. Copy the exact startup line, serial driver and library names from **your** BSP's `images/rpi4.build`; they're marked `<from rpi4.build>`. I couldn't run them here (no QNX licence or Pi in this environment).

## How the time is measured

| Point | What marks it | Where it's printed |
|---|---|---|
| **T0** | First byte on the serial console | Pi firmware, with `uart_2ndstage=1` |
| **T1** | `MARK_SCRIPT_START` | `display_msg` at the top of `.script` |
| **T2** | `MARK_CRITICAL_READY` | `bootmark` right after the critical function |
| **T3** | `MARK_IFS2_MOUNTED` | `bootmark` after `mount_ifs` (split variants only) |
| **T4** | `MARK_FULL_READY` | `bootmark` at the end of `.script` |

You get two clocks:

- **Laptop (`boot_times.py`):** time since T0, so it includes the firmware stage. **Use this one for the comparison.** Its resolution is a few milliseconds (USB-UART latency and 115200 baud output).
- **On the Pi (`bootmark t=`):** `ClockCycles()` divided by `cycles_per_sec`, the method in QNX's [Measuring Boot Times](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.fastboot/topic/fb_measuring_bootup_time.html). On the Pi 4 this counter is started by the firmware, so treat it as **relative**: it's good for "how long did `mount_ifs` take" inside one boot.
- QNX also ships **`timestamp`**, which writes the same kind of log to `/dev/shmem/timestamp.log` ([timestamp](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/t/timestamp.html)). You can use it instead of `bootmark`.

## Steps

### L1. Prepare the bench (once)

1. USB-UART on Pi-1 pins 8/10/6 to the laptop (cable **C10** in [Connections](../../01_Home-Lab/Connections.md)).
2. Laptop: `pip install pyserial`, then check the script with `python boot_times.py --selftest`. The script is in [`05_Operating-System/boot-timing/`](../boot-timing/).
3. Add to `config.txt` on the SD card, and keep it the **same for every variant**:
   ```ini
   uart_2ndstage=1      # firmware logs to the UART -> gives T0 close to power-on
   disable_splash=1     # no rainbow screen
   ```
4. Use the same SD card, the same power supply and nothing else plugged in for all runs.

### L2. Variant A: baseline (single IFS)

1. Copy your BSP's `images/rpi4.build` to `single.build`.
2. Add `display_msg MARK_SCRIPT_START` as the first line of `.script`.
3. Add `bootmark CRITICAL_READY` after the serial console is up, and `bootmark FULL_READY` before the shell.
4. Add these two lines to the file list:
   ```text
   bootmark=./bootmark
   [perms=0444] payload.bin=./payload.bin
   ```
5. Build and measure:
   ```bash
   ./build.sh                     # once, to create payload.bin and bootmark (it also builds the split images)
   mkifs -v -r$BSP_ROOT_DIR/install single.build ifs-rpi4.bin
   ```
   ```bash
   # copy ifs-rpi4.bin to the SD card, then on the laptop:
   python boot_times.py --port COM5 --label single --runs 10
   ```

### L3. Variant B: write the split buildfiles

Sort every line of `rpi4.build` into one of the two files:

| Stays in **primary.build** | Moves to **secondary.build** |
|---|---|
| `.bootstrap` (startup + `procnto`) | Utilities: `ls`, `cat`, `pidin`, `uname`, … |
| Serial console driver + `reopen` | Network stack, `sshd`, USB, graphics |
| The critical app and the libraries it needs | Their libraries |
| `devb-sdmmc-bcm2711`, block I/O + FAT libraries, `mount`, `mount_ifs` | The payload |
| `ksh` (so you still get a shell if the secondary fails) | |

The driver lines that start from the secondary stay in the **primary's `.script`**, after `mount_ifs`. They run from `/ifs2` because `PATH` and `LD_LIBRARY_PATH` include it. QNX's own two-image example uses the same pattern: `/ifs2` on the paths and `[prefix=/ifs2]` in the secondary buildfile ([Reloadable Image Filesystems: examples](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.technotes/topic/reloadable_ifs_Examples.html)).

The SD-card commands in `primary.build` come from the QNX Pi 4 BSP guide ([Driver Commands](https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp_raspberrypi.bcm2711.rpi4_8.0/topic/driver_commands.html)):
```text
devb-sdmmc-bcm2711 sdio addr=0xfe340000,irq=158,bs=bmstr_base=0xc0000000 disk name=sd
waitfor /dev/sd0 3
mount -t dos /dev/sd0t12 /fs/sd
```

### L4. Build and copy

```bash
source ~/qnx800/qnxsdp-env.sh
export BSP_ROOT_DIR=~/qnx/bsp/rpi4
cd 05_Operating-System/QNX/ifs-split-lab && ./build.sh
```
Copy **both** `ifs-rpi4.bin` (primary) and `secondary.ifs` to the FAT partition. `config.txt` stays `kernel=ifs-rpi4.bin`.

### L5. Check that the split works

On the serial console:
```bash
ls -l /proc/boot          # only the small primary file list
ls /ifs2                  # IFS2_MARKER, payload.bin, ls, pidin ...
mount                     # shows the IFS mounts and /fs/sd
```
If `/ifs2` is empty, run `find / -name IFS2_MARKER`. If the files sit under a different path, the `[prefix=]` line and the `-m` mountpoint are combining differently than expected. Adjust one of them so the files land in `/ifs2`, and keep `PATH` in step.

### L6. Measure variant B (and C)

```bash
python boot_times.py --port COM5 --label split --runs 10
# optional: add +compress to the [virtual=...] line, rebuild, then:
python boot_times.py --port COM5 --label split-compress --runs 10
python boot_times.py --compare
```

### L7. Record and interpret

| Marker (ms from T0, median of 10) | A. single | B. split | C. split-compress |
|---|---|---|---|
| T1 SCRIPT_START | | | |
| T2 CRITICAL_READY | | | |
| T3 IFS2_MOUNTED | — | | |
| T4 FULL_READY | | | |
| Size of `ifs-rpi4.bin` | | | |
| Size of `secondary.ifs` | — | | |

What to look for:

- **T1 and T2 should move earlier with B.** The firmware loads far fewer bytes. Divide the drop in T1 by the size removed from the primary to get an estimate of the firmware's SD load rate.
- **T4 may stay the same or get later.** The secondary still has to be read, by QNX's SD driver this time, and the SD driver start-up and FAT mount are new steps. Splitting moves the cost; it doesn't remove it. The benefit is that the critical function no longer waits for it.
- **T3 − T2** (using `bootmark t=` values) is the cost of the SD driver, FAT mount and `mount_ifs` for 32 MB. Try `mount_ifs -C` with a larger buffer, or move the SD driver start earlier and run it in the background.
- **Compression (C)** shrinks the primary, but startup has to decompress it. QNX's advice is to try it and measure, because whether it wins depends on the board ([Image Filesystem (IFS)](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_ifs.html)).
- Look at the **spread** (min–max), not only the median. A difference smaller than the spread is not a result.

### L8. Next experiments

- Remove `-v` from the startup line and switch off `uart_2ndstage` at the end. Early debug printing costs boot time; QNX's Boot Optimization Guide lists removing it as a technique ([Optimizing the OS](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.fastboot/topic/fb_optimize_os.html)). Measure the final image once more without T0 from the firmware (use T1 instead).
- Put `secondary.ifs` on a QNX6 partition instead of FAT and compare T3.
- Leave the secondary for a later script or for SLM, so the buildfile only starts the essentials. QNX's boot-process page suggests this ([The boot process](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_startup_sequence.html)).

## Security note

`secondary.ifs` sits on a **writable FAT partition**: anyone with the SD card can replace your drivers and tools. `mount_ifs` can check an **RSA-SHA256 signature** before mounting, using a public key (`-k key.pem`) and a DLL that provides the signature (`-d`). The `mount_ifs-auth` variant always requires verification ([mount_ifs](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/m/mount_ifs.html)).

On the Pi 4 the primary itself is not verified, because there is no secure boot chain. The pattern only becomes a chain of trust on a SoC with secure boot: the ROM verifies the primary, and the primary verifies the secondary. Compare [Secure Boot](../../03_Security-Architecture/Security-Concepts/Secure-Boot.md) and the [Dragon Q6A secure boot flow](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md).

## References

- QNX, *The boot process* (Building Embedded Systems, SDP 8.0): https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_startup_sequence.html
- QNX, *Image Filesystem (IFS)*: https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_ifs.html
- QNX Boot Optimization Guide: *About the System Startup Sequence*, *Measuring Boot Times*, *Optimizing the OS*: https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.fastboot/topic/fb_about.html
- QNX Technotes, *Reloadable Image Filesystems* (primary + secondary example): https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.technotes/topic/reloadable_ifs.html
- `mount_ifs`, `mkifs`, `timestamp`, `startup-*` options: QNX SDP 8.0 Utilities Reference
- QNX Pi 4 BSP User's Guide, *Driver Commands*: https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp_raspberrypi.bcm2711.rpi4_8.0/topic/driver_commands.html
- Raspberry Pi `config.txt` (`uart_2ndstage`, `disable_splash`, `kernel`): https://www.raspberrypi.com/documentation/computers/config_txt.html
