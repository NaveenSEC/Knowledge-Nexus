# Embedded Security Home Lab

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

One desk-sized lab built from **2 Raspberry Pi 4 Model B boards, an STM32 B-U585I-IOT02A Discovery kit (Cortex-M33 + TrustZone) and a Radxa Dragon Q6A (QCS6490)**, for practising everything in this repo on real hardware: QNX, Linux hardening, TEEs, CAN/UDS, secure boot and edge AI.

![Home lab setup](Home_Lab_Setup.png)

## Board roles

| Board | Suggested role | OS / firmware | Topics it lets you practise |
|---|---|---|---|
| **Pi-1** (Pi 4 Model B) | QNX target | QNX 8.0 Quick Start Target Image (free, non-commercial) | [QNX](../05_Operating-System/QNX/): microkernel, message passing, `secpol`, hypervisor |
| **Pi-2** (Pi 4 Model B) | Linux security + CAN/UDS tester + lab services + attacker tools | Raspberry Pi OS Lite 64-bit | [Linux](../05_Operating-System/Linux/): hardening, AppArmor, nftables, IDS; [TCP/IP](../07_Core-Concepts/TCP_IP/), [Cyberattacks](../12_Cyberattacks/) |
| **OP-TEE** | Runs in **QEMU** (on the laptop with WSL2, or on Pi-2) | OP-TEE + TF-A, QEMU v8 target | [OP-TEE](../04_Hardware-Security-Module/OP-TEE/), [TEE](../04_Hardware-Security-Module/TEE/). The Pi 4 is not an OP-TEE platform |
| **Dragon Q6A** | Qualcomm platform + edge AI | Radxa OS / Qualcomm Linux / Android 15 | [QTEE](../04_Hardware-Security-Module/QTEE/), [Secure Boot & APDP](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/), [Android](../05_Operating-System/Android/), NPU |
| **STM32 B-U585I-IOT02A** (Cortex-M33, TrustZone) | Bare-metal "ECU", TrustZone-M and MCU crypto | STM32Cube HAL / FreeRTOS | [ProgramC](../08_ProgramC/) topic 20, [AUTOSAR](../05_Operating-System/AUTOSAR/) concepts, SecOC, readout protection |
| **Laptop** | Development + analysis | Windows | Visual Studio, VS Code, Wireshark, STM32CubeIDE, QNX Momentics |

**Why two Pi 4s work well:** both can run QNX 8.0 or 64-bit Linux, and you can swap their roles by swapping SD cards. **Later, a third board:** a **Pi 3B/3B+** adds a *physical* OP-TEE board; another Pi 4 gives you a separate attacker box so Pi-2 stays a clean "victim". The rack and network already have a free slot (10.10.0.13).

**Pi 4 RAM:** QNX recommends an **8 GB** Pi for its quick-start image. With 4 GB, try it first; if the desktop/demo apps are slow, use the console only.

## Step-by-step labs

| # | Guide | You will |
|---|---|---|
| 0 | [**Connections: every cable and pin**](Connections.md) | Wire the whole lab: network, power, serial debug, USB, CAN, HDMI, SWD/JTAG, logic analyser, with a numbered wiring diagram |
| 1 | [Lab setup: rack, network, serial, SSH](01-Lab-Setup.md) | Assemble the rack, build an isolated lab network, get serial consoles and SSH keys on every board |
| 2 | [Raspberry Pi: Linux security](02-Raspberry-Pi-Linux.md) | Install, harden and *check* a Linux system; run the C/C++ courses natively |
| 3 | [Raspberry Pi: QNX 8.0](03-Raspberry-Pi-QNX.md) | Boot QNX, explore the microkernel, write a message-passing server/client, look at security policies |
| 4 | [OP-TEE in QEMU](04-Raspberry-Pi-OP-TEE.md) | Build TF-A + OP-TEE + Linux for QEMU v8, run `xtest`, write a trusted application |
| 5 | [CAN, UDS and automotive networking](05-CAN-and-Automotive-Network.md) | Wire Pi-1, Pi-2 and the STM32 on one CAN bus, sniff/replay frames, run the UDS ECU simulator (0x10/0x22/0x27), attack and defend |
| 6 | [Dragon Q6A](06-Dragon-Q6A.md) | Run Linux and Android, check the Qualcomm security state, use the NPU |
| 7 | [STM32 Discovery](07-STM32-Discovery.md) | Register-level GPIO, UART, CAN node, hardware RNG/crypto, readout protection, TrustZone-M, hardware crypto (AES/PKA/HASH), TF-M |

## Rack

![Home lab rack](Home_Lab_Rack.png)

**Full rack page: [Rack.md](Rack.md)** · **Every cable: [Connections.md](Connections.md)** (unit-by-unit layout, shopping list, assembly steps, cabling, power and heat).

A 10-inch mini rack keeps the boards, switch, router and power in one tidy block. Mini racks in this size range from 4U to 12U ([Project Mini Rack list](https://github.com/geerlingguy/mini-rack)). The 8U DeskPi RackMate T1 fits this lab with room for a fan panel. On a budget, a pegboard with a DIN rail and an acrylic Pi stack gives the same layout.

## Lab rules

1. **Isolate.** Everything sits behind the lab router on `10.10.0.0/24`. Scans, ARP spoofing and fuzzing never leave that subnet.
2. **Serial first.** Each board gets a USB-UART console, so a broken network or firewall rule never locks you out.
3. **Images, not repairs.** Keep a known-good image for every board (SD card, NVMe, SPI firmware backup) and re-flash rather than debug a broken install.
4. **Permanent actions are marked ⛔.** Fuses, OTP, Pi secure-boot keys, STM32 RDP level 2 and RPMB provisioning cannot be undone. The guides say when a step is permanent.
5. **Write it down.** Each guide ends with a results table; fill it in and commit it.
