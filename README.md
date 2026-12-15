# Knowledge Nexus

**Website:** https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/ (searchable, organised by topic)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

My knowledge base for security engineering and research: notes, diagrams, and hands-on projects, organised by topic.

> 📋 **Short on time?** Read the one-page **[Summary](SUMMARY.md)**: a brief of every folder, key messages and a learning path.
Every folder has its own README that explains what is inside and how to run it.

## Home lab

![Embedded security home lab](01_Home-Lab/Home_Lab_Setup.png)

Two Raspberry Pi 4 Model B boards (QNX, and hardened Linux + CAN/UDS tester), OP-TEE in QEMU, an STM32 B-U585I-IOT02A Discovery "ECU" (Cortex-M33 + TrustZone), and the Dragon Q6A (QCS6490), connected by an isolated lab network and a CAN bus, all in one 10-inch rack. Step-by-step guides: **[Home-Lab](01_Home-Lab/)** ([rack page](01_Home-Lab/Rack.md), [every cable and pin](01_Home-Lab/Connections.md)).

## Contents

| Area | Topic | Topics inside | Status |
|---|---|---|---|
| [Home Lab](01_Home-Lab/) | [Home Lab](01_Home-Lab/) | • Home setup picture + 10-inch rack plan<br>• Lab setup: network, serial, SSH<br>• 2× Pi 4: QNX 8.0, Linux hardening; OP-TEE in QEMU<br>• CAN bus + UDS ECU simulator (0x10/0x22/0x27)<br>• Dragon Q6A: Linux, Android, NPU · STM32 Discovery | Guides |
| [Development Boards](02_Development-Boards/) | [Dragon Q6A (QCS6490)](02_Development-Boards/Dragon-Q6A-QCS6490/) | • Specifications<br>• Edge AI and security practice<br>• [Comparison with SA8775P, SA8255P and other Qualcomm chips](02_Development-Boards/Dragon-Q6A-QCS6490/Comparison.md)<br>• [Secure Boot flow](02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md)<br>• [APDP debug policy flow](02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md)<br>• [Security feature verification checklist + script](02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md) | Overview + comparison + security flows |
| [Security Architecture](03_Security-Architecture/) | [Security Concepts](03_Security-Architecture/Security-Concepts/) | • [Secure Boot](03_Security-Architecture/Security-Concepts/Secure-Boot.md)<br>• [Secure JTAG](03_Security-Architecture/Security-Concepts/Secure-JTAG.md)<br>• [Root of Trust and Fuses](03_Security-Architecture/Security-Concepts/Root-of-Trust.md)<br>• [Regulations mapping](03_Security-Architecture/Security-Concepts/Regulations-Mapping.md)<br>• Qualcomm chip comparison | Concept pages + flow diagrams |
|  | [Secure Flashing](03_Security-Architecture/Secure-Flashing/README.md) | • UDS reprogramming sequence, FBL design rules<br>• [Anti-rollback storage](03_Security-Architecture/Secure-Flashing/Anti-Rollback-Storage.md)<br>• [OEM / Tier-1 learnings](03_Security-Architecture/Secure-Flashing/OEM-Tier1-Learnings.md) | 3 pages + diagrams |
|  | [Diagnostic Sessions](03_Security-Architecture/Diagnostic-Sessions/) | • ISO 14229 family, UDS client–server<br>• Sessions (0x10)<br>• 0x27 Security Access variants<br>• Why 0x29 replaced 0x27<br>• 0x29 variants: APCE uni/bi, ACR uni/bi<br>• ACR ECDSA P-256 sequence | Notes + 12 diagrams |
|  | [HSM Concept](03_Security-Architecture/HSM-Concept/) | • Host vs HSM core<br>• Key store, crypto engines, TRNG<br>• Security services<br>• SHE vs HSM, EVITA | Overview |
|  | [RH850 Secure Boot](03_Security-Architecture/RH850-Secure-Boot/) | • HSM-first boot flow<br>• Bootloader and application checks<br>• Failure handling, reference updates | Overview |
|  | [Qualcomm SA8255 Secure Boot](03_Security-Architecture/Qualcomm-SA8255-Secure-Boot/) | • Fused root of trust<br>• PBL → XBL → QTEE → OS<br>• Signed images, anti-rollback | Overview |
|  | [Qualcomm SA8255 Secure JTAG](03_Security-Architecture/Qualcomm-SA8255-Secure-JTAG/) | • Debug lifecycle<br>• Signed debug policy<br>• Debug domains, key protection | Overview |
|  | [Qualcomm SA8155P secure boot](03_Security-Architecture/Qualcomm-SA8155P-Secure-Boot/) | • Reset · PBL in mask ROM<br>• PBL verifies XBL<br>• XBL verifies the secure world and firmware | Overview + diagram |
|  | [Qualcomm SA8295P secure boot](03_Security-Architecture/Qualcomm-SA8295P-Secure-Boot/) | • Reset · PBL in mask ROM<br>• PBL verifies XBL<br>• XBL verifies QTEE, hypervisor and subsystem firmware | Overview + diagram |
|  | [Qualcomm SA8775P secure boot](03_Security-Architecture/Qualcomm-SA8775P-Secure-Boot/) | • Reset · PBL in mask ROM<br>• PBL verifies XBL and firmware<br>• XBL verifies TZ / hypervisor / UEFI | Overview + diagram |
|  | [Qualcomm QCS6490 secure boot (Dragon Q6A)](03_Security-Architecture/Qualcomm-QCS6490-Secure-Boot/) | • Generate keys and sign images<br>• Generate the fuse blower image<br>• Flash signed images, then blow fuses ⛔ | Overview + diagram |
|  | [Renesas R-Car Gen3 secure boot](03_Security-Architecture/Renesas-R-Car-Gen3-Secure-Boot/) | • Reset · boot ROM<br>• Boot ROM verifies the first loader<br>• BL2 verifies BL31, BL32 and BL33 | Overview + diagram |
|  | [Renesas R-Car Gen4 secure boot (S4, V4H, V4M)](03_Security-Architecture/Renesas-R-Car-Gen4-Secure-Boot/) | • Reset · ICUMX boots first<br>• ICUMX verifies the loaders<br>• Real-time cores start | Overview + diagram |
|  | [Infineon AURIX TC3xx secure boot (TriCore + HSM)](03_Security-Architecture/Infineon-AURIX-TC3xx-Secure-Boot/) | • Reset · start-up software (SSW)<br>• HSM boots from protected flash<br>• HSM verifies the TriCore bootloader | Overview + diagram |
|  | [Infineon AURIX TC4x secure boot (CSRM + CSS)](03_Security-Architecture/Infineon-AURIX-TC4x-Secure-Boot/) | • Reset · start-up software<br>• CSRM boots (root of trust)<br>• CSRM verifies the active software bank | Overview + diagram |
|  | [NXP S32G secure boot (HSE)](03_Security-Architecture/NXP-S32G-Secure-Boot/) | • Reset · BootROM on the HSE M7<br>• BOOT_SEQ = 1 → start HSE firmware<br>• HSE verifies SMRs linked in the CR table | Overview + diagram |
|  | [NXP S32K3 secure boot (HSE_B)](03_Security-Architecture/NXP-S32K3-Secure-Boot/) | • Reset · SBAF on HSE_B<br>• Choose the mode<br>• Verify the application | Overview + diagram |
|  | [NXP i.MX 8 / i.MX 9 secure boot (HAB and AHAB)](03_Security-Architecture/NXP-iMX8-iMX9-Secure-Boot/) | • Reset · Boot ROM<br>• Verify the first image<br>• SPL / U-Boot verifies next stages | Overview + diagram |
|  | [TI Jacinto 7 (TDA4) secure boot](03_Security-Architecture/TI-Jacinto7-TDA4-Secure-Boot/) | • Provision keys (factory)<br>• Reset · ROM verifies SBL and TIFS<br>• SBL verifies the next images | Overview + diagram |
|  | [NVIDIA Orin secure boot](03_Security-Architecture/NVIDIA-Orin-Secure-Boot/) | • Prepare keys and fuses<br>• Reset · BootROM verifies BCT and MB1<br>• MB1 → MB2 verify the next stages | Overview + diagram |
|  | [Secure boot across chips](03_Security-Architecture/README.md#secure-boot-across-chips) | • Root of trust, first verifier, method and debug lock for all 13 chips | Comparison table |
| [Hardware Security Module](04_Hardware-Security-Module/) | [SHE](04_Hardware-Security-Module/SHE/) | • Key update protocol M1–M5<br>• [Protocol walkthrough](04_Hardware-Security-Module/SHE/docs/PROTOCOL.md)<br>• Python + C99, emulator, tests | Project |
|  | [TEE](04_Hardware-Security-Module/TEE/) | • TrustZone, SGX, SEV<br>• GlobalPlatform APIs, trusted apps, attestation | Notes + diagram |
|  | [OP-TEE](04_Hardware-Security-Module/OP-TEE/) | • Architecture, TF-A boot<br>• QEMU build, hello-world TA | Notes + diagram |
|  | [QTEE](04_Hardware-Security-Module/QTEE/) | • Snapdragon boot chain<br>• Trusted apps, comparison with OP-TEE | Notes + diagram |
|  | [HSM](04_Hardware-Security-Module/HSM/) | • Automotive and data-centre HSMs<br>• Key lifecycle, FIPS 140-3 | Notes + diagram |
|  | [Hardware Deep Dive](04_Hardware-Security-Module/Hardware-Deep-Dive/) | • HSM / TEE / secure element at silicon level<br>• [RH850 ICU-S vs ICU-M](04_Hardware-Security-Module/Hardware-Deep-Dive/RH850-ICU-Hardware.md)<br>• [Qualcomm TrustZone + QTEE: SA8155P, SA8255P, SA8775P Ride Flex](04_Hardware-Security-Module/Hardware-Deep-Dive/Qualcomm-QTEE-Hardware.md)<br>• Common summary + how each differs | Deep dive + diagrams |
| [Operating System](05_Operating-System/) | [QNX](05_Operating-System/QNX/) | • Microkernel, message passing<br>• [Build a QNX image for Raspberry Pi 4](05_Operating-System/QNX/Build-QNX-Image-Raspberry-Pi-4.md)<br>• [QNX boot sequence in 20 steps + how to verify](05_Operating-System/QNX/QNX-Boot-Sequence.md)<br>• [QNX commands (90) + security audit](05_Operating-System/QNX/QNX-Commands.md)<br>• [QNX in 2026: latest status (PDF)](05_Operating-System/QNX/QNX-Latest-2026.pdf)<br>• [QNX source: open vs closed](05_Operating-System/QNX/QNX-Source-Availability.md) · [learn internals step by step](05_Operating-System/QNX/Learn-QNX-Internals.md)<br>• [Split the IFS, measure boot time](05_Operating-System/QNX/IFS-Split-Boot-Time-Lab.md)<br>• secpol, hypervisor | Notes + diagram |
|  | [Linux](05_Operating-System/Linux/) | • [Build Linux for Raspberry Pi 4 + boot time](05_Operating-System/Linux/Build-Linux-Image-Raspberry-Pi-4.md)<br>• [Ways to build Linux: Yocto, Buildroot, Debian builders, immutable OS](05_Operating-System/Linux/Ways-to-Build-Linux.md)<br>• [How the Linux kernel works + boot code flow + minimal kernel](05_Operating-System/Linux/Linux-Kernel-Architecture.md)<br>• [Linux kernel QEMU lab (build, boot, module, GDB)](05_Operating-System/Linux/Linux-Kernel-QEMU-Lab.md)<br>• Permissions, SELinux/AppArmor<br>• Namespaces, seccomp, dm-verity, IMA | Notes + diagram |
|  | [Android](05_Operating-System/Android/) | • [Build AOSP for Raspberry Pi 4 + boot stages](05_Operating-System/Android/Build-Android-Image-Raspberry-Pi-4.md)<br>• App sandbox, SELinux, AVB<br>• Keystore/KeyMint, Android Automotive | Notes + diagram |
|  | [AUTOSAR](05_Operating-System/AUTOSAR/) | • [AUTOSAR on Raspberry Pi 4: boot flow + lab](05_Operating-System/AUTOSAR/AUTOSAR-on-Raspberry-Pi-4.md)<br>• Classic vs Adaptive<br>• Crypto stack, SecOC, KeyM, IdsM | Notes + diagram |
| [Cryptography](06_Cryptography/) | [Cryptography guide](06_Cryptography/) | • Symmetric: [block ciphers](06_Cryptography/docs/01-symmetric/block-ciphers.md), [modes](06_Cryptography/docs/01-symmetric/modes-of-operation.md), [stream ciphers](06_Cryptography/docs/01-symmetric/stream-ciphers.md)<br>• Asymmetric: [RSA](06_Cryptography/docs/02-asymmetric/rsa.md), [Diffie-Hellman](06_Cryptography/docs/02-asymmetric/diffie-hellman.md), [ECC](06_Cryptography/docs/02-asymmetric/ecc.md), [ElGamal & DSA](06_Cryptography/docs/02-asymmetric/elgamal-and-dsa.md)<br>• Post-quantum: [overview](06_Cryptography/docs/03-post-quantum/overview.md), [ML-KEM](06_Cryptography/docs/03-post-quantum/ml-kem.md), [signatures](06_Cryptography/docs/03-post-quantum/pq-signatures.md), [hybrid](06_Cryptography/docs/03-post-quantum/hybrid.md)<br>• [Hashes, MACs, KDFs](06_Cryptography/docs/04-supporting-primitives.md), [TLS](06_Cryptography/docs/05-tls.md), [comparisons](06_Cryptography/docs/06-comparisons.md)<br>• [Embedded & automotive crypto](06_Cryptography/docs/07-embedded-automotive.md)<br>• [Flow diagrams for every concept](06_Cryptography/docs/08-flow-diagrams.md) (GCM, CMAC, ECDSA, ML-KEM, SecOC, SHE …) with *how it differs* hints<br>• [Python labs](06_Cryptography/labs/): 10 labs incl. padding oracle, nonce reuse, length extension, ML-KEM<br>• [C programs](06_Cryptography/C-Programs/) (Visual Studio, one file per API category)<br>• [C++ programs](06_Cryptography/CPP-Programs/) (Visual Studio, RAII wrappers) | Guide + labs + C/C++ |
| [Core Concepts](07_Core-Concepts/) | [TCP_IP](07_Core-Concepts/TCP_IP/) | • OSI vs TCP/IP, IP, TCP/UDP<br>• DoIP, SOME/IP, network attacks | Notes + diagram |
| [ProgramC](08_ProgramC/) | [ProgramC](08_ProgramC/) | • 26 topics: basics, types, operators, control flow, functions, arrays, pointers, strings<br>• Structs/unions, dynamic memory, scope/linkage, preprocessor, file I/O<br>• Linked list, stack/queue, sorting/searching, bit manipulation<br>• Error handling, secure coding (CWE/CERT), embedded C, C11/C17<br>• Standards: C89, C99, C11, C17, C23 (each buildable alone)<br>• Visual Studio solution + CMake; 145 self-checks | Course |
| [ProgramC++](09_ProgramC++/) | [ProgramC++](09_ProgramC++/) | • 26 topics: basics, lambdas, classes, rule of 0/3/5, operators, polymorphism, templates/concepts<br>• STL containers, algorithms/ranges, strings/std::format, smart pointers/RAII, exceptions<br>• Move semantics, optional/variant, concurrency, filesystem, casts/constexpr, design patterns<br>• chrono/random, C++20, embedded and secure C++<br>• Standards: C++11, 14, 17, 20, 23 (each buildable alone)<br>• Visual Studio solution + CMake; 145 self-checks | Course |
| [Coding Rules](10_Coding-Rules/) | [MISRA and CERT](10_Coding-Rules/) | • [MISRA C:2012/2023](10_Coding-Rules/MISRA-C.md): rule groups, deviations<br>• [CERT C](10_Coding-Rules/CERT-C.md): top security rules with fixes<br>• [C++ rules](10_Coding-Rules/CPP-Rules.md): MISRA C++:2023, AUTOSAR C++14, CERT C++<br>• [Secure coding guidelines](10_Coding-Rules/Secure-Coding-Guidelines.md): crypto, secrets, firmware rules + review checklist<br>• [MISRA vs CERT vs secure coding](10_Coding-Rules/MISRA-vs-CERT-vs-Secure-Coding.md): how they differ<br>• [Tools](10_Coding-Rules/Tools.md): cppcheck MISRA add-on, clang-tidy CERT, VS Code Analysis<br>• Compliant vs non-compliant code + real tool output | Guide + code |
| [AI Agents](11_AI-Agents/) | [AI Agents From Zero](11_AI-Agents/AI-Agents-From-Zero/) | • [00 Python basics](11_AI-Agents/AI-Agents-From-Zero/00_python_basics/)<br>• [01 LLM basics](11_AI-Agents/AI-Agents-From-Zero/01_llm_basics/)<br>• [02 Fine-tuning](11_AI-Agents/AI-Agents-From-Zero/02_fine_tuning/)<br>• [03 First agent](11_AI-Agents/AI-Agents-From-Zero/03_first_agent/)<br>• [04 Agent memory](11_AI-Agents/AI-Agents-From-Zero/04_agent_memory/)<br>• [05 One attack](11_AI-Agents/AI-Agents-From-Zero/05_one_attack/)<br>• [06 Many attacks](11_AI-Agents/AI-Agents-From-Zero/06_many_attacks/)<br>• [07 Multi-agent system](11_AI-Agents/AI-Agents-From-Zero/07_multi_agent/)<br>• Slides (docs/) | Course |
|  | [LLM Engineering Path](11_AI-Agents/LLM-Engineering-Path/) | • How LLMs work: tokenization, embeddings, transformer, self-attention<br>• Training: pretraining, instruction tuning, fine-tuning, LoRA, QLoRA<br>• Serving: quantization, inference optimization, vLLM<br>• Apps: RAG, function calling, MCP, agentic workflows<br>• Shipping: evaluation, guardrails, production deployment | 19-step path |
|  | [Simple MAS](11_AI-Agents/Simple%20MAS) | • Planner, Researcher, Writer, Reviewer<br>• A: demo mode · B: Claude API · C: local model | Project |
|  | [Tiny LLM Agent](11_AI-Agents/Tiny_LLM_Agent/) | • TinyGPT in numpy, layer by layer<br>• CAN-bus attack detection agent | Project |
|  | [Backprop Detection MAS](11_AI-Agents/Backprop_Detection_MAS/) | • 20 backprop-trained detector agents<br>• Coordinator voting on CAN-bus attacks | Project |
|  | [MAS Consensus Attack Lab](11_AI-Agents/MAS-Consensus-Attack-Lab/) | • Single agent → consensus<br>• Byzantine attacks<br>• W-MSR defense, experiments | Project |
|  | [Reading list](11_AI-Agents/Basics.md) | • Transformer and GPT explainers<br>• Key papers | Notes |
| [Cyberattacks](12_Cyberattacks/) | [Cyberattacks](12_Cyberattacks/) | • Attack types<br>• Automotive and AI attacks<br>• MITRE ATT&CK, TARA | Notes + diagram |
| [Ethical Hacking Lab](13_Ethical-Hacking-Lab/) | [Ethical Hacking Lab](13_Ethical-Hacking-Lab/) | • Methodology and legal boundaries<br>• [Exploitation](13_Ethical-Hacking-Lab/EXPLOITATION.md)<br>• [IoT security research guide](13_Ethical-Hacking-Lab/IoT_Security_Research_Guide.md) | Guide |
| [New Trends](14_New-Trends/) | [New Trends](14_New-Trends/) | • Post-quantum migration, AI agent security<br>• Confidential computing, SBOMs, UN R155/R156<br>• [Case study: Danfoss refrigeration controller attacks (Oct 2026)](14_New-Trends/Danfoss-Refrigeration-Controller-Attack-2026.md) | Notes + diagram |
| [Arm Profiles](15_Arm-Profiles/) | [Arm Profiles](15_Arm-Profiles/) | • [A, R, M profiles: how they work, use cases, suppliers](15_Arm-Profiles/README.md)<br>• [Core internals + what to check on Pi 4, QCS6490, STM32 IoT Discovery](15_Arm-Profiles/Arm-Core-Internals.md) | Notes + diagrams |
| [NIST Cybersecurity](16_NIST-Cybersecurity/) | [NIST publications](16_NIST-Cybersecurity/) | • 63 NIST FIPS / SP / IR documents with status (Dec 2026) and key takeaways<br>• PQC (FIPS 203–207, IR 8547), crypto modes, RNG (SP 800-90A/B/C), firmware, IoT, CSF 2.0, AI | Table + map |
| [Automotive IVI Unit](17_Automotive-IVI-Unit/) | [Infotainment + Cluster + ADAS in one box](17_Automotive-IVI-Unit/) | • [Architecture](17_Automotive-IVI-Unit/01-Architecture.md): QNX Hypervisor host, Android Automotive guest, AUTOSAR on the safety MCU<br>• [OTA](17_Automotive-IVI-Unit/02-OTA.md): Uptane, A/B, UDS flashing, R156 / AIS-190<br>• [Security](17_Automotive-IVI-Unit/03-Security.md): TARA, isolation, secure boot, SecOC, IDS<br>• [ECU placement](17_Automotive-IVI-Unit/04-Vehicle-ECU-Placement.md): distributed → domain → zonal<br>• [5 OEMs](17_Automotive-IVI-Unit/05-OEM-Comparison.md): Mercedes, BYD, Toyota, Tesla, Mahindra<br>• [Best practices](17_Automotive-IVI-Unit/06-Best-Practices.md) | Guide + diagrams |
| [SoC Hardware Attacks](18_SoC-Hardware-Attacks/) | [Hardware attacks](18_SoC-Hardware-Attacks/) | • [Attack types](18_SoC-Hardware-Attacks/01-Attack-Types.md): debug ports, buses, side channels, fault injection, microarchitectural, invasive, supply chain, boot ROM, radio<br>• [Real-world attacks 1996–2026](18_SoC-Hardware-Attacks/02-Real-World-Attacks.md): Tesla, VW/BMW gateways, RH850, Tegra, TEE.fail, DDRop<br>• [Papers, books, tools, study path](18_SoC-Hardware-Attacks/03-Papers-and-Study.md)<br>• [Countermeasures + safe lab](18_SoC-Hardware-Attacks/04-Countermeasures-and-Lab.md) | Guide + diagrams |
| [Standards](19_Standards/) | [Standards map](19_Standards/README.md) | • ISO/SAE 21434, ISO 24089, ISO 26262, SOTIF, AUTOSAR, UDS<br>• IEC 62443, EN 303 645, EN 18031, EN 40000 (CRA)<br>• Common Criteria, SESIP, FIPS 140-3, ISO/IEC 29147/30111 | Guide + map |
| [Regulatory](20_Regulatory/) | [Regulations overview](20_Regulatory/README.md) | • UN R155/R156, CRA, RED, NIS2, AI Act, PLD, UK PSTI, China GB 44495/44496, India AIS-189/190<br>• [CRA](20_Regulatory/CRA/README.md): [what to implement](20_Regulatory/CRA/01-Implementation.md), [FAQ (Commission, ENISA, chip vendors, automotive)](20_Regulatory/CRA/02-FAQ.md)<br>• [RED delegated act (EN 18031)](20_Regulatory/RED-DA/README.md): flow + essential requirements | Guide + checklists |
| [AUTOSAR Stack](21_AUTOSAR-Stack/) | [Overview](21_AUTOSAR-Stack/README.md) | • [All BSW modules](21_AUTOSAR-Stack/01-Module-List.md), system, communication, memory, MCAL pages<br>• [HSM integration: SecOC, secure boot, 0x27/0x29, secure JTAG, IdsM](21_AUTOSAR-Stack/06-HSM-Integration.md)<br>• [Release evolution R21-11 → R25-11](21_AUTOSAR-Stack/07-Release-Evolution.md)<br>• [Run on Raspberry Pi / Dragon Q6A: SecOC over CAN](21_AUTOSAR-Stack/08-Run-on-Raspberry-Pi-and-Dragon.md)<br>• [Buildable C examples (VS 2026, CMake, make)](21_AUTOSAR-Stack/hsm-integration-examples/README.md) | 9 pages + code |

## Build all C/C++ projects

| Way | Opens | Use when |
|---|---|---|
| **`Knowledge-Nexus.sln`** (repo root) | All 7 projects in folders *Learning* (ProgramC, ProgramCpp), *Coding Rules* (CodingRulesC, CodingRulesCpp), *Cryptography* (CryptoC, CryptoCpp) and *AUTOSAR* (AutosarHsmExamples) | Day-to-day work in Visual Studio. Right-click a project → **Set as Startup Project**, then Ctrl+F5 |
| Per-folder `.sln` (`08_ProgramC/ProgramC.sln`, `09_ProgramC++/ProgramCpp.sln`, `10_Coding-Rules/examples-c/CodingRulesC.sln`, `10_Coding-Rules/examples-cpp/CodingRulesCpp.sln`, `06_Cryptography/C-Programs/CryptoC.sln`, `06_Cryptography/CPP-Programs/CryptoCpp.sln`) | One project | Sharing or studying a single course |
| **`CMakeLists.txt`** (repo root) | Same projects via CMake | VS "Open Folder", VS Code, **Raspberry Pi / Linux** (`cmake -S . -B build && cmake --build build && ctest --test-dir build`) |

**Toolchain:** all projects target **Visual Studio 2026** (version 18.x, tested target 18.13) with platform toolset **v145** (MSVC Build Tools 14.5x), Windows SDK 10.0 (latest installed). To check everything builds, run **`build_all_vs2026.bat`** from the repo root: it finds VS 2026 with `vswhere`, then rebuilds `Knowledge-Nexus.sln` for Debug/Release × x86/x64 and prints OK/FAIL per configuration. On an older Visual Studio, accept the *Retarget projects* prompt or install the v145 toolset.

Each project writes its output to its own `bin\<Platform>\<Configuration>\` folder, so every solution builds the same files.

## Folder layout

```
Knowledge-Nexus/
├── 01_Home-Lab/                    rack, wiring, 7 step-by-step labs, CAN/UDS scripts
├── 02_Development-Boards/
│   └── Dragon-Q6A-QCS6490/
│       └── Secure-Boot-and-APDP/
├── 03_Security-Architecture/
│   ├── Security-Concepts/
│   ├── Diagnostic-Sessions/
│   ├── HSM-Concept/
│   ├── RH850-Secure-Boot/
│   ├── Qualcomm-SA8255-Secure-Boot/
│   └── Qualcomm-SA8255-Secure-JTAG/
├── 04_Hardware-Security-Module/
│   ├── SHE/
│   ├── TEE/
│   ├── OP-TEE/
│   ├── QTEE/
│   └── HSM/
├── 05_Operating-System/
│   ├── QNX/
│   ├── Linux/
│   ├── Android/
│   └── AUTOSAR/
├── 06_Cryptography/
│   ├── docs/
│   ├── labs/
│   ├── C-Programs/
│   └── CPP-Programs/
├── 07_Core-Concepts/
│   └── TCP_IP/
├── 08_ProgramC/
├── 09_ProgramC++/
├── 10_Coding-Rules/
├── 11_AI-Agents/
│   ├── AI-Agents-From-Zero/
│   ├── LLM-Engineering-Path/
│   ├── Simple MAS/
│   ├── Tiny_LLM_Agent/
│   ├── Backprop_Detection_MAS/
│   └── MAS-Consensus-Attack-Lab/
├── 12_Cyberattacks/
├── 13_Ethical-Hacking-Lab/
├── 14_New-Trends/
├── 15_Arm-Profiles/
├── 16_NIST-Cybersecurity/
├── 17_Automotive-IVI-Unit/
├── 18_SoC-Hardware-Attacks/
├── 19_Standards/
├── 20_Regulatory/
│   ├── CRA/
│   └── RED-DA/
├── 21_AUTOSAR-Stack/
│   └── hsm-integration-examples/
└── 99_website/           ← builds the MkDocs website (prepare.py + site-only pages)
```

## Finding things

- On the [website](https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/), use the search box at the top (press `/`).
- On GitHub, press `/` (or use the search box) and choose **In this repository** to search all notes and code.
- Each area's README lists everything in it with a one-line description.

## Git and VS Code

[Development-Hints.md](Development-Hints.md) lists the everyday commands: clone, pull, commit, push, tokens and SSH.

## Adding a new topic

1. Create a folder inside the right area, e.g. `05_Operating-System/RTOS-Comparison/`.
2. Add a `README.md` that says what the topic is and what the folder contains.
3. Add a row to the table above and to the area's README.
4. Add the page to the `nav:` list in `mkdocs.yml` so it appears in the website menu.
5. `git add .`, `git commit -m "Add <topic>"`, `git push`.

## Continuous integration

[.github/workflows/she-ci.yml](.github/workflows/she-ci.yml) runs the SHE tests (Python and C) whenever `04_Hardware-Security-Module/SHE` changes.

## Disclaimer

Attack material here is for learning and authorised testing on systems you own or have permission to test.
