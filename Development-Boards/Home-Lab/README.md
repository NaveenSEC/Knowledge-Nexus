# Embedded Security Home Lab

One desk-sized lab built from **3 Raspberry Pis, an STM32 Discovery board and a Radxa Dragon Q6A (QCS6490)**, for practising everything in this repo on real hardware: QNX, Linux hardening, TEEs, CAN/UDS, secure boot and edge AI.

![Home lab setup](Home_Lab_Setup.png)

## Board roles

| Board | Suggested role | OS / firmware | Topics it lets you practise |
|---|---|---|---|
| **Pi-1** (Pi 4 or 5, 8 GB best) | QNX target | QNX 8.0 Quick Start Target Image (free, non-commercial) | [QNX](../../Operating-System/QNX/): microkernel, message passing, `secpol`, hypervisor |
| **Pi-2** (Pi 4 or 5) | Linux security + CAN gateway + lab services | Raspberry Pi OS Lite 64-bit | [Linux](../../Operating-System/Linux/): hardening, AppArmor/SELinux, nftables, IDS; [TCP/IP](../../Core-Concepts/TCP_IP/) |
| **Pi-3** (Pi 3B/3B+ ideal) | OP-TEE target, or attacker box | OP-TEE + TF-A build (Pi 3 only) / Kali or Pi OS | [OP-TEE](../../Hardware-Security-Module/OP-TEE/), [TEE](../../Hardware-Security-Module/TEE/), [Cyberattacks](../../Others/Cyberattacks/) |
| **Dragon Q6A** | Qualcomm platform + edge AI | Radxa OS / Qualcomm Linux / Android 15 | [QTEE](../../Hardware-Security-Module/QTEE/), [Secure Boot & APDP](../Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/), [Android](../../Operating-System/Android/), NPU |
| **STM32 Discovery / IoT board** | Bare-metal "ECU" | STM32Cube HAL / FreeRTOS | [ProgramC](../../ProgramC/) topic 20, [AUTOSAR](../../Operating-System/AUTOSAR/) concepts, SecOC, readout protection |
| **Laptop** | Development + analysis | Windows | Visual Studio, VS Code, Wireshark, STM32CubeIDE, QNX Momentics |

If none of your Pis is a Pi 3, run OP-TEE in QEMU on Pi-2 or the laptop instead ([guide](04-Raspberry-Pi-OP-TEE.md#no-pi-3-use-qemu)) and use Pi-3 as the attacker/tester.

## Step-by-step labs

| # | Guide | You will |
|---|---|---|
| 1 | [Lab setup: rack, network, serial, SSH](01-Lab-Setup.md) | Assemble the rack, build an isolated lab network, get serial consoles and SSH keys on every board |
| 2 | [Raspberry Pi: Linux security](02-Raspberry-Pi-Linux.md) | Install, harden and *check* a Linux system; run the C/C++ courses natively |
| 3 | [Raspberry Pi: QNX 8.0](03-Raspberry-Pi-QNX.md) | Boot QNX, explore the microkernel, write a message-passing server/client, look at security policies |
| 4 | [Raspberry Pi: OP-TEE](04-Raspberry-Pi-OP-TEE.md) | Build TF-A + OP-TEE + Linux, run `xtest`, write a trusted application |
| 5 | [CAN, UDS and automotive networking](05-CAN-and-Automotive-Network.md) | Wire a CAN bus, sniff/replay frames, run a UDS ECU simulator with 0x10/0x22/0x27, try and defend attacks |
| 6 | [Dragon Q6A](06-Dragon-Q6A.md) | Run Linux and Android, check the Qualcomm security state, use the NPU |
| 7 | [STM32 Discovery](07-STM32-Discovery.md) | Register-level GPIO, UART, CAN node, hardware RNG/crypto, readout protection, TrustZone-M (on L5/U5 boards) |

## Rack

![Home lab rack](Home_Lab_Rack.png)

A 10-inch mini rack keeps the boards, switch, router and power in one tidy block. Mini racks in this size range from 4U to 12U ([Project Mini Rack list](https://github.com/geerlingguy/mini-rack)). The 8U DeskPi RackMate T1 fits this lab with room for a fan panel. On a budget, a pegboard with a DIN rail and an acrylic Pi stack gives the same layout.

## Lab rules

1. **Isolate.** Everything sits behind the lab router on `10.10.0.0/24`. Scans, ARP spoofing and fuzzing never leave that subnet.
2. **Serial first.** Each board gets a USB-UART console, so a broken network or firewall rule never locks you out.
3. **Images, not repairs.** Keep a known-good image for every board (SD card, NVMe, SPI firmware backup) and re-flash rather than debug a broken install.
4. **Permanent actions are marked ⛔.** Fuses, OTP, Pi secure-boot keys, STM32 RDP level 2 and RPMB provisioning cannot be undone. The guides say when a step is permanent.
5. **Write it down.** Each guide ends with a results table; fill it in and commit it.
