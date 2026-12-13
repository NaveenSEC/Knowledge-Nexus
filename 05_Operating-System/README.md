# Operating System

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Security mechanisms of the operating systems used in vehicles, embedded devices and phones.

| Folder | Topic | Status |
|---|---|---|
| [QNX](QNX/) | Microkernel RTOS used in cockpit and ADAS ECUs | Notes + diagram |
| [Linux](Linux/) | Linux kernel and user-space security; [ways to build Linux](Linux/Ways-to-Build-Linux.md) (Yocto, Buildroot, …) | Notes + diagram |
| [Android](Android/) | Android platform and Android Automotive security | Notes + diagram |
| [AUTOSAR](AUTOSAR/) | Classic and Adaptive AUTOSAR security modules | Notes + diagram |

## On your Raspberry Pi 4: build, boot flow, boot time

The same three-part flow for each OS: build an image from scratch, how it boots step by step, and a lab that measures the boot time on the [home lab](../01_Home-Lab/) Pi 4.

| OS | Page | Lab compares |
|---|---|---|
| QNX 8.0 | [Build a QNX image](QNX/Build-QNX-Image-Raspberry-Pi-4.md) · [Boot sequence, 20 steps](QNX/QNX-Boot-Sequence.md) · [90 commands + security checks](QNX/QNX-Commands.md) · [QNX 2026 PDF](QNX/QNX-Latest-2026.pdf) · [IFS lab](QNX/IFS-Split-Boot-Time-Lab.md) | Single vs split IFS (primary + secondary) |
| Linux | [Build a Linux image (Buildroot)](Linux/Build-Linux-Image-Raspberry-Pi-4.md) | Default vs `quiet` vs early initramfs |
| Android | [Build AOSP (Raspberry Vanilla)](Android/Build-Android-Image-Raspberry-Pi-4.md) | Tablet vs car build vs first boot |
| AUTOSAR | [Adaptive on Linux + Classic simulated](AUTOSAR/AUTOSAR-on-Raspberry-Pi-4.md) | Execution Management start: default vs early systemd ordering |

Shared timing script: [boot-timing](boot-timing/).
