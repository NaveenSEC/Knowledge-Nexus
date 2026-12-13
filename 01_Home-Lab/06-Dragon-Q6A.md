# 6 · Dragon Q6A (QCS6490) lab

[← Home Lab](README.md) · Board pages: [overview](../02_Development-Boards/Dragon-Q6A-QCS6490/README.md) · [comparison](../02_Development-Boards/Dragon-Q6A-QCS6490/Comparison.md) · [secure boot & APDP](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/)

## Part A: Linux

1. Flash **Radxa OS** (Debian/Ubuntu based) to the boot drive following Radxa's Dragon Q6A "Getting started" pages. Before anything else, back up the SPI NOR firmware from EDL mode with `edl-ng` (see [Lab setup](01-Lab-Setup.md#5-backups)).
2. Boot with Ethernet → reserve `10.10.0.20` → `ssh q6a`.
3. Identify the chip and check the baseline:
   ```bash
   cat /sys/devices/soc0/machine /sys/devices/soc0/soc_id
   lscpu                         # 8 cores: 1x Cortex-A78 @2.7 GHz class, 3x A78, 4x A55
   git clone https://github.com/naveenkumar-balasubramanian/Knowledge-Nexus.git
   sudo bash Knowledge-Nexus/02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/verify_security.sh | tee q6a_radxaos.txt
   ```
4. Run the courses natively: `cmake -S Knowledge-Nexus -B build && cmake --build build -j8 && ctest --test-dir build`.
5. Harden it with the same checklist as [Pi-2](02-Raspberry-Pi-Linux.md#harden-then-check-each-item) and compare the Lynis scores.

## Part B: Qualcomm Linux (security features)

Most Qualcomm security features (QTEE driver, storage encryption with ICE, SELinux policy) ship in the **Qualcomm Linux (Yocto)** image, not in Ubuntu-based images. Flash it to a **UFS** module, then re-run `verify_security.sh` and fill in the comparison table in [Feature-Verification.md](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md#your-results).

| Check | Command | Expected on Qualcomm Linux |
|---|---|---|
| TEE driver | `ls /dev/tee0` | present |
| QTEE supplicant | `systemctl status qteesupplicant` | active |
| RPMB status (read-only!) | `rpmb_client -p` → option 2 only | not provisioned on a dev board. ⛔ never provision |
| SELinux | `getenforce` | Enforcing |
| Secure boot state | debug UART at power-on | `Off` on an unfused board |

## Part C: Android

Radxa lists Android among the OS images for the Dragon Q6A (check its download page for the current version). Flash it to a separate drive, then:
1. `adb devices` from the laptop (USB or `adb connect 10.10.0.20:5555`).
2. Check the platform security: `adb shell getenforce`, `adb shell getprop ro.boot.verifiedbootstate`, `adb shell getprop ro.boot.flash.locked`, `adb shell dumpsys package | grep -i keystore`.
3. Compare with the [Android security](../05_Operating-System/Android/) page: app sandbox UIDs (`adb shell ps -A -o USER,NAME | head`), SELinux contexts (`adb shell ps -Z | head`).

## Part D: edge AI on the NPU

1. Follow Radxa's / Qualcomm's AI guides for the QCS6490 to install the **Qualcomm AI runtime** (QNN / LiteRT with the QNN delegate) on your image.
2. Run a ready model (image classification or YOLO) first on the **CPU**, then on the **NPU (Hexagon / HTP)**, and record inference time and power/temperature (`cat /sys/class/thermal/thermal_zone*/temp`).
3. Connect it to [AI-Agents](../11_AI-Agents/): run a small quantised LLM with llama.cpp on the CPU (4–8 GB boards: 1–3B parameter models in 4-bit) and use it from the [Tiny LLM Agent](../11_AI-Agents/Tiny_LLM_Agent/).

## Results

| Check | Radxa OS | Qualcomm Linux | Android |
|---|---|---|---|
| verify_security.sh MISS count | | | — |
| SELinux enforcing | | | |
| Model latency CPU / NPU (ms) | | | |
