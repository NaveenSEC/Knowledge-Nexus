# Arm profiles: A, R and M, how they work, use cases and suppliers

[← Knowledge-Nexus](../README.md) · Next: **[Arm core internals + what to check on your boards](Arm-Core-Internals.md)**

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Arm doesn't make chips. It designs **architectures** (the rules: instructions, registers, privilege levels, memory model) and **cores** (designs that follow those rules), and licenses them. Chip **suppliers** (Qualcomm, Broadcom, ST, NXP …) build SoCs and microcontrollers from them. The architecture comes in three **profiles**, each made for a different kind of job.

![Arm architecture profiles A, R and M](Arm_Profiles.png)

## Contents

1. [The three profiles at a glance](#1-the-three-profiles-at-a-glance)
2. [How each profile works](#2-how-each-profile-works)
3. [Use cases](#3-use-cases)
4. [Suppliers for each profile](#4-suppliers-for-each-profile)
5. [Words you'll meet](#5-words-youll-meet)
6. [Inside the core + lab checks →](Arm-Core-Internals.md)

## 1. The three profiles at a glance

| | **A-profile** (Application) | **R-profile** (Real-time) | **M-profile** (Microcontroller) |
|---|---|---|---|
| **Built for** | Rich operating systems, many processes, high performance | Hard real-time and functional safety at higher performance | Small, low-power, low-cost, deterministic control |
| **Architecture versions** | Armv7-A (32-bit), **Armv8-A**, **Armv9-A** (64-bit A64; A32/T32 optional) | Armv7-R, **Armv8-R** (32-bit; Cortex-R82 is 64-bit Armv8-R AArch64) | Armv6-M, Armv7-M/7E-M, **Armv8-M**, **Armv8.1-M** (Thumb/T32 only) |
| **Memory protection** | **MMU**: virtual memory, page tables, two-stage translation for hypervisors | **MPU** (protection regions); R82 adds an optional MMU for rich OSes | **MPU** only; no virtual memory |
| **Fast local memory** | Caches (L1/L2/L3) | Caches + **TCM** (tightly coupled memory, fixed latency) | On-chip flash + SRAM, optional caches/TCM (M7, M55, M85) |
| **Privilege levels** | EL0 apps, EL1 kernel, EL2 hypervisor, EL3 secure monitor | EL0, EL1, EL2 (hypervisor for real-time VMs) | Thread/Handler mode, privileged/unprivileged |
| **Interrupt controller** | GIC (Generic Interrupt Controller) | GIC, low and predictable latency | **NVIC** built into the core |
| **Security** | TrustZone (Secure/Non-secure worlds), PAC/BTI, MTE, Realms (CCA) on newer versions | Lockstep or split-lock core pairs for ASIL D, virtualization isolation | TrustZone for Armv8-M; PACBTI on Armv8.1-M (e.g. Cortex-M85) |
| **Typical cores** | Cortex-A53, A55, A72, A76, A78, A78AE, A720AE; since 2025 the **C1** family (C1-Ultra / Premium / Pro / Nano); Neoverse for servers | Cortex-R4, R5, R8, **R52, R52+**, **R82, R82AE** | Cortex-M0+, M3, **M4**, M7, M23, **M33**, M35P, M52, M55, M85 |
| **Typical software** | Linux, Android, QNX, Windows, hypervisors | AUTOSAR Classic, safety RTOSes, Zephyr; Linux possible on R82 | FreeRTOS, Zephyr, Eclipse ThreadX, AUTOSAR Classic, bare metal |
| **Clock / size** | ~1–4+ GHz, multi-core clusters, GBs of DRAM | Hundreds of MHz to ~1 GHz, several cores, MBs of SRAM | Tens to hundreds of MHz, KB to a few MB of SRAM |
| **In your home lab** | Pi 4 (4× Cortex-A72), Dragon Q6A (Cortex-A78 + Cortex-A55) | none yet | STM32 IoT Discovery (Cortex-M4 on B-L475E-IOT01A, Cortex-M33 on B-U585I-IOT02A) |

## 2. How each profile works

### A-profile: run a full operating system
- **Virtual memory:** every process sees its own address space. The **MMU** translates each virtual address to a physical one through page tables, and the TLB caches recent translations. A hypervisor adds a second translation stage, so guests can't see each other's memory.
- **Exception levels:** software runs at EL0 (apps), EL1 (OS kernel), EL2 (hypervisor) and EL3 (secure monitor). Moving up only happens through exceptions (system calls, interrupts, `SMC`/`HVC`).
- **TrustZone** splits the system into a Normal world (Linux, QNX) and a Secure world (a TEE such as OP-TEE or Qualcomm's QTEE). The EL3 monitor switches between them.
- **Performance features:** deep out-of-order pipelines, big/little clusters (DynamIQ), NEON/SVE vector units, large caches with hardware coherency.
- **What it costs:** more power, and less predictable timing (caches, TLB misses, speculation).

### R-profile: fast, predictable and safe
- **Deterministic timing:** an MPU instead of page tables (no TLB misses), TCM with a fixed number of cycles, and short interrupt latency.
- **Safety hardware:** cores can run in **lockstep**: two cores execute the same code and a checker compares them every cycle, which catches random hardware faults for ASIL D. **Split-lock** lets you choose per product between lockstep pairs or independent cores.
- **Virtualization for real time:** Armv8-R adds EL2, so several real-time OSes or AUTOSAR partitions can share one core safely.
- **Where you find it:** safety islands inside big SoCs (ADAS), zone/domain controllers, storage controllers, modems.

### M-profile: small and simple
- **Simple programming model:** Thread mode (normal code) and Handler mode (interrupts), two stack pointers (MSP, PSP), and C code all the way down: even interrupt handlers are plain C functions.
- **NVIC:** on an interrupt, the core **saves registers automatically** and jumps through the vector table. Back-to-back interrupts are **tail-chained** without restoring and re-saving. This gives low, predictable latency.
- **Boot:** the first word of the vector table is the initial stack pointer and the second is the reset handler. No bootloader is needed.
- **Protection:** an MPU with a few regions. **TrustZone-M** (Armv8-M) splits memory and peripherals into Secure and Non-secure by address. That's how secure firmware (e.g. TF-M) protects keys on a Cortex-M33.
- **Extras:** DSP instructions and FPU (M4F, M7, M33), **Helium** vector extension for ML/DSP (M52, M55, M85), PACBTI against control-flow attacks (M85).

## 3. Use cases

| Area | A-profile | R-profile | M-profile |
|---|---|---|---|
| **Automotive** | Digital cockpit, infotainment, ADAS/AD compute, central vehicle computers, gateways | Safety islands inside ADAS SoCs, zone/domain controllers, powertrain, chassis | Body ECUs, sensors, motor control, battery management, small zone nodes, security enclaves |
| **Mobile and PC** | Application processors (phones, tablets, laptops) | Modem and baseband control | Sensor hubs, power management, touch controllers |
| **Industrial / robotics** | HMI, vision, robot controllers running Linux/QNX | Motion control and safety controllers | PLC I/O, drives, sensors, actuators |
| **IoT / consumer** | Smart displays, gateways, set-top boxes, Raspberry Pi | Storage (SSD/HDD) controllers | Wearables, smart-home devices, Bluetooth/Wi-Fi chips |
| **Data centre** | Servers (Neoverse cores) | Storage and networking controllers | Board management, power and root-of-trust controllers |
| **Medical** | Imaging and patient monitors | Infusion pumps, safety controllers | Small sensors and wearables |

**One car uses all three:**
- A-profile for the cockpit and ADAS.
- R-profile for the safety island that watches them.
- M-profile in dozens of small ECUs and as security enclaves.

Arm's automotive compute subsystem, **Zena CSS**, combines exactly this: a cluster of Cortex-A720AE cores, a Cortex-R82AE safety island, and a Cortex-M-based security enclave.

## 4. Suppliers for each profile

These are **examples of current product families**. Each supplier has many parts, and core choices change between generations, so check the datasheet of the exact part.

### A-profile suppliers

| Supplier | Product families (examples) | Arm cores | Typical use |
|---|---|---|---|
| **Qualcomm** | Snapdragon (phones/PCs), QCS/QCM IoT (e.g. **QCS6490** in your Dragon Q6A), Snapdragon Ride / Cockpit (SA8xxx) | Kryo cores built on Cortex-A (QCS6490: A78 + A55); newer high-end chips use Qualcomm's own **Oryon** cores (architecture licence) | Phones, IoT, automotive cockpit and ADAS |
| **Broadcom** | BCM2711 (**Raspberry Pi 4**), BCM2712 (Raspberry Pi 5) | Cortex-A72 (Pi 4), Cortex-A76 (Pi 5) | Single-board computers, set-top boxes |
| **MediaTek** | Dimensity (phones), Genio (IoT), Dimensity Auto | Cortex-A and the new C1 cores (first Lumex C1 phones in 2025) | Phones, IoT, automotive |
| **Samsung** | Exynos (phones), Exynos Auto | Cortex-A / C1 | Phones, infotainment |
| **NXP** | i.MX 8 / i.MX 9 (industrial, automotive), S32G (vehicle networking) | Cortex-A53, A55; S32G pairs A53 with Cortex-M7 | Gateways, industrial HMI, IVI |
| **Renesas** | R-Car Gen3/Gen4 (automotive), RZ/G and RZ/V (industrial) | Cortex-A53, A55, A57, A76 | Cockpit, ADAS, gateways, industrial |
| **Texas Instruments** | Jacinto 7 (TDA4 ADAS), Sitara AM6x | Cortex-A72, A53 (+ R5F islands) | ADAS, industrial, gateways |
| **NVIDIA** | DRIVE Orin, DRIVE Thor, Jetson | Cortex-A78AE (Orin); Neoverse-class cores (Thor) | Autonomous driving, robotics |
| **AMD (Xilinx)** | Zynq UltraScale+ MPSoC, Versal | Cortex-A53 / A72 (+ R5F) | FPGA SoCs: automotive, aerospace, industrial |
| **Rockchip, Allwinner** | RK3588 and others | Cortex-A76 / A55 | Low-cost boards, tablets, TV boxes |
| **Apple** | M- and A-series | Own designs (architecture licence) | Phones, laptops |
| **Cloud providers** | AWS Graviton, Google Axion, Microsoft Cobalt, NVIDIA Grace | Neoverse V/N cores | Servers |

### R-profile suppliers

| Supplier | Product families (examples) | Arm cores | Typical use |
|---|---|---|---|
| **STMicroelectronics** | **Stellar** SR6 automotive MCUs | Up to 6× **Cortex-R52+**, lockstep / split-lock | Zone and domain controllers, powertrain, vehicle integration |
| **NXP** | **S32Z / S32E** real-time processors | 8× **Cortex-R52** (split/lock) + lockstep Cortex-M33 system manager | Safety processors, zonal and actuation control |
| **Renesas** | R-Car S4 (car-to-server gateway), RZ/T2 (industrial motion) | Cortex-R52 | Gateways, industrial drives |
| **Texas Instruments** | Hercules TMS570 / RM4x, Sitara AM2x MCUs, R5F islands in Jacinto 7 | Cortex-R4F / R5F | Safety MCUs, motor control, ADAS MCU islands |
| **NVIDIA** | Safety island in DRIVE Orin | Lockstep Cortex-R52 | ADAS safety monitoring |
| **Ambarella** | CV3-AD automotive AI domain controllers | Lockstep Cortex-R52 pairs | ADAS safety |
| **AMD (Xilinx)** | Zynq UltraScale+, Versal | Cortex-R5F (newer parts R52) | Real-time side of FPGA SoCs |
| **SoCs built on Arm Zena CSS** | Automotive SoCs from Zena licensees | Cortex-R82AE safety island | ASIL D safety island, SoC boot, system control |
| **Storage / modem makers** | SSD and HDD controllers, cellular modems | Cortex-R5 / R8 / R82 | Real-time firmware inside devices |

### M-profile suppliers

| Supplier | Product families (examples) | Arm cores | Typical use |
|---|---|---|---|
| **STMicroelectronics** | **STM32** (F0…F7, L4 in your B-L475E-IOT01A, U5 in B-U585I-IOT02A, H7, N6) | M0+, M3, M4, M7, M33, M55, M85 | General purpose, IoT, motor control, ML at the edge |
| **NXP** | LPC, Kinetis, MCX, i.MX RT crossover, **S32K** (automotive) | M0+, M4, M7, M33 | Automotive body/ECUs (S32K), industrial, IoT |
| **Infineon** | TRAVEO T2G (automotive), PSoC, XMC | M0+, M4, M7, M33 | Automotive body and cluster, industrial |
| **Renesas** | **RA** family | M23, M33, M4, M85 | Industrial, IoT, security |
| **Microchip** | SAM D/E/L/C, PIC32C | M0+, M4, M7, M23 | Industrial, consumer |
| **Texas Instruments** | MSPM0, Tiva C, SimpleLink CC13xx/CC26xx | M0+, M4F, M33 | Low-cost control, wireless |
| **Nordic Semiconductor** | nRF52, nRF53, nRF54 | M4, M33 | Bluetooth LE, Thread, wearables |
| **Raspberry Pi** | RP2040, RP2350 | M0+ (RP2040), M33 (RP2350) | Hobby and education boards, Pico |
| **Silicon Labs** | EFR32 wireless SoCs | M33 | IoT wireless |
| **GigaDevice, Artery** and others | GD32, AT32 | M3, M4, M33 | Low-cost STM32-class MCUs |
| **Alif Semiconductor** | Ensemble | M55 + Ethos-U NPU | Battery-powered edge AI |
| **Inside big SoCs** | Zena CSS runtime security engine (RSE); power and sensor hubs in many SoCs | Cortex-M55 and others | Secure boot, key management, power control |

**Not Arm:** some well-known automotive and IoT chips use other architectures, for example Infineon **AURIX** (TriCore), Renesas **RH850** (Renesas' own architecture), and Espressif **ESP32** (Xtensa or RISC-V). Your repo's [RH850 secure boot material](../03_Security-Architecture/) belongs to that group.

## 5. Words you'll meet

| Term | Meaning |
|---|---|
| **Architecture** (Armv8-A, Armv8-M …) | The rulebook: instructions, registers, privilege model, memory model |
| **Core / microarchitecture** (Cortex-A72 …) | One design that implements an architecture: pipeline width, caches, speed |
| **Core licence vs architecture licence** | Use Arm's core design as-is, or design your own core that follows the architecture (Apple, Qualcomm Oryon) |
| **AE** (A78AE, R82AE …) | "Automotive Enhanced": safety features such as split-lock for ISO 26262 |
| **DynamIQ / big.LITTLE** | Mixing fast and efficient cores in one cluster (Q6A: A78 + A55) |
| **CSS** (Compute Subsystem) | Arm's pre-integrated block of cores + interconnect + system IP: Lumex (mobile), Zena (automotive), Neoverse CSS (servers) |
| **TrustZone** | Hardware split into Secure and Non-secure worlds (A-profile), or Secure/Non-secure memory regions (M-profile) |
| **Lockstep / split-lock** | Two cores run the same code and are compared each cycle (safety), or run independently (performance) |

## References

- Arm architecture overviews (A, R, M profiles): https://www.arm.com/architecture
- Arm M-profile architectures (Helium, PACBTI, Custom Instructions): https://arm.com/architecture/cpu/m-profile
- Arm Cortex-M product list (M52, M55, M85 with Helium): https://www.arm.com/product-filter/cortex-m
- Arm C1 / Lumex announcement (Armv9.3, C1-Ultra/Premium/Pro/Nano): https://newsroom.arm.com/news/announcing-lumex-css-platform-ai-era · https://www.arm.com/products/silicon-ip-cpu/c1-pro
- Arm Zena CSS (A720AE cluster, R82AE safety island): https://newsroom.arm.com/news/arm-unveils-zena-css · https://www.arm.com/products/silicon-ip-cpu/cortex-r/cortex-r82ae
- Arm on Cortex-R in automotive (Stellar, S32Z/E, Orin, R-Car S4, Ambarella): https://newsroom.arm.com/blog/cortex-r-automotive
- ST Stellar SR6 (Cortex-R52+): https://www.st.com/en/automotive-microcontrollers/stellar-32-bit-automotive-mcus/products.html
- NXP S32Z2 (8× Cortex-R52, Cortex-M33 system manager): https://www.nxp.com/products/S32Z2
- ST on Cortex-M55/M85 in STM32: https://www.st.com/content/st_com/en/arm-32-bit-microcontrollers/arm-cortex-m85.html
- Supplier product pages for every other family listed (check the exact part's datasheet)
