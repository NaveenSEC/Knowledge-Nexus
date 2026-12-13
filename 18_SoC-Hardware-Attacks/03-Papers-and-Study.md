# 3. White papers, books, tools and a study path

[← SoC and hardware attacks](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** A reading list compiled from public sources **with the help of Claude**. Titles, authors and venues are given so you can find each paper; check the original for details.

## Foundational papers (read in this order)

| # | Paper | Year / venue | Why read it |
|---|---|---|---|
| 1 | Anderson & Kuhn, *Tamper Resistance: a Cautionary Note* | USENIX E-Commerce 1996 | Early overview of breaking "tamper-proof" chips |
| 2 | Kocher, *Timing Attacks on Implementations of Diffie-Hellman, RSA, DSS, and Other Systems* | CRYPTO 1996 | Birth of side-channel attacks |
| 3 | Boneh, DeMillo, Lipton, *On the Importance of Checking Cryptographic Protocols for Faults* | EUROCRYPT 1997 | Fault attacks on RSA-CRT |
| 4 | Biham & Shamir, *Differential Fault Analysis of Secret Key Cryptosystems* | CRYPTO 1997 | DFA on block ciphers |
| 5 | Kocher, Jaffe, Jun, *Differential Power Analysis* | CRYPTO 1999 | DPA, still the basis of power attacks |
| 6 | Brier, Clavier, Olivier, *Correlation Power Analysis with a Leakage Model* | CHES 2004 | CPA, the standard modern statistic |
| 7 | Skorobogatov, *Semi-invasive attacks: a new approach to hardware security analysis* | Cambridge TR-630, 2005 | Optical/laser fault injection, decapping |
| 8 | Bar-El et al., *The Sorcerer's Apprentice Guide to Fault Attacks* | Proc. IEEE 2006 | Survey of fault injection and countermeasures |
| 9 | Halderman et al., *Lest We Remember: Cold Boot Attacks on Encryption Keys* | USENIX Security 2008 | DRAM remanence |
| 10 | Kim et al., *Flipping Bits in Memory Without Accessing Them* | ISCA 2014 | Rowhammer |
| 11 | Tang et al., *CLKSCREW* | USENIX Security 2017 | Software-induced faults against TrustZone |
| 12 | Kocher et al., *Spectre*; Lipp et al., *Meltdown* | IEEE S&P 2019; USENIX Security 2018 | Transient execution |
| 13 | Buhren et al., *One Glitch to Rule Them All* | ACM CCS 2021 | Voltage glitching AMD's security processor |
| 14 | Bittner et al., *The Forgotten Threat of Voltage Glitching: Nvidia Tegra X2* | FDTC 2021 | Automotive-grade SoC boot security broken |
| 15 | Pozzobon et al., *Fuzzy Fault Injection Attacks Against Secure Automotive Bootloaders* | escar Europe 2023 | EM-FI on real gateway ECUs |
| 16 | Werling et al., *Jailbreaking an Electric Vehicle in 2023* | Black Hat USA 2023 | Tesla AMD infotainment |
| 17 | TEE.fail (2025) and DDRop (CCS 2026) | 2025–2026 | DDR5 interposers vs confidential computing |

## Books

| Book | Level | Covers |
|---|---|---|
| O'Flynn & van Woudenberg, *The Hardware Hacking Handbook* (No Starch, 2021) | Start here | Interfaces, side channels, fault injection, hands-on with ChipWhisperer |
| Mangard, Oswald, Popp, *Power Analysis Attacks: Revealing the Secrets of Smart Cards* (Springer, 2007) | Intermediate | DPA/CPA theory, masking, hiding |
| Ross Anderson, *Security Engineering*, 3rd ed. (Wiley, 2020; chapters free online) | Broad | Tamper resistance, hardware security in context |
| Andrew "bunnie" Huang, *Hacking the Xbox* (free) | Classic | Practical hardware reverse engineering |

## Conferences and where new attacks appear

| Venue | Focus |
|---|---|
| **CHES / TCHES** | Cryptographic hardware and embedded systems: the main venue for side channels and fault attacks |
| **COSADE**, **FDTC** | Constructive side-channel analysis; fault diagnosis and tolerance |
| **USENIX Security, IEEE S&P, ACM CCS, NDSS** | Top security conferences (microarchitectural and TEE attacks) |
| **Black Hat, DEF CON, hardwear.io, TROOPERS, OffensiveCon** | Practical hacks, automotive and IoT |
| **escar, ACM AutoSec, CSCS** | Automotive security |

## Tools

| Tool | Use |
|---|---|
| **ChipWhisperer** (NewAE, open source) | Power analysis and voltage/clock glitching on MCUs; the standard learning platform |
| **PicoEMP / ChipSHOUTER** | Low-cost / professional EM fault injection |
| **Faultier, Glasgow, Bus Pirate, logic analysers** | Glitching, protocol work, bus sniffing |
| **JTAGulator, OpenOCD, J-Link, Lauterbach** | Find and use debug ports |
| **Flash programmers** (CH341A, XGecu) | Read SPI/parallel flash chips |
| **Riscure Inspector, eShard** | Commercial side-channel/fault evaluation suites |
| **SCARED, lascar, Jlsca** | Open-source side-channel analysis libraries |

## Standards that rate hardware attack resistance

| Standard | How hardware attacks appear |
|---|---|
| **Common Criteria** (ISO/IEC 15408) + JIL *Application of Attack Potential to Smartcards* | Attack potential = elapsed time + expertise + knowledge + access + equipment; AVA_VAN.5 = high attack potential |
| **SESIP**, **PSA Certified Level 3** | IoT/MCU schemes; Level 3 includes physical and side-channel attacks |
| **FIPS 140-3** (ISO/IEC 19790) | Physical security levels 1–4; non-invasive attack mitigation |
| **ISO/SAE 21434** | Attack feasibility rating (attack potential or vector based) in the TARA |
| **EVITA** | HSM profiles full / medium / light ([comparison](../04_Hardware-Security-Module/Hardware-Deep-Dive/README.md#5a-evita-full-medium-and-light)) |

## Study path (12 weeks, evenings)

| Weeks | Topic | Practice |
|---|---|---|
| 1–2 | Interfaces: UART, JTAG/SWD, SPI flash | Find UART on an old router; dump its SPI flash |
| 3–4 | Timing and simple power analysis | ChipWhisperer tutorials: password timing, SPA |
| 5–6 | DPA/CPA on AES | Recover an AES key from a target board |
| 7–8 | Voltage and clock glitching | Glitch a password check; then a read-out protection on a spare MCU ⛔ |
| 9 | EM fault injection basics | PicoEMP on a test target |
| 10 | Microarchitectural attacks | Flush+Reload demo on your PC; read Spectre paper |
| 11 | Countermeasures | Implement masking and redundant checks; re-attack |
| 12 | Automotive case studies | Read the Tesla, Tegra X2, gateway ECU and RH850 papers; map to your designs |
