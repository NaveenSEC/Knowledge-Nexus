# Boot timing tools (shared)

[← Operating System](../README.md)

[`boot_times.py`](boot_times.py) runs on the laptop. It reads the Raspberry Pi's serial console (USB-UART, cable C10/C11 in [Connections](../../01_Home-Lab/Connections.md)) and records when each `MARK_<NAME>` line arrives, counting from the first byte after power-on. Over N power cycles it writes a CSV and prints median, min and max per marker and variant.

```bash
pip install pyserial
python boot_times.py --selftest
python boot_times.py --port COM5 --label default --runs 10 [--end FULL_READY]
python boot_times.py --compare
```

Used by:
- [QNX: split the IFS](../QNX/IFS-Split-Boot-Time-Lab.md)
- [Linux: Buildroot, quiet, early initramfs](../Linux/Build-Linux-Image-Raspberry-Pi-4.md#lab-measure-and-shorten-the-boot-time)
- [AUTOSAR Adaptive: when does Execution Management start](../AUTOSAR/AUTOSAR-on-Raspberry-Pi-4.md#lab-when-is-the-adaptive-platform-up)

Android measures over `adb` instead: [`android_boot_times.py`](../Android/boot-time-lab/android_boot_times.py).
