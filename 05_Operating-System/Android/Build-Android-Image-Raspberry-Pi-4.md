# How to build Android (AOSP) from source for Raspberry Pi 4 Model B (and measure its boot time)

[← Android](README.md) · Same structure as the [QNX](../QNX/Build-QNX-Image-Raspberry-Pi-4.md) and [Linux](../Linux/Build-Linux-Image-Raspberry-Pi-4.md) pages

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Google doesn't support the Raspberry Pi 4 as an AOSP device. The community project **Raspberry Vanilla** (by KonstaKANG) keeps a device configuration for the Pi 4 and Pi 5 that builds on top of plain AOSP. This page uses it to build a tablet, TV or **Android Automotive** image, explains the Android boot flow, and measures each boot stage.

![Android on Raspberry Pi 4: build and boot flow](Android_Pi4_Boot_Flow.png)

## Three ways to get Android onto a Pi 4

| Route | What you get | Effort | Use it when |
|---|---|---|---|
| **A. Ready-made build** (KonstaKANG's AOSP builds) | A flashable image with extra Pi settings | 30 min | You want to see Android on the Pi, or only need the boot-time lab |
| **B. Build AOSP yourself** with the Raspberry Vanilla manifest: *recommended "from scratch"* | Your own `userdebug` build: tablet, TV or car UI | A day, mostly download and compile | You want to change the system, add services, read the code that boots |
| **C. Build only the kernel** (Raspberry Vanilla kernel manifest, Bazel) | Kernel `Image`, device trees, overlays | 1–2 h | You change drivers or kernel config and reuse a system image |

KonstaKANG's ready-made builds need a **Pi 4 with at least 2 GB of RAM** ([AOSP 15 for Raspberry Pi 4](https://konstakang.com/devices/rpi4/AOSP15)). Use 4 GB or 8 GB for the car build.

## What you need

| Item | Notes |
|---|---|
| Raspberry Pi 4 Model B, **4 GB or 8 GB** | 2 GB is the minimum for the ready-made builds |
| microSD card, **32 GB**, A1/A2 class | Android does a lot of small random I/O |
| HDMI monitor (HDMI 0), USB keyboard and mouse | Or a touchscreen |
| Ethernet | `adb` over the network for the lab |
| **Build host** | Google's AOSP requirements: 64-bit x86 Linux, **at least 400 GB free disk** (about 250 GB for the source, 150 GB for the build) and **at least 64 GB RAM** ([Hardware and software requirements](https://source.android.com/docs/setup/start/requirements)). **Your laptop is not enough**, not even with VirtualBox. Use a lab server, a university build machine or a rented cloud VM, then copy the finished image |
| `adb` on the laptop | Android SDK Platform-Tools |

## Route B: build AOSP with the Raspberry Vanilla manifest

These steps follow the Raspberry Vanilla README at the time of writing (branch `android-17.0`). **Branch names and lunch targets change with each Android release**, so always read the README of the branch you use: https://github.com/raspberry-vanilla/android_local_manifest

### B1. Prepare the build host (once)

1. Set up the AOSP build environment from source.android.com, including the `repo` tool.
2. Install the extra packages the Pi image script needs:
   ```bash
   sudo apt-get install dosfstools e2fsprogs fdisk kpartx mtools rsync
   ```

### B2. Download the source

```bash
mkdir -p ~/aosp-rpi && cd ~/aosp-rpi
repo init -u https://android.googlesource.com/platform/manifest -b android-17.0.0_r1
curl -o .repo/local_manifests/manifest_brcm_rpi.xml -L \
  https://raw.githubusercontent.com/raspberry-vanilla/android_local_manifest/android-17.0/manifest_brcm_rpi.xml --create-dirs
repo sync
```
To download less, add `--depth=1` to `repo init` and also fetch the project's `remove_projects.xml` into `.repo/local_manifests/`. Its README shows the exact command.

### B3. Choose the product and build

```bash
. build/envsetup.sh
lunch aosp_rpi4-cp2a-userdebug          # tablet UI
# lunch aosp_rpi4_tv-cp2a-userdebug     # Android TV
# lunch aosp_rpi4_car-cp2a-userdebug    # Android Automotive OS (AAOS)
make bootimage systemimage vendorimage -j$(nproc)
./rpi4-mkimg.sh                         # packs a flashable .img for the SD card
```

### B4. Write the card and first boot

Copy the `.img` to your laptop. In Raspberry Pi Imager choose *Raspberry Pi 4* → *Use custom* → the `.img` → your card. Then boot with the monitor on **HDMI 0**.

**The first boot is much slower than later boots**, because Android sets up its data partition and compiles apps. The boot-time lab uses that difference.

### B5. Connect with adb

Turn on *Settings → About → tap Build number 7×*, then *System → Developer options → USB / wireless debugging*. Raspberry Vanilla's wiki ("Interfaces") and KonstaKANG's FAQ describe the Pi-specific options, including ADB over the network.

```bash
adb connect 10.10.0.11:5555             # Pi on the lab network
adb shell getprop ro.build.fingerprint
adb shell getprop sys.boot_completed     # 1 = Android finished booting
```

---

## How Android boots on the Pi 4

| Step | What happens | How you see it |
|---|---|---|
| ① **Firmware** | Boot ROM + EEPROM → `start4.elf` reads `config.txt`, loads the kernel, device tree and ramdisk | Serial console with `uart_2ndstage=1` |
| ② **Kernel** | Android common kernel: drivers, then runs `/init` from the ramdisk | `adb shell dmesg` |
| ③ **First stage init** | Early mounts from the fstab (system, vendor) | `dmesg \| grep -i init` |
| ③ **selinux_setup → second stage init** | After first stage init, `/system/bin/init` runs with `selinux_setup` to load SELinux, then again with `second_stage` ([Ramdisk partitions](https://source.android.com/docs/core/architecture/partitions/ramdisk-partitions)) | `getprop \| grep ro.boottime` |
| ④ **Native services** | `init.rc` starts ueventd, logd, servicemanager, vold, the HALs, surfaceflinger + boot animation, then **zygote** | `ro.boottime.<service>`: when init started it |
| ⑤ **Framework** | zygote preloads classes and forks **system_server**, which starts the package manager, activity manager … then the launcher (CarLauncher on AAOS) | `boot_progress_*` events |
| ⑥ **Boot completed** | `sys.boot_completed=1`, BOOT_COMPLETED broadcast to apps | `getprop sys.boot_completed` |

**QNX/Linux comparison:** steps ①–② are the same firmware path as on the Linux page. Android's `init` + `init.rc` corresponds to QNX's boot script and Linux's init scripts. Everything from zygote onward is Android-specific, and it's where most of the boot time goes.

---

## Lab: measure the boot stages

**Goal:** time every stage from kernel start to `boot_completed`, for different builds of the same source.

| Variant | What | How |
|---|---|---|
| **A. tablet** | `aosp_rpi4-…` | flash, skip the first boot (see C), then 5 reboots |
| **B. car (AAOS)** | `aosp_rpi4_car-…` | same |
| **C. first boot** | Run 1 right after flashing A | compare with A's later runs |

[`boot-time-lab/android_boot_times.py`](boot-time-lab/android_boot_times.py) runs on the laptop. For each run it does `adb reboot`, waits for `sys.boot_completed=1`, and collects:
- every `boot_progress_*` event from `logcat -b events`, in ms since boot;
- every `ro.boottime.<service>` property, which init sets when it starts a service.

It writes a CSV and prints median, min and max for each stage.

```bash
python android_boot_times.py --selftest                                   # no device needed
python android_boot_times.py --connect 10.10.0.11:5555 --label tablet --runs 5
python android_boot_times.py --connect 10.10.0.11:5555 --label car --runs 5     # after flashing B
python android_boot_times.py --compare --progress-only
```

| Stage (ms since boot, median) | A. tablet | B. car | C. first boot |
|---|---|---|---|
| svc_init / svc_zygote (init started zygote) | | | |
| boot_progress_start (zygote running) | | | |
| boot_progress_system_run | | | |
| boot_progress_ams_ready | | | |
| boot_progress_enable_screen | | | |
| host_reboot_to_boot_completed (s) | | | |

What to look for:
- **Where the time goes:** usually far more between zygote and `enable_screen` (Java framework) than in the kernel and native init.
- **Car vs tablet:** AAOS starts more system services (car service, vehicle HAL, user management). See which stage grows.
- **First boot:** compare C with A. Google's boot-time guide lists file-system tuning and deferring non-critical work as the big levers for first boot ([Optimize boot times](https://source.android.com/docs/core/perf/boot-times)). The same page describes `bootanalyze.py` in `system/extras/boottime_tools/` for a deeper breakdown.
- `host_reboot_to_boot_completed` includes the shutdown before the reboot. Use it only to compare variants, not as "boot time".

### Next experiment: start something before the framework

To get a "critical function" early, as in the QNX and Linux labs, add a native service to an `init.rc` file in your device tree with an early trigger (e.g. `on early-init` or `class core`). It needs its own **SELinux domain and file contexts**, or init refuses to start it in an enforcing build. Don't switch SELinux to permissive to save that work: it removes the main boundary the [Android security page](README.md) describes.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Rainbow screen / no boot | Image not written fully, or wrong Pi model target | Re-write; check you used an `rpi4` lunch target |
| Boot loops on the car build | Not enough RAM | Use a 4 GB or 8 GB Pi 4 |
| `repo sync` fails or runs out of space | Disk is full (400 GB rule) | Use `--depth=1` and `remove_projects.xml`; bigger disk |
| Build killed with no clear error | Out of memory | More RAM or swap; fewer jobs (`-j8`) |
| `adb connect` refused | Network ADB off, or the address changed after a reboot | Turn it on again; check the IP; the script reconnects before every poll |

## Security checklist

- [ ] `userdebug` builds give **root adb**. Keep them on the isolated lab network, never on a real car or a shared network.
- [ ] Turn off ADB over the network when you're not measuring.
- [ ] Don't use SELinux permissive mode as a shortcut. Write the policy for any service you add.
- [ ] There's **no verified boot (AVB) chain** from the Pi's ROM. Compare the real chain on the [Dragon Q6A](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md) and the [Android security page](README.md).

## References

- Raspberry Vanilla AOSP local manifest (build steps, lunch targets, wiki): https://github.com/raspberry-vanilla/android_local_manifest
- Raspberry Vanilla kernel manifest (Route C): https://github.com/raspberry-vanilla/android_kernel_manifest
- KonstaKANG ready-made builds and FAQ: https://konstakang.com/devices/rpi4/
- AOSP build requirements: https://source.android.com/docs/setup/start/requirements
- AOSP ramdisk partitions and init stages: https://source.android.com/docs/core/architecture/partitions/ramdisk-partitions
- AOSP *Optimize boot times*: https://source.android.com/docs/core/perf/boot-times
