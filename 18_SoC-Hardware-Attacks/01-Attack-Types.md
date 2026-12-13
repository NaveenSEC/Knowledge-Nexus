# 1. Hardware attack types

[← SoC and hardware attacks](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Compiled from **public research papers, books and talks** (see [Papers and study path](03-Papers-and-Study.md)) **with the help of Claude**. Descriptions are conceptual; they are for defence, evaluation and learning on your own hardware.

## Overview table

| # | Class | What the attacker does | Typical goal | Physical access? | Cost |
|---|---|---|---|---|---|
| 1 | **Debug and test interfaces** | Use JTAG/SWD/UART/boot modes left open | Read memory/firmware, run code | Yes | $ |
| 2 | **External memory and bus** | Read/modify SPI flash, eMMC, DRAM, buses | Dump firmware, steal keys, change code | Yes | $–$$$ |
| 3 | **Side-channel analysis** | Measure time, power, EM, sound, light while the chip works | Recover keys | Usually yes (timing can be remote) | $–$$ |
| 4 | **Fault injection** | Disturb voltage, clock, EM field, light, temperature | Skip checks (secure boot, debug lock), cause faulty crypto output | Yes | $–$$$ |
| 5 | **Microarchitectural** | Abuse caches, speculation, DRAM disturbance from software | Read other processes/VMs/TEEs, flip bits | **No** (software) | $ |
| 6 | **Invasive / semi-invasive** | Open the package, probe or image the die | Extract ROM/keys, defeat protections | Yes, destructive | $$$$ |
| 7 | **Supply chain** | Add or swap hardware (trojans, implants, counterfeits) | Persistent backdoor | Before delivery | $$–$$$$ |
| 8 | **Boot ROM / hardware logic bugs** | Exploit unfixable bugs in mask ROM or hardware state machines | Permanent jailbreak | Usually yes | $ |
| 9 | **Radio / proximity** | Relay, replay or jam radio signals | Unlock / start cars, spoof sensors | Nearby | $–$$ |

---

## 1. Debug and test interfaces

```mermaid
flowchart LR
    PCB["ECU / board"] --> UART["UART console<br/>(boot logs, root shell?)"]
    PCB --> JTAG["JTAG / SWD<br/>(halt CPU, read RAM/flash)"]
    PCB --> BOOT["Boot-mode pins / recovery<br/>(USB download, serial bootloader)"]
    PCB --> TP["Test points, unpopulated headers"]
    UART --> GOAL["Firmware, keys, code execution"]
    JTAG --> GOAL
    BOOT --> GOAL
```

| Technique | Details | Defence |
|---|---|---|
| Find pins | Visual inspection, continuity test, tools like JTAGulator | Remove headers, but **don't rely on hiding** |
| UART console | Boot logs reveal versions, memory map; sometimes a root shell | Disable or authenticate the console in production |
| JTAG/SWD | Halt the core, read/write memory and registers | Lifecycle fuses lock debug; authenticated re-open ([secure JTAG](../03_Security-Architecture/Security-Concepts/Secure-JTAG.md)) |
| Vendor recovery modes | Qualcomm EDL, NXP serial download, ST bootloader, Tegra RCM | Only accept signed loaders after secure boot is enabled |
| Debug password / ID code | 16-byte password on many MCUs | Combine with fault-injection countermeasures (passwords were glitched, see [RH850 case](02-Real-World-Attacks.md#automotive-and-transport)) |

## 2. External memory and bus attacks

| Technique | How | Defence |
|---|---|---|
| **SPI NOR / eMMC / UFS dump** | Clip or desolder the chip, read it with a programmer | Encrypt firmware and data; keys only inside the SoC |
| **Bus sniffing** (SPI, I²C, eMMC, PCIe) | Logic analyser on traces between chips | Don't send keys over external buses; authenticated/encrypted links |
| **TPM / secure-element sniffing** | Read the bus between CPU and a discrete TPM (e.g. BitLocker key on LPC/SPI) | Parameter encryption, firmware TPM, or integrated security |
| **DRAM interposer** | Device between DIMM and slot records or alters memory traffic | Memory encryption **with integrity and freshness**; physical protection |
| **Cold boot** | Cool DRAM, reboot or move it, read remaining data | Clear memory on reset, memory encryption |
| **DMA attacks** | Malicious PCIe/Thunderbolt device reads RAM | IOMMU/SMMU enabled from early boot |
| **Flash swap / TOCTOU** | Change flash after verification but before use | Copy-then-verify into internal RAM; verify what is executed |

## 3. Side-channel analysis

```mermaid
flowchart LR
    KEY["Secret key inside chip"] --> OP["Crypto operation<br/>(AES round, ECC scalar multiply)"]
    OP --> LEAK["Physical leakage<br/>time · power · EM · sound · light"]
    LEAK --> MEAS["Measurement<br/>(scope, EM probe, timer)"]
    MEAS --> STAT["Statistics<br/>SPA · DPA · CPA · template · ML"]
    STAT --> REC["Key bytes recovered"]
```

| Type | Leaks through | Classic result | Defence |
|---|---|---|---|
| **Timing** | Execution time depends on secret (branches, early-exit compares, table lookups) | Kocher 1996 (RSA/DH); remote attacks on TLS, TPM-Fail 2019 | Constant-time code and hardware |
| **Simple power analysis (SPA)** | One trace shows the operation sequence (e.g. square vs multiply) | Read an RSA exponent from one trace | Regular algorithms (Montgomery ladder), no secret-dependent branches |
| **Differential / correlation power analysis (DPA/CPA)** | Many traces + statistics on intermediate values | Kocher et al. 1999; AES keys from MCUs in minutes | Masking, shuffling, noise, hardware with balanced logic |
| **Electromagnetic (EM)** | Local EM field near a block of the die | Works through packages, more local than power | Shielding plus the same algorithmic countermeasures |
| **Template / deep-learning attacks** | Profiling on a copy of the device | Few traces needed | Higher-order masking, certified implementations |
| **Acoustic / optical / thermal** | Coil whine, LED flicker, heat | Proof-of-concepts (e.g. RSA via acoustic) | Filtering, constant behaviour |
| **Software-observable power/frequency** | Power-management interfaces or frequency scaling visible to software | Platypus 2020 (RAPL), Hertzbleed 2022 | Restrict energy counters, constant-time code |

## 4. Fault injection (FI)

```mermaid
flowchart TB
    subgraph METHODS["How to inject a fault"]
        direction LR
        V["Voltage glitch<br/>(crowbar the core supply)"]
        C["Clock glitch<br/>(short clock cycle)"]
        EM["EM pulse<br/>(coil above the die)"]
        L["Laser / light<br/>(on decapped die)"]
        T["Temperature / body bias"]
        SW["Software-induced<br/>(DVFS abuse, Rowhammer)"]
    end
    METHODS --> EFF["Effect: instruction skipped, register / memory bit flipped,<br/>wrong branch, corrupted crypto result"]
    EFF --> G1["Bypass a check<br/>(secure boot, debug password, RDP)"]
    EFF --> G2["Differential fault analysis<br/>(faulty + correct ciphertext → key)"]
    EFF --> G3["Escalate privileges<br/>(e.g. corrupt a page table)"]
```

| Method | Precision | Typical target | Examples |
|---|---|---|---|
| **Voltage glitching** | Time-precise, spatially global | Boot ROM signature checks, read-out protection | Xbox 360 reset glitch, Tesla/AMD-SP 2023, Tegra X2 2021, nRF52 APPROTECT 2020 |
| **Clock glitching** | Very time-precise; needs external clock | Older MCUs, smart cards | Smart-card attacks, simple MCUs |
| **EM fault injection** | Local + timed, no board changes | MCU/SoC on a running ECU | VW/BMW gateway ECUs (2023), automotive MCUs |
| **Laser fault injection** | Single transistors/bits | Smart cards, secure elements | Evaluation labs |
| **Software-induced faults** | Remote | Undervolting/overclocking interfaces, DRAM disturbance | CLKSCREW 2017, Plundervolt 2019, Rowhammer 2014 |
| **Differential fault analysis (DFA)** | Needs a faulty and a correct output | AES last rounds, RSA-CRT (one fault → factor N) | Boneh-DeMillo-Lipton 1997 |

## 5. Microarchitectural attacks (software, no physical access)

| Attack family | Mechanism | Examples | Defence |
|---|---|---|---|
| **Cache side channels** | Measure cache hits/misses of a victim (Flush+Reload, Prime+Probe) | Key extraction from TEEs and other VMs (e.g. Qualcomm QSEE ECDSA, 2019) | Constant-time code, cache partitioning, flush on world switch |
| **Transient execution** | Speculative / out-of-order execution leaves cache traces | Spectre, Meltdown (2018), Foreshadow, ZombieLoad, Downfall (2023) | Microcode, kernel isolation (KPTI), barriers, new silicon |
| **Data-memory prefetchers** | Hardware prefetchers act on secret data | GoFetch (Apple M-series, 2024) | Disable prefetcher for secrets, constant-time code |
| **DRAM disturbance** | Hammering rows flips bits in neighbours | Rowhammer (2014), TRRespass, Half-Double | ECC, refresh mitigations, isolation |
| **Software-controlled voltage/frequency** | OS-level interfaces push the chip out of spec | CLKSCREW (Arm TrustZone), Plundervolt (Intel SGX) | Lock DVFS from untrusted software |

## 6. Invasive and semi-invasive attacks

| Technique | What it gives | Defence |
|---|---|---|
| **Decapsulation** (acid / laser) | Access to the die surface | Detection is hard; protect secrets electrically |
| **Optical imaging / delayering** | Read mask ROM bits, reverse-engineer circuits | Encrypted ROM, no secrets in ROM |
| **Microprobing** | Place needles on internal buses to read keys | Active shield meshes, bus encryption |
| **Focused ion beam (FIB)** | Cut/add wires: re-enable debug, bypass sensors | Distributed security logic, integrity checks |
| **Photon emission / thermal** | See which transistors switch | Countermeasures as for side channels |

## 7. Supply-chain and hardware implants

| Type | Example idea | Defence |
|---|---|---|
| Hardware trojan in the design | Malicious logic added in RTL or by a foundry | Trusted foundries, design verification, post-silicon testing |
| Board-level implant | Extra chip on a board or inside a cable | Inspection, X-ray, component authentication |
| Counterfeit / recycled chips | Wrong or reused parts, weaker security | Authorised distribution, device attestation |
| Modified service tools | Malicious diagnostic dongle | Signed tools, UDS 0x29 authentication |

## 8. Boot ROM and hardware logic bugs

Mask ROM can't be patched. A bug there gives a **permanent** jailbreak for every device of that revision.

| Example | Bug | Effect |
|---|---|---|
| **Fusée Gelée** (NVIDIA Tegra X1, 2018) | Buffer overflow in the USB recovery mode (RCM) of the boot ROM | Code execution before secure boot on Nintendo Switch and other Tegra X1 devices |
| **checkm8** (Apple A5–A11, 2019) | Use-after-free in the SecureROM USB DFU code | Unpatchable boot-ROM exploit on hundreds of millions of iPhones |
| **Qualcomm EDL programmers** (2018) | Leaked/weak signed emergency-download programmers | Memory access on many phones |

## 9. Radio and proximity

| Attack | How | Defence |
|---|---|---|
| **Relay attack** on keyless entry | Two radios extend the distance between car and key | UWB distance bounding, motion-sensing keys |
| **Weak key-fob crypto** | Short keys / proprietary ciphers (e.g. DST40) | Standard crypto (AES-128+), long keys |
| **BLE phone-as-key relay** | Relay BLE link-layer messages | Distance bounding, UWB |
| **Sensor spoofing / jamming** | Fake GNSS, radar or lidar signals | Sensor fusion, plausibility, authenticated GNSS |

## References

See [Papers and study path](03-Papers-and-Study.md) for the full list; key ones:
- O'Flynn & van Woudenberg, *The Hardware Hacking Handbook* (No Starch Press, 2021)
- Kocher, Jaffe, Jun, *Differential Power Analysis* (CRYPTO 1999); Kocher, *Timing Attacks on Implementations of Diffie-Hellman, RSA, DSS* (CRYPTO 1996)
- Boneh, DeMillo, Lipton, *On the Importance of Checking Cryptographic Protocols for Faults* (EUROCRYPT 1997)
- Skorobogatov, *Semi-invasive attacks: a new approach to hardware security analysis* (Cambridge tech report UCAM-CL-TR-630, 2005)
