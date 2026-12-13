# 2. Real-world hardware attacks (1996 → 2026)

[← SoC and hardware attacks](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Compiled from **published papers, conference talks, vendor advisories and press coverage** **with the help of Claude**, checked 13 Dec 2026. Each row names its public source so you can read the original. Years are publication years; details are simplified.

## Timeline at a glance

```mermaid
timeline
    title Selected hardware attacks
    1996-1999 : Timing attacks (Kocher) : Fault attacks on RSA-CRT (Boneh, DeMillo, Lipton) : Differential power analysis (Kocher, Jaffe, Jun)
    2008-2011 : Cold boot attack : Xbox 360 reset glitch hack
    2014-2017 : Rowhammer : CLKSCREW (TrustZone via DVFS)
    2018-2019 : Spectre and Meltdown : Fusée Gelée (Tegra X1 boot ROM) : checkm8 (Apple boot ROM) : Plundervolt : TPM-Fail : Qualcomm QSEE ECDSA key extraction
    2020-2022 : nRF52 APPROTECT bypass : Tesla Model X key fob : AMD-SP / SEV glitch : Tegra X2 glitch : Hertzbleed : Starlink terminal glitch
    2023-2024 : Tesla AMD infotainment jailbreak : VW and BMW gateway EM-FI : Downfall : GoFetch
    2025-2026 : WireTap and Battering RAM (DDR4) : TEE.fail (DDR5) : DDRop (active DDR5 interposer)
```

## Automotive and transport

| Year | Target | Technique | What happened | Source |
|---|---|---|---|---|
| 2018 | Tesla Model S key fob (Pektron, DST40 cipher) | Weak 40-bit cipher + radio | Key fob cloned in seconds after pre-computation | Wouters et al., KU Leuven COSIC, *Fast, Furious and Insecure* (TCHES 2019) |
| 2020 | Tesla Model X key fob | BLE firmware-update flaw + weak authentication | Fob reflashed over BLE, car unlocked and paired | Wouters, KU Leuven COSIC (2020) |
| 2021 | NVIDIA Tegra X2 (used in Tesla autopilot and Mercedes-Benz infotainment, per the paper) | **Voltage fault injection** on the boot ROM | Entire boot security circumvented; hidden bootloader found | Bittner et al., *The Forgotten Threat of Voltage Glitching: A Case Study on Nvidia Tegra X2 SoCs* (FDTC 2021, arXiv 2108.06131) |
| 2021 | Immobiliser / ECU firmware | Diagnostic-protocol bypass + fault injection against read-out protection | Firmware extracted from automotive MCUs | Van den Herrewegen, PhD thesis, University of Birmingham (2021) |
| 2023 | **Tesla infotainment (AMD Ryzen / AMD Secure Processor)** | **Voltage glitching** of the AMD-SP early boot verification | "Unpatchable" jailbreak: arbitrary code on the infotainment, paid features unlocked, secrets extracted; physical access needed | Werling, Kühnapfel, Jacob, Drokin (TU Berlin), Black Hat USA 2023 |
| 2023 | **VW and BMW gateway ECUs** | **EM fault injection** combined with software weaknesses in secure bootloaders | Code execution on three gateway ECUs without hardware modification | Pozzobon, Weiss, Mottok, Matoušek, *Fuzzy Fault Injection Attacks Against Secure Automotive Bootloaders* (escar Europe 2023; TROOPERS 23) |
| 2023 | **Renesas RH850** debug protection | Fault injection against the 16-byte ID code check | Debug password bypassed on automotive MCUs | Quarkslab blog, *Bypassing debug password protection on the RH850 family using fault injection* |
| 2023 | GM engine ECUs (MPC5xxx-class MCU) | EM fault injection against boot assist / censorship | Security of the MCU bypassed | O'Flynn, Circuit Cellar, *Low-Level Automotive ECU Security* |
| 2023 | Keyless car theft via CAN | Physical **CAN injection** through headlight wiring | Cars stolen with a "smart speaker" device | Tindell, *CAN Injection: keyless car theft* (2023) |

## Trusted execution environments and servers

| Year | Target | Technique | What happened | Source |
|---|---|---|---|---|
| 2017 | Arm TrustZone (Nexus 6, Qualcomm) | **CLKSCREW**: software abuses DVFS to overclock and fault the secure world | Keys extracted / signature checks bypassed from software | Tang, Sethumadhavan, Stolfo, USENIX Security 2017 |
| 2019 | Qualcomm QSEE keystore | **Cache side channel** on ECDSA in TrustZone | ECDSA keys extracted from the hardware-backed keystore | Ryan (NCC Group), *Hardware-Backed Heist*, CCS 2019 |
| 2019 | Intel SGX | **Plundervolt**: software undervolting | Faults inside enclaves, key extraction | Murdock et al., IEEE S&P 2020 |
| 2019 | TPMs (Intel fTPM, STMicro TPM) | **TPM-Fail**: timing leakage in ECDSA | Private keys recovered, some remotely | Moghimi et al., USENIX Security 2020 |
| 2021 | AMD SEV (AMD Secure Processor) | **Voltage glitching** of the AMD-SP | Arbitrary code on the AMD-SP, SEV guarantees broken | Buhren et al., *One Glitch to Rule Them All* (CCS 2021) |
| 2022 | Intel/AMD CPUs | **Hertzbleed**: frequency scaling makes power side channels visible as timing | Remote key extraction from constant-time code | Wang et al., USENIX Security 2022 |
| 2025 | Intel SGX, AMD SEV-SNP (DDR4) | **WireTap, Battering RAM**: memory-bus interposers | Confidentiality / integrity of TEEs broken with physical access | Academic papers, Oct 2025 |
| 2025 | **Intel SGX/TDX, AMD SEV-SNP with ciphertext hiding (DDR5)** | **TEE.fail**: passive DDR5 interposer (under $1,000) + compromised kernel | Keys and attestation keys extracted from up-to-date systems | Georgia Tech, Purdue, Synkhronix (Oct 2025); AMD bulletin AMD-SB-3040 |
| 2026 | Intel TDX, Scalable SGX, AMD SEV-SNP | **DDRop**: *active* DDR5 interposer drops selected writes | Confidential VMs' integrity broken deterministically in under two minutes | KU Leuven, ETH Zurich, Durham et al., to appear at CCS 2026; open-source interposer |

## Consoles, phones and embedded devices

| Year | Target | Technique | What happened | Source |
|---|---|---|---|---|
| 2011 | Xbox 360 | **Reset glitch**: short reset pulse during a hash compare | Unsigned code booted | Hacker community (GliGli et al.) |
| 2018 | NVIDIA Tegra X1 (Nintendo Switch) | **Fusée Gelée**: boot-ROM USB recovery buffer overflow | Unpatchable code execution before secure boot | Temkin (ReSwitched), 2018 |
| 2018 | Qualcomm phones | **EDL programmers** abused | Memory read/write, bootloader unlock | Aleph Security, *Exploiting Qualcomm EDL Programmers* (2018) |
| 2019 | Apple A5–A11 | **checkm8**: boot-ROM use-after-free in USB DFU | Unpatchable jailbreak foundation | axi0mX (2019) |
| 2019–2020 | Espressif ESP32 | Voltage and EM fault injection | Secure boot and flash encryption bypassed | LimitedResults (2019); Raelize (2020) |
| 2020 | Nordic nRF52 | **Voltage glitch** of APPROTECT | Debug re-enabled, firmware read (used later on Apple AirTag, 2021) | LimitedResults (2020); stacksmashing (2021) |
| 2020 | Hardware crypto wallets (e.g. Trezor) | Voltage glitching of STM32 read-out protection | Seed recovered | Kraken Security Labs (2020) |
| 2022 | Starlink user terminal | **Voltage fault injection** with a custom modchip | Root on the terminal's SoC | Wouters (KU Leuven), Black Hat USA 2022 |
| 2023–2024 | Intel / Apple CPUs | **Downfall** (gather instructions), **GoFetch** (data-memory prefetcher) | Cross-process data and key leakage | Moghimi 2023; Chen et al. 2024 |

## Foundations (the papers that started it)

| Year | Paper | Why it matters |
|---|---|---|
| 1996 | Kocher, *Timing Attacks on Implementations of Diffie-Hellman, RSA, DSS* | First timing side channel |
| 1997 | Boneh, DeMillo, Lipton, *On the Importance of Checking Cryptographic Protocols for Faults* | One fault in RSA-CRT reveals the key |
| 1999 | Kocher, Jaffe, Jun, *Differential Power Analysis* | Power analysis becomes the standard attack on smart cards |
| 2008 | Halderman et al., *Lest We Remember: Cold Boot Attacks on Encryption Keys* | DRAM keeps data after power-off |
| 2014 | Kim et al., *Flipping Bits in Memory Without Accessing Them* | Rowhammer |
| 2018 | Kocher et al. (Spectre); Lipp et al. (Meltdown) | Transient execution attacks |

## Patterns across all these cases

| Pattern | Seen in | Lesson |
|---|---|---|
| **One comparison guards everything** | Xbox 360, Tesla/AMD-SP, Tegra X2, RH850 ID code, nRF52 | Glitch-harden security decisions (redundant checks, sensors, random delays) |
| **Unpatchable root** | Boot ROM bugs (Fusée Gelée, checkm8), ROM-level glitches | Keep ROM tiny, review it formally, add hardware glitch detectors |
| **"Physical access is out of scope" assumption** | TEE.fail (AMD says physical attacks are out of scope for SEV-SNP), WireTap, DDRop | Decide early: is physical attack in your threat model? For cars it usually is |
| **Software reaching hardware limits** | CLKSCREW, Plundervolt, Rowhammer, Hertzbleed | Lock power/clock controls; ECC; constant-time code |
| **Weak or legacy crypto in hardware** | DST40 key fobs | Standard algorithms, long keys, updatable crypto |

## References (selection)

- Werling et al., Black Hat USA 2023 slides: https://i.blackhat.com/BH-US-23/Presentations/US-23-Werling-Jailbreaking-Teslas.pdf
- Bittner et al., Tegra X2 voltage glitching: https://arxiv.org/abs/2108.06131
- Pozzobon et al., escar Europe 2023: https://hss-opus.ub.ruhr-uni-bochum.de/opus4/frontdoor/deliver/index/docId/10381/file/2_escar_Europe_2023_paper_9378.pdf
- Quarkslab, RH850 debug password bypass: https://blog.quarkslab.com/bypassing-debug-password-protection-on-the-rh850-family-using-fault-injection.html
- Van den Herrewegen, PhD thesis (Birmingham, 2021): https://etheses.bham.ac.uk//id/eprint/11516/1/VandenHerrewegen2021PhD.pdf
- O'Flynn, Low-level automotive ECU security: https://circuitcellar.com/research-design-hub/design-solutions/low-level-automotive-ecu-security/
- TEE.fail coverage: https://www.bleepingcomputer.com/news/security/teefail-attack-breaks-confidential-computing-on-intel-amd-nvidia-cpus/ · AMD bulletin: https://www.amd.com/en/resources/product-security/bulletin/amd-sb-3040.html
- DDRop coverage: https://www.theregister.com/a/5296377
- Ryan, *Hardware-Backed Heist: Extracting ECDSA Keys from Qualcomm's TrustZone* (ACM CCS 2019)
- Buhren et al., One Glitch to Rule Them All (CCS 2021): https://arxiv.org/abs/2108.04575
