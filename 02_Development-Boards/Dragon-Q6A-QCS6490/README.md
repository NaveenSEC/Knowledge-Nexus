# Radxa Dragon Q6A (Qualcomm QCS6490)

A credit-card-sized single board computer for industrial IoT and edge AI, built on the Qualcomm Dragonwing QCS6490. It is one of the cheapest ways to get hands-on with a modern Qualcomm SoC: its NPU, its Linux support, and the same Qualcomm security tooling used on bigger chips.

**Compare it with the SA8775P, SA8255P and other Qualcomm chips:** [Comparison.md](Comparison.md)

**Secure boot and APDP (debug policy) flows on this board:** [Secure-Boot-and-APDP/](Secure-Boot-and-APDP/) ([Secure Boot flow](Secure-Boot-and-APDP/Secure-Boot-Flow.md) · [APDP flow](Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md) · [What else you can verify](Secure-Boot-and-APDP/Feature-Verification.md))

## Specifications

| Item | Dragon Q6A |
|---|---|
| SoC | Qualcomm Dragonwing QCS6490, 6 nm |
| CPU | Kryo 670, octa-core "1+3+4": 1× Prime (Cortex-A78) @ 2.7 GHz, 3× Gold (Cortex-A78) @ 2.4 GHz, 4× Silver (Cortex-A55) @ 1.9 GHz |
| AI | 6th-gen Qualcomm AI Engine: Hexagon 770 (dual HVX + Hexagon Tensor Accelerator), up to 12 dense TOPS |
| GPU | Adreno 643 @ up to 812 MHz (OpenGL ES 3.2, Vulkan, OpenCL 2.0) |
| Video | Adreno 633 VPU; HDMI 2.0 (4K30) + MIPI DSI |
| Memory | LPDDR5, up to 16 GB (4/6/8/12/16 GB versions) |
| Storage | microSD, eMMC / UFS modules, M.2 NVMe SSD |
| Connectivity | Gigabit Ethernet, Wi-Fi 6, Bluetooth 5.4 |
| Cameras | 3 MIPI camera connectors |
| Expansion | 40-pin Raspberry Pi–compatible header |
| Power | USB-C PD (12 V) or 12 V input header |
| Size | 85 × 65 mm |
| Software | Linux (mainline kernel device tree available), Ubuntu, Android; Windows 11 IoT Enterprise (limited) |
| Price | From about US$60 (4 GB) |

The QCS6490 is essentially the QCM6490 (used in the Fairphone 5) without the cellular modem. Qualcomm lists the QCS6490 in its Product Longevity Program, with expected availability until July 2036.

## What to use it for in this repo

- **Edge AI:** run small language and vision models on the NPU with Qualcomm AI Hub / Qualcomm AI Engine Direct, and compare with CPU-only inference. A natural next step for the [AI Agents](../../11_AI-Agents/) projects.
- **Platform security practice:** Qualcomm's public Dragonwing security guides (secure boot, QFPROM fuses, SecTools v2, debug policy) list the QCS6490 explicitly, so you can study the same concepts as in [Security Concepts](../../03_Security-Architecture/Security-Concepts/) on a board you own.
- **Embedded Linux:** device tree, boot chain, and kernel work on a mainline-supported Qualcomm board.

> **Before experimenting with secure boot:** blowing QFPROM fuses is permanent. A mistake can leave the board unable to boot anything. Read the full Qualcomm guide first, check whether Radxa supports secure-boot provisioning on this board, and consider a spare board. The step-by-step flow and a no-risk practice path are in [Secure-Boot-and-APDP](Secure-Boot-and-APDP/).

## Getting started

1. Read Radxa's [Dragon Q6A documentation](https://docs.radxa.com/en/dragon/q6a): power supply, OS images, flashing.
2. Flash a Linux image to microSD, UFS or NVMe, then boot and connect over Ethernet or HDMI.
3. Install Qualcomm's AI tooling and run a sample model on the NPU.
4. Log your setup and results in this folder.

## To add

- [ ] Your board variant (RAM size) and OS image version
- [ ] AI benchmarks: tokens/s for a small LLM, FPS for a vision model, NPU vs CPU
- [ ] Boot chain notes: which Qualcomm boot stages run before Linux
- [ ] Security state of your board out of the box (secure boot fused or not): run [verify_security.sh](Secure-Boot-and-APDP/verify_security.sh) and fill in the results table in [Feature-Verification.md](Secure-Boot-and-APDP/Feature-Verification.md#your-results)

## Sources

- [Radxa Dragon Q6A documentation](https://docs.radxa.com/en/dragon/q6a) and [product page](https://radxa.com/products/dragon/q6a)
- [Radxa Dragon Q6A product brief](https://dl.radxa.com/dragon/q6a/docs/rad-doc-0150_radxa_dragon_q6a_product_brief__revision_1.6_g3ffbecb.pdf)
- [CNX Software: Radxa Dragon Q6A](https://www.cnx-software.com/2025/10/27/radxa-dragon-q6a-a-qualcomm-qcs6490-edge-ai-sbc-with-gbe-wifi-6-three-camera-connectors/)
- [Qualcomm QCS6490 product page](https://www.qualcomm.com/internet-of-things/products/q6-series/qcs6490) and [QCS6490/QCM6490 product brief](https://docs.qualcomm.com/doc/87-28733-1/87-28733-1_REV_F_QUALCOMM_QCS6490_QCM6490_Processors_Product_Brief.pdf)
- [Linux kernel device tree patch for the Dragon Q6A](https://lkml.iu.edu/2509.3/00870.html)
- [Qualcomm Dragonwing: Set the QFPROM fuses](https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses) (QCS6490 tab)
