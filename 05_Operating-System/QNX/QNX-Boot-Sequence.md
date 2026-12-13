# QNX boot sequence in detail (20 steps) and how to verify each step

[← QNX](README.md) · Shorter 6-step view: [How the IFS works](Build-QNX-Image-Raspberry-Pi-4.md#c7-how-the-ifs-works) · Timing: [IFS split lab](IFS-Split-Boot-Time-Lab.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

This page breaks QNX's six boot stages (hardware, IPL, startup, kernel, buildfile script, SLM) into **20 detailed steps**. For each step, the table shows **how to check it on your own boards**.

![QNX boot sequence in 20 steps, with the Pi 4 and Dragon Q6A equivalents](QNX_Boot_Sequence_20_Steps.png)

**Two board-specific facts first:**
- **Raspberry Pi 4:** there is **no QNX IPL**. The Pi's boot ROM, EEPROM bootloader and GPU firmware (`start4.elf`) do steps 1–6 and load `ifs-rpi4.bin` into RAM. QNX code starts at step 7.
- **Dragon Q6A (QCS6490):** QNX lists no public SDP 8.0 board support package for this chip, so it runs **Linux** here. Its column shows the **equivalent Qualcomm/Linux stage** and how to check that. Comparing the two is the learning point. The Qualcomm chain is PBL (boot ROM) → XBL → UEFI → Linux, as on the [Dragon Q6A secure boot page](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md).

## The 20 steps

**IPL (steps 1–6)**
1. **Power-on and reset vector.** The SoC powers on or resets, clocks and PLLs settle, and the CPU jumps to its hardware reset vector in boot ROM or flash.
2. **IPL entry (assembly).** The Initial Program Loader runs minimal assembly code to set the basic CPU state and prepare for C code.
3. **IPL C environment and RAM.** The IPL sets up a stack and initialises essential clocks, the memory controller and system RAM, or checks RAM if an earlier stage already set it up.
4. **Find the IFS in non-volatile storage.** The IPL looks for the image filesystem in flash, eMMC, SD, over the network or in a configured partition.
5. **Load the IFS into RAM.** The IPL copies the IFS into RAM. A compressed image is decompressed later by the startup code.
6. **Jump to the startup program.** The IPL transfers control to the entry point of the startup program inside the IFS.

**Startup program (steps 7–10)**
7. **Board hardware initialisation.** The startup program configures board-specific hardware: interrupt controller, timers, caches, the debug UART, hardware registers.
8. **Build the system page.** The startup program writes the *syspage*: CPU information, memory layout, interrupt mapping, clock and timer details, and pointers to the kernel callouts.
9. **Kernel callouts and image information.** The startup program places the board-specific callout routines (interrupt, timer, cache, power/idle …) and records where the IFS and `procnto` are in memory.
10. **Start `procnto`.** The startup program hands control to the QNX microkernel and process manager.

**Kernel (steps 11–13)**
11. **MMU and kernel core.** `procnto` sets up the MMU, virtual address spaces, kernel data structures, exception handlers and interrupt handling.
12. **Scheduler and IPC.** Thread scheduling, timers and message passing come up, so processes and threads can run.
13. **IFS exposed by the process manager.** The process-manager part of `procnto` makes the IFS contents available, normally under **`/proc/boot`**.

**Boot script (steps 14–18)**
14. **Run the boot script.** `procnto` runs the `.script` stored in the IFS. `mkifs` stores it in a compact internal form, not as plain text.
15. **Environment and logging.** The script sets `PATH`, `LD_LIBRARY_PATH` and similar variables, and often starts early logging (`slogger2`) or diagnostics.
16. **Core BSP drivers and bus managers.** Serial, clock and bus servers, I2C and SPI: what storage and peripherals need first.
17. **Storage and filesystems.** Block, flash or SD drivers start; persistent filesystems (QNX6, FAT, ETFS) or a **secondary IFS** are mounted.
18. **System services and stacks.** Networking, audio, graphics (Screen), camera and other resource managers start.

**System (steps 19–20)**

19. **Service supervisor.** Many systems start **SLM** (System Launch and Monitor) or another supervisor for dependency-ordered start-up and health monitoring.
20. **User applications / HMI.** Daemons, applications and the main UI start; boot is complete.

## Verify each step on your boards

| S.No | Step | Raspberry Pi 4: QNX 8.0 (how to verify) | Dragon Q6A, QCS6490: equivalent stage (how to verify) |
|---|---|---|---|
| 1 | Power-on, reset vector | Pi boot ROM. Add `uart_2ndstage=1` to `config.txt`: firmware output appears on the USB-UART (cable C10) right after power-on. That first byte is **T0** for [`boot_times.py`](../boot-timing/boot_times.py) | **PBL** in the SoC's boot ROM. It is silent; the first output you see is XBL's on the debug UART (cable C12) |
| 2 | IPL entry (assembly) | Done by the Pi's EEPROM bootloader. From Raspberry Pi OS on the same Pi: `vcgencmd bootloader_version` | **PBL → XBL**: PBL verifies and starts XBL. If secure boot is on, a failure stops here ([Secure-Boot-Flow](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md)) |
| 3 | C environment + RAM | Firmware sets up SDRAM. Later in QNX: `pidin info` shows total and free memory | **XBL** initialises DDR (visible in the UART log). In Linux: `free -h`, `cat /proc/meminfo` |
| 4 | Find the IFS | Firmware reads `config.txt` → `kernel=ifs-rpi4.bin` on the FAT partition. Check the card: the file name must match | XBL loads the next firmware and **UEFI** from boot storage (SPI NOR on the Q6A); UEFI finds the EFI partition. In Linux: `lsblk`, `ls /boot/efi` |
| 5 | Load the IFS into RAM | Firmware copies `ifs-rpi4.bin` into RAM. On the build host, list what was loaded: `dumpifs ifs-rpi4.bin` (`-v` for more detail). The size drives this step's time ([IFS lab](IFS-Split-Boot-Time-Lab.md)) | UEFI → systemd-boot loads the kernel and initrd. In Linux: `bootctl status`, `cat /proc/cmdline` |
| 6 | Jump to startup | First QNX output on the serial console: the `startup-bcm2711-rpi4 -v` messages | Kernel entry: `dmesg \| head` ("Booting Linux on physical CPU …") |
| 7 | Board hardware init | `startup -v` output on the console lists CPUs, memory and the debug channel. For more detail, add more `v`s in the buildfile (`-vv`) | Kernel early init + device tree. In Linux: `dmesg \| grep -i -E "gic\|arch_timer"`, `cat /proc/interrupts` |
| 8 | System page | `pidin syspage=cpuinfo`, `pidin syspage=asinfo` (memory map), `pidin syspage=qtime` (timer), `pidin syspage=intrinfo` (interrupts), or `pidin syspage` for everything | Linux has no syspage; the **device tree** carries this. `cat /proc/device-tree/model`, `lscpu`, `ls /proc/device-tree` |
| 9 | Callouts + image info | `pidin syspage=callout` lists the callout routines; `pidin syspage=hwinfo` the hardware entries | Platform hooks: PSCI and cpuidle. `dmesg \| grep -i psci`, `ls /sys/devices/system/cpu/cpu0/cpuidle` |
| 10 | Start `procnto` | `pidin -p 1`: PID 1 is `procnto-smp-instr`. `uname -a` shows the QNX version | Kernel starts PID 1: `ps -p 1 -o comm=` (systemd) |
| 11 | MMU + kernel core | `pidin info` (CPU type, speed, memory); `pidin mem` for per-process memory | `dmesg \| grep -i "Memory:"`, `cat /proc/cpuinfo` |
| 12 | Scheduler + IPC | `pidin -p 1` lists procnto's threads, including one idle thread per CPU. `pidin` shows each thread's priority and state | `nproc`, `chrt -p 1`, `cat /proc/loadavg` |
| 13 | IFS at `/proc/boot` | `ls -l /proc/boot`: the exact file list from your buildfile. Compare with `dumpifs` on the host | Linux equivalent: the initramfs, then the root filesystem. `findmnt /`; on Ubuntu `lsinitramfs /boot/initrd.img-$(uname -r) \| head` |
| 14 | Run the boot script | Read the source in the BSP's `images/rpi4.build` (the `.script` block). Add `display_msg MARK_…` lines to see the script running ([IFS lab](IFS-Split-Boot-Time-Lab.md)) | **systemd** takes this role: `systemd-analyze`, `systemctl list-units --type=target` |
| 15 | Environment + logging | `env`; `pidin ar \| grep slogger2`; `slog2info \| head` | `systemctl show-environment`; `journalctl -b \| head` |
| 16 | Core drivers + buses | `pidin ar`: each driver and its arguments; `ls /dev` (ser1, i2c*, spi*) | `lsmod`, `ls /sys/bus/*/devices`, `i2cdetect -l` |
| 17 | Storage + filesystems | `mount`; `df -h`; `ls /dev/sd0*`. With the split lab: `ls /ifs2` | `findmnt`, `df -h`, `lsblk` |
| 18 | System services | `ifconfig`; `pidin ar \| grep io-sock`; Screen: `pidin ar \| grep screen` | `ip a`, `systemctl status NetworkManager`, `aplay -l` |
| 19 | SLM / supervisor | `pidin ar \| grep slm`. The basic Pi 4 BSP image doesn't use SLM, so this usually prints nothing; adding SLM is a next step | systemd is the supervisor: `systemctl list-dependencies multi-user.target`, `systemd-analyze critical-chain` |
| 20 | Apps / HMI | Login prompt on the console or HDMI; `ssh qnxuser@qnxpi.local` (CTI image); `MARK_FULL_READY` in the boot-time lab | `systemd-analyze critical-chain graphical.target` (or `multi-user.target`); login prompt |

## Other boards in the home lab

| Board | Steps 1–6 done by | From step 7 |
|---|---|---|
| **QNX VM on your laptop** (x86_64 BSP, VMware or VirtualBox) | The VM's BIOS/UEFI and the x86 boot loader, not an IPL | Same QNX commands as the Pi 4 column: `pidin syspage`, `pidin info`, `ls /proc/boot`, `pidin ar` |
| **STM32 Discovery** | No OS loader: reset vector → startup code → `main()` in flash | Compare with the [Classic AUTOSAR startup order](../AUTOSAR/AUTOSAR-on-Raspberry-Pi-4.md#how-a-classic-ecu-starts) (EcuM → StartOS) |
| **Pi 4 with Linux / Android** | Same Pi firmware as the QNX column | [Linux boot flow](../Linux/Build-Linux-Image-Raspberry-Pi-4.md#how-linux-boots-on-the-pi-4) · [Android boot flow](../Android/Build-Android-Image-Raspberry-Pi-4.md#how-android-boots-on-the-pi-4) |

## Tips

- **Time the steps, don't guess.** [`boot_times.py`](../boot-timing/boot_times.py) gives power-on → marker. `bootmark` (QNX `ClockCycles()`) gives step-to-step times inside one boot.
- **Turn verbosity up only to learn.** `startup -vv` and `uart_2ndstage=1` help you see steps 1–9, but printing at 115200 baud costs time. Remove them when you measure the final image.
- **Security view:** steps 1–6 are where a **chain of trust** starts on a secure SoC. The ROM verifies the loader, the loader verifies the IFS, and `mount_ifs` can verify a secondary IFS. The Pi 4 has none of this; the Q6A's Qualcomm secure boot covers PBL → XBL → UEFI.

## References

- QNX, *The boot process* (Building Embedded Systems, SDP 8.0): https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/intro/intro_startup_sequence.html
- QNX Boot Optimization Guide, *About the System Startup Sequence*: https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.fastboot/topic/fb_system_startup_architecture.html
- QNX Utilities Reference: `pidin` (`syspage`, `info`, `arguments`, `mem`) https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/p/pidin.html · `dumpifs` https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/d/dumpifs.html · `startup-*` options
- QNX Pi 4 BSP User's Guide: https://www.qnx.com/developers/docs/BSP8.0/
- Raspberry Pi `config.txt` (`uart_2ndstage`, `kernel`): https://www.raspberrypi.com/documentation/computers/config_txt.html
- Dragon Q6A: [Secure boot flow](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md) · [Feature verification](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md)
