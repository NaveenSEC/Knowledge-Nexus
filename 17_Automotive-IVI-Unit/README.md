# Automotive IVI Unit: Infotainment + Cluster + ADAS in one box

> [!WARNING]
> **Heads-up: how this content was made.** This folder was put together from **publicly available documents** (OEM and supplier press releases, QNX/Qualcomm/AUTOSAR public documentation, UNECE regulations, trade press) **with the help of Claude (Anthropic's AI assistant)**. OEM details are what each company or the press has published, labelled as such. No confidential or NDA information is used. Architectures change from model to model, so verify before you rely on a detail.

An **automotive IVI unit** in this sense (also called *convergent unit*, *cockpit domain controller*, *central compute unit* or *cockpit + ADAS fusion box*) is one ECU that replaces several older boxes: the **head unit / infotainment (IVI)**, the **digital instrument cluster**, often the **head-up display**, and increasingly **ADAS** (driver assistance) and the **gateway**. One big SoC runs a **hypervisor** with several operating systems, and a small **safety MCU** runs **AUTOSAR Classic** next to it.

```mermaid
flowchart LR
    subgraph OLD["Before: one ECU per function"]
        direction TB
        H["Head unit<br/>(Linux/Android)"]
        C["Instrument cluster<br/>(QNX / RTOS)"]
        A["ADAS camera ECU<br/>(RTOS)"]
        G["Gateway<br/>(AUTOSAR)"]
        HU["HUD"]
    end
    subgraph NEW["Now: one IVI unit"]
        direction TB
        SOC["Big SoC (e.g. Snapdragon Ride Flex)<br/>QNX Hypervisor host:<br/>cluster + safety on QNX,<br/>Android Automotive guest for IVI,<br/>ADAS partition"]
        MCU["Safety MCU<br/>AUTOSAR Classic:<br/>CAN, power, SecOC, watchdog"]
        SOC <--> MCU
    end
    OLD -- "consolidation" --> NEW
```

## Pages

| # | Page | What you learn |
|---|---|---|
| 1 | [Architecture](01-Architecture.md) | Hardware blocks (incl. **Ethernet backbone, displays, cameras/radar, CAN/LIN** with their security), **QNX Hypervisor with Android on top**, **AUTOSAR on the MCU**, boot order, inter-VM communication, networks |
| 2 | [OTA updates](02-OTA.md) | End-to-end OTA: backend, Uptane, TCU, update master, A/B partitions, MCU flashing via UDS, rollback, UN R156 / ISO 24089 / AIS-190 |
| 3 | [Security of the IVI unit](03-Security.md) | Threats (TARA), security measures layer by layer: secure boot, hypervisor isolation, Android and QNX hardening, MCU HSM, firewall, IDS, keys |
| 4 | [Vehicle ECU placement and security](04-Vehicle-ECU-Placement.md) | Where ECUs sit in a car, distributed → domain → zonal, networks, gateway, security measures per layer |
| 5 | [Five OEMs compared](05-OEM-Comparison.md) | Mercedes-Benz, BYD (China), Toyota (Japan), Tesla (US), Mahindra (India): architecture, ECU count, how infotainment is connected, published security measures |
| 6 | [Best practices](06-Best-Practices.md) | Checklist across concept, development, production and operation, mapped to UN R155/R156, ISO/SAE 21434, ISO 24089, AIS-189/190 |

## Key terms

| Term | Meaning |
|---|---|
| **IVI** | In-vehicle infotainment: navigation, media, apps, phone projection |
| **Cluster / IC** | Instrument cluster: speed, warnings, telltales. **Safety relevant** (ASIL B typical) |
| **ADAS** | Advanced driver assistance: ACC, lane keeping, AEB, parking. ASIL B–D |
| **Mixed criticality** | Safety-critical and non-safety software on the **same chip**, kept apart by the hypervisor |
| **Hypervisor (type 1)** | Software that runs directly on the SoC and hosts virtual machines; here the **QNX Hypervisor** |
| **AAOS** | Android Automotive OS: full Android running the infotainment, with Google services optional |
| **Safety MCU** | Small automotive microcontroller (e.g. Infineon AURIX, Renesas RH850, NXP S32K) with an HSM; runs AUTOSAR Classic |
| **SDV** | Software-defined vehicle: features delivered and changed by software and OTA |
| **CSMS / SUMS** | Cyber Security / Software Update Management System required by UN R155 / R156 (India: AIS-189 / AIS-190) |

## Related pages in this repo

- QNX: [boot sequence](../05_Operating-System/QNX/QNX-Boot-Sequence.md), [commands incl. security checks](../05_Operating-System/QNX/QNX-Commands.md), [build an image](../05_Operating-System/QNX/Build-QNX-Image-Raspberry-Pi-4.md)
- Android: [build Android for Pi 4](../05_Operating-System/Android/Build-Android-Image-Raspberry-Pi-4.md) · AUTOSAR: [AUTOSAR on Pi 4](../05_Operating-System/AUTOSAR/AUTOSAR-on-Raspberry-Pi-4.md)
- Crypto used here: [SecOC, SHE, secure boot flows](../06_Cryptography/docs/08-flow-diagrams.md#g-protocols-and-automotive)
- Hardware: [HSM](../04_Hardware-Security-Module/), [Arm profiles A/R/M](../15_Arm-Profiles/README.md) · Standards: [NIST](../16_NIST-Cybersecurity/README.md), [secure coding](../10_Coding-Rules/Secure-Coding-Guidelines.md)
