# Knowledge Nexus: summary

> [!WARNING]
> **Heads-up: how this content was made.** The information in this repository is gathered from **publicly available documents** and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date: check the linked sources in each page before relying on it, especially for steps marked ⛔ and for security decisions.

A one-page brief of everything in this repository: what each folder is for, the most important pages, and where to start. Full details are in the [main README](https://github.com/Naveenkumar-Balasubramanian/Knowledge-Nexus#readme) and on the [website](https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/).

## In one paragraph

Knowledge Nexus is a learning and research base for **embedded and automotive security**, with a PhD thread on **multi-agent-system (MAS) security**. It goes from the hardware up (home-lab boards, Arm cores, secure boot on 15 chip families, HSMs) through operating systems (QNX, Linux, Android, AUTOSAR) and cryptography, to secure coding, attacks, standards and AI agents. Most topics have diagrams, and many have code you can build in **Visual Studio 2026** or with CMake, or Python labs you can run.

## Folder briefs

| # | Folder | Brief | Start here |
|---|---|---|---|
| 01 | [Home Lab](01_Home-Lab/README.md) | 2× Raspberry Pi 4 (QNX; hardened Linux + CAN/UDS tester), STM32 B-U585I-IOT02A (Cortex-M33 + TrustZone), Dragon Q6A, isolated network and CAN bus in one rack | [Lab setup](01_Home-Lab/01-Lab-Setup.md) · [Connections](01_Home-Lab/Connections.md) |
| 02 | [Development Boards](02_Development-Boards/README.md) | Radxa Dragon Q6A (QCS6490): edge AI, public Qualcomm secure boot and debug policy | [Secure Boot and APDP](02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/README.md) |
| 03 | [Security Architecture](03_Security-Architecture/README.md) | Secure boot, secure JTAG, root of trust **with flow diagrams**; **secure flashing + anti-rollback storage (OTP, RPMB, HSM NVM)**; regulation mapping (21434, R155/R156, GB 44495/44496); UDS 0x27/0x29; HSM concept; **one secure-boot folder per chip** (Qualcomm, Renesas, Infineon AURIX, NXP, TI, NVIDIA) | [Secure boot across chips](03_Security-Architecture/README.md#secure-boot-across-chips) |
| 04 | [Hardware Security Module](04_Hardware-Security-Module/README.md) | SHE (M1–M5 key update in Python and C), TEE, OP-TEE, QTEE, HSMs; **hardware deep dive** comparing RH850 ICU-S/ICU-M with Qualcomm TrustZone/QTEE (SA8155P, SA8255P, SA8775P Ride Flex) | [SHE](04_Hardware-Security-Module/SHE/README.md) |
| 05 | [Operating System](05_Operating-System/README.md) | QNX (IFS, 20-step boot, 90 commands, internals), Linux (kernel architecture and boot code flow, QEMU kernel lab, Buildroot, Yocto and other build methods), Android, AUTOSAR; Pi 4 builds with boot-time labs | [QNX boot sequence](05_Operating-System/QNX/QNX-Boot-Sequence.md) · [Ways to build Linux](05_Operating-System/Linux/Ways-to-Build-Linux.md) |
| 06 | [Cryptography](06_Cryptography/README.md) | Symmetric, asymmetric, post-quantum, hashes/MACs/KDFs, TLS; **flow diagram for every concept**; 10 Python labs; C and C++ Visual Studio projects | [Flow diagrams](06_Cryptography/docs/08-flow-diagrams.md) |
| 07 | [Core Concepts](07_Core-Concepts/README.md) | TCP/IP and automotive Ethernet fundamentals | [TCP/IP](07_Core-Concepts/TCP_IP/README.md) |
| 08 | [ProgramC](08_ProgramC/README.md) | 26-topic C course incl. secure and embedded C; C89–C23 standards | [README](08_ProgramC/README.md) |
| 09 | [ProgramC++](09_ProgramC++/README.md) | 26-topic C++ course up to C++20 and secure C++; C++11–23 standards | [README](09_ProgramC++/README.md) |
| 10 | [Coding Rules](10_Coding-Rules/README.md) | MISRA C/C++, CERT C, tools; **secure coding guidelines**; MISRA vs CERT vs secure coding | [Secure coding guidelines](10_Coding-Rules/Secure-Coding-Guidelines.md) |
| 11 | [AI Agents](11_AI-Agents/README.md) | AI agents course, LLM engineering path, multi-agent systems, CAN-bus attack detectors, MAS consensus attack lab (PhD topic) | [README](11_AI-Agents/README.md) |
| 12 | [Cyberattacks](12_Cyberattacks/README.md) | Attack types, frameworks and scoring, vehicle attack surface and controls | [README](12_Cyberattacks/README.md) |
| 13 | [Ethical Hacking Lab](13_Ethical-Hacking-Lab/README.md) | Method for testing your own devices safely: recon, firmware, exploitation, findings log | [README](13_Ethical-Hacking-Lab/README.md) |
| 14 | [New Trends](14_New-Trends/README.md) | PQC migration, SDV, regulation, AI security; **case study: Danfoss refrigeration attacks (Oct 2026)** | [Danfoss case study](14_New-Trends/Danfoss-Refrigeration-Controller-Attack-2026.md) |
| 15 | [Arm Profiles](15_Arm-Profiles/README.md) | Arm A/R/M profiles, suppliers, core internals; what to check on Pi 4, QCS6490 and STM32 | [Arm core internals](15_Arm-Profiles/Arm-Core-Internals.md) |
| 16 | [NIST Cybersecurity](16_NIST-Cybersecurity/README.md) | 63 NIST publications with status (Dec 2026) and key takeaways: PQC, RNG (SP 800-90B), crypto modes, firmware, CSF, AI | [README](16_NIST-Cybersecurity/README.md) |
| 17 | [Automotive IVI Unit](17_Automotive-IVI-Unit/README.md) | Infotainment + cluster + ADAS in one box: QNX hypervisor with Android on top, AUTOSAR MCU, hardware blocks, OTA, security, ECU placement, five OEMs compared, best practices | [Architecture](17_Automotive-IVI-Unit/01-Architecture.md) |
| 18 | [SoC Hardware Attacks](18_SoC-Hardware-Attacks/README.md) | All hardware attack classes, 40+ real-world attacks (Tesla, gateway ECUs, RH850, TEE.fail, DDRop), white papers and study path, countermeasures | [Real-world attacks](18_SoC-Hardware-Attacks/02-Real-World-Attacks.md) |
| 19 | [Standards](19_Standards/README.md) | Map of security and safety standards (ISO/SAE 21434, ISO 24089, ISO 26262, IEC 62443, EN 40000, Common Criteria, FIPS 140-3…) with what each is for and where it is used in this repo | [README](19_Standards/README.md) |
| 20 | [Regulatory](20_Regulatory/README.md) | Which cybersecurity law applies to which product (UN R155/R156, CRA, RED, NIS2, AI Act, PLD, China, India, UK, US); **CRA** deep dive with implementation checklist and FAQ; **RED delegated act** (EN 18031) flow and essential requirements | [CRA](20_Regulatory/CRA/README.md) · [RED-DA](20_Regulatory/RED-DA/README.md) |
| 21 | [AUTOSAR Stack](21_AUTOSAR-Stack/README.md) | All 115 Classic Platform BSW modules layer by layer (services → MCAL, incl. Mcu clocks); **HSM integration**: crypto stack, SecOC + freshness manager, secure boot gating, 0x27/0x29, secure JTAG unlock path, IdsM; **release evolution R21-11 → R25-11**; buildable C examples (VS 2026 / CMake / make) and a **two-board SecOC-over-CAN lab on Raspberry Pi and Dragon Q6A** | [HSM integration](21_AUTOSAR-Stack/06-HSM-Integration.md) |
| 99 | [Website](https://github.com/Naveenkumar-Balasubramanian/Knowledge-Nexus/tree/main/99_website) | Builds the MkDocs website from the repository | [README](https://github.com/Naveenkumar-Balasubramanian/Knowledge-Nexus/blob/main/99_website/README.md) |

## Brief: secure boot across chips (folder 03)

| Vendor | Chips covered | Who verifies first |
|---|---|---|
| Qualcomm | SA8155P, SA8255 (+ secure JTAG), SA8295P, SA8775P, QCS6490 | PBL in mask ROM, root-cert hash in fuses |
| Renesas | R-Car Gen3, R-Car Gen4 (S4, V4H, V4M), RH850 | Boot ROM (Gen3), ICUMX security CPU (Gen4), ICU-M HSM (RH850) |
| Infineon | AURIX TC3xx, TC4x (TriCore) | HSM (TC3xx), CSRM (TC4x) |
| NXP | S32G, S32K3, i.MX 8 / 9 | HSE core (S32), boot ROM with SRK hash (i.MX) |
| TI | Jacinto 7 (TDA4) | ROM + TIFS, keys from the keywriter |
| NVIDIA | Orin | BootROM with PKC hash and SBK in fuses |

**Common idea:** an immutable first step + a key that can't be changed + each stage verifies the next.

## Key messages across the repository

1. **Root of trust first:** secure boot, unique keys in hardware (HSM, TEE, fuses), debug locked in production.
2. **Isolate what you can't trust:** Android in the car, apps, external interfaces; vehicle control stays behind an allow-list and a safety MCU.
3. **Authenticate every message that matters:** SecOC (CMAC + freshness) on CAN and SPI, MACsec on Ethernet, TLS to the cloud.
4. **Write secure code:** MISRA + CERT + crypto rules, no `strcpy`, fuzz parsers, least privilege.
5. **Update safely:** signed OTA, A/B, anti-rollback, under UN R155/R156 (India AIS-189/190, China GB 44495/44496).
6. **Plan for post-quantum:** NIST IR 8547 deprecates today's public-key algorithms after 2030; cars live longer.
7. **Never expose management interfaces to the internet:** the Danfoss case shows what happens.

## Suggested learning path

| Step | Do | Folders |
|---|---|---|
| 1 | Build the home lab and boot QNX / Linux on the Pi 4 | 01, 05 |
| 2 | Learn the crypto with the flow diagrams and labs | 06 |
| 3 | Understand secure boot, HSM and UDS security, then compare chips | 03, 04, 15 |
| 4 | Write and analyse C/C++ against MISRA / CERT | 08, 09, 10 |
| 5 | Put it together in a real ECU design: the IVI unit | 17 |
| 6 | Study attacks (incl. hardware attacks), test your own lab, follow new incidents and standards | 12, 13, 14, 16, 18 |
| 7 | PhD track: AI agents and multi-agent security | 11 |

## Build and run

- **Visual Studio 2026 (v145 toolset):** open `Knowledge-Nexus.sln`, or run `build_all_vs2026.bat` to build every project for Debug/Release × x86/x64.
- **CMake (Linux / Raspberry Pi):** `cmake -S . -B build && cmake --build build && ctest --test-dir build`.
- **Website:** `python 99_website/prepare.py && mkdocs serve`.
