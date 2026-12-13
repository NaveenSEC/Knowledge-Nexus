# SoC and hardware attacks

> [!WARNING]
> **Heads-up: how this content was made.** This folder was put together from **publicly available research papers, conference talks, vendor advisories and press reports** (linked on each page) **with the help of Claude** (Anthropic's AI assistant). It explains how attacks work so you can **defend** against them and evaluate products. Practise only on hardware you own, in your isolated lab, never on vehicles or devices of others. Several steps can permanently damage or lock a chip ⛔.

Hardware attacks go **below the software**: they read secrets or change behaviour by measuring, disturbing or opening the chip itself. They matter for automotive and embedded security because attackers often **own the device** (a car, an ECU from a scrapyard, a smart meter), so "physical access" is the normal threat model, not an exception.

## Pages

| # | Page | What you learn |
|---|---|---|
| 1 | [Attack types](01-Attack-Types.md) | Every class of hardware attack: interfaces and debug, side channels, fault injection, memory and bus attacks, microarchitectural attacks, invasive attacks, supply chain, boot-ROM bugs, radio |
| 2 | [Real-world attacks](02-Real-World-Attacks.md) | Timeline of 40+ published attacks (1996 → 2026), including automotive (Tesla, VW/BMW gateways, RH850, Tegra), TEEs (Qualcomm, AMD SEV, Intel SGX/TDX), consoles, phones, wallets |
| 3 | [Papers and study path](03-Papers-and-Study.md) | Foundational white papers, books, conferences, tools and a step-by-step study plan |
| 4 | [Countermeasures and lab](04-Countermeasures-and-Lab.md) | Defences per attack class, a design checklist for SoCs/ECUs, and safe exercises for your home lab |

## The big picture

```mermaid
flowchart TB
    HW["Hardware attacks"] --> NI["Non-invasive<br/>(chip untouched)"]
    HW --> SI["Semi-invasive<br/>(package opened, die not contacted)"]
    HW --> IN["Invasive<br/>(die probed or modified)"]
    HW --> RM["Remote / software-induced<br/>(no physical access)"]
    NI --> NI1["Debug ports: JTAG, SWD, UART"]
    NI --> NI2["Side channels: timing, power, EM, acoustic"]
    NI --> NI3["Fault injection: voltage, clock, EM pulse"]
    NI --> NI4["Bus / memory: probing, interposers, cold boot, DMA"]
    SI --> SI1["Laser and optical fault injection"]
    SI --> SI2["Photon emission, thermal imaging"]
    IN --> IN1["Microprobing, FIB edits"]
    IN --> IN2["Delayering, ROM / netlist extraction"]
    RM --> RM1["Cache and speculative execution (Spectre, Meltdown)"]
    RM --> RM2["Rowhammer, software-controlled glitches (CLKSCREW, Plundervolt)"]
    RM --> RM3["Power / frequency side channels via software (Hertzbleed, Platypus)"]
```

## Attacker capability ladder

| Level | Equipment and cost (rough) | Typical attacks | Who |
|---|---|---|---|
| 1. Hobbyist | USB-UART, logic analyser, Raspberry Pi (< $100) | Open UART/JTAG, SPI flash dump, simple voltage glitch | Tuners, curious owners |
| 2. Skilled individual | ChipWhisperer-class kit, EM probe, oscilloscope ($300–5,000) | Power analysis, voltage/clock/EM glitching of MCUs and SoCs | Researchers, "chip tuning" industry, thieves' tool makers |
| 3. Lab | Laser FI station, DDR interposer, high-end scopes ($10k–500k) | Laser faults, memory-bus interposition, precise side-channel attacks | Universities, evaluation labs, organised crime |
| 4. Nation state / chip lab | FIB, SEM, delayering ($1M+) | Microprobing, ROM extraction, circuit edits | Intelligence agencies, top labs |

Certification schemes (Common Criteria, SESIP, PSA Certified, FIPS 140-3) rate resistance in exactly these terms (time, expertise, equipment, access). See [Papers and study path](03-Papers-and-Study.md#standards-that-rate-hardware-attack-resistance).

## Why it matters for your work

- **Automotive:** voltage glitching broke the boot security of the AMD processor in Tesla's infotainment computer (2023) and of an NVIDIA Tegra used in Tesla autopilot and Mercedes infotainment (2021); EM fault injection achieved code execution on VW and BMW gateway ECUs; fault injection bypassed the RH850 debug password. Details: [Real-world attacks](02-Real-World-Attacks.md#automotive-and-transport).
- **TEEs are not physical-attack-proof:** DDR4/DDR5 memory-bus interposers (WireTap, Battering RAM, TEE.fail 2025; DDRop 2026) broke Intel SGX/TDX and AMD SEV-SNP guarantees.
- **Design rule:** secure boot and HSMs ([03](../03_Security-Architecture/), [04](../04_Hardware-Security-Module/Hardware-Deep-Dive/)) must assume glitching and side channels; see [countermeasures](04-Countermeasures-and-Lab.md).

## Related

- [Hardware deep dive: HSM / TEE at silicon level](../04_Hardware-Security-Module/Hardware-Deep-Dive/README.md) · [Secure boot across chips](../03_Security-Architecture/README.md#secure-boot-across-chips)
- [Cyberattacks overview](../12_Cyberattacks/README.md) · [Ethical Hacking Lab](../13_Ethical-Hacking-Lab/README.md) · [Secure coding (glitch-resistant checks)](../10_Coding-Rules/Secure-Coding-Guidelines.md)
