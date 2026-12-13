# Knowledge Nexus

**Website:** https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/ (searchable, organised by topic)

My knowledge base for security engineering and research: notes, diagrams, and hands-on projects, organised by topic.
Every folder has its own README that explains what is inside and how to run it.

## Home lab

![Embedded security home lab](Home-Lab/Home_Lab_Setup.png)

Two Raspberry Pi 4 Model B boards (QNX, and hardened Linux + CAN/UDS tester), OP-TEE in QEMU, an STM32 Discovery "ECU", and the Dragon Q6A (QCS6490), connected by an isolated lab network and a CAN bus, all in one 10-inch rack. Step-by-step guides: **[Home-Lab](Home-Lab/)** ([rack page](Home-Lab/Rack.md), [every cable and pin](Home-Lab/Connections.md)).

## Contents

| Area | Topic | Topics inside | Status |
|---|---|---|---|
| [Home Lab](Home-Lab/) | [Home Lab](Home-Lab/) | • Home setup picture + 10-inch rack plan<br>• Lab setup: network, serial, SSH<br>• 2× Pi 4: QNX 8.0, Linux hardening; OP-TEE in QEMU<br>• CAN bus + UDS ECU simulator (0x10/0x22/0x27)<br>• Dragon Q6A: Linux, Android, NPU · STM32 Discovery | Guides |
| [Development Boards](Development-Boards/) | [Dragon Q6A (QCS6490)](Development-Boards/Dragon-Q6A-QCS6490/) | • Specifications<br>• Edge AI and security practice<br>• [Comparison with SA8775P, SA8255P and other Qualcomm chips](Development-Boards/Dragon-Q6A-QCS6490/Comparison.md)<br>• [Secure Boot flow](Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md)<br>• [APDP debug policy flow](Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md)<br>• [Security feature verification checklist + script](Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md) | Overview + comparison + security flows |
| [Security Architecture](Security-Architecture/) | [Security Concepts](Security-Architecture/Security-Concepts/) | • [Secure Boot](Security-Architecture/Security-Concepts/Secure-Boot.md)<br>• [Secure JTAG](Security-Architecture/Security-Concepts/Secure-JTAG.md)<br>• [Root of Trust and Fuses](Security-Architecture/Security-Concepts/Root-of-Trust.md)<br>• Qualcomm chip comparison | Concept pages |
|  | [Diagnostic Sessions](Security-Architecture/Diagnostic-Sessions/) | • ISO 14229 family, UDS client–server<br>• Sessions (0x10)<br>• 0x27 Security Access variants<br>• Why 0x29 replaced 0x27<br>• 0x29 variants: APCE uni/bi, ACR uni/bi<br>• ACR ECDSA P-256 sequence | Notes + 12 diagrams |
|  | [HSM Concept](Security-Architecture/HSM-Concept/) | • Host vs HSM core<br>• Key store, crypto engines, TRNG<br>• Security services<br>• SHE vs HSM, EVITA | Overview |
|  | [RH850 Secure Boot](Security-Architecture/RH850-Secure-Boot/) | • HSM-first boot flow<br>• Bootloader and application checks<br>• Failure handling, reference updates | Overview |
|  | [Qualcomm SA8255 Secure Boot](Security-Architecture/Qualcomm-SA8255-Secure-Boot/) | • Fused root of trust<br>• PBL → XBL → QTEE → OS<br>• Signed images, anti-rollback | Overview |
|  | [Qualcomm SA8255 Secure JTAG](Security-Architecture/Qualcomm-SA8255-Secure-JTAG/) | • Debug lifecycle<br>• Signed debug policy<br>• Debug domains, key protection | Overview |
| [Hardware Security Module](Hardware-Security-Module/) | [SHE](Hardware-Security-Module/SHE/) | • Key update protocol M1–M5<br>• [Protocol walkthrough](Hardware-Security-Module/SHE/docs/PROTOCOL.md)<br>• Python + C99, emulator, tests | Project |
|  | [TEE](Hardware-Security-Module/TEE/) | • TrustZone, SGX, SEV<br>• GlobalPlatform APIs, trusted apps, attestation | Notes + diagram |
|  | [OP-TEE](Hardware-Security-Module/OP-TEE/) | • Architecture, TF-A boot<br>• QEMU build, hello-world TA | Notes + diagram |
|  | [QTEE](Hardware-Security-Module/QTEE/) | • Snapdragon boot chain<br>• Trusted apps, comparison with OP-TEE | Notes + diagram |
|  | [HSM](Hardware-Security-Module/HSM/) | • Automotive and data-centre HSMs<br>• Key lifecycle, FIPS 140-3 | Notes + diagram |
| [Operating System](Operating-System/) | [QNX](Operating-System/QNX/) | • Microkernel, message passing<br>• secpol, hypervisor | Notes + diagram |
|  | [Linux](Operating-System/Linux/) | • Permissions, SELinux/AppArmor<br>• Namespaces, seccomp, dm-verity, IMA | Notes + diagram |
|  | [Android](Operating-System/Android/) | • App sandbox, SELinux, AVB<br>• Keystore/KeyMint, Android Automotive | Notes + diagram |
|  | [AUTOSAR](Operating-System/AUTOSAR/) | • Classic vs Adaptive<br>• Crypto stack, SecOC, KeyM, IdsM | Notes + diagram |
| [Cryptography](Cryptography/) | [Cryptography guide](Cryptography/) | • Symmetric: [block ciphers](Cryptography/docs/01-symmetric/block-ciphers.md), [modes](Cryptography/docs/01-symmetric/modes-of-operation.md), [stream ciphers](Cryptography/docs/01-symmetric/stream-ciphers.md)<br>• Asymmetric: [RSA](Cryptography/docs/02-asymmetric/rsa.md), [Diffie-Hellman](Cryptography/docs/02-asymmetric/diffie-hellman.md), [ECC](Cryptography/docs/02-asymmetric/ecc.md), [ElGamal & DSA](Cryptography/docs/02-asymmetric/elgamal-and-dsa.md)<br>• Post-quantum: [overview](Cryptography/docs/03-post-quantum/overview.md), [ML-KEM](Cryptography/docs/03-post-quantum/ml-kem.md), [signatures](Cryptography/docs/03-post-quantum/pq-signatures.md), [hybrid](Cryptography/docs/03-post-quantum/hybrid.md)<br>• [Hashes, MACs, KDFs](Cryptography/docs/04-supporting-primitives.md), [TLS](Cryptography/docs/05-tls.md), [comparisons](Cryptography/docs/06-comparisons.md)<br>• [Embedded & automotive crypto](Cryptography/docs/07-embedded-automotive.md)<br>• [Python labs](Cryptography/labs/): 10 labs incl. padding oracle, nonce reuse, length extension, ML-KEM<br>• [C programs](Cryptography/C-Programs/) (Visual Studio, one file per API category)<br>• [C++ programs](Cryptography/CPP-Programs/) (Visual Studio, RAII wrappers) | Guide + labs + C/C++ |
| [Core Concepts](Core-Concepts/) | [TCP_IP](Core-Concepts/TCP_IP/) | • OSI vs TCP/IP, IP, TCP/UDP<br>• DoIP, SOME/IP, network attacks | Notes + diagram |
| [ProgramC](ProgramC/) | [ProgramC](ProgramC/) | • 26 topics: basics, types, operators, control flow, functions, arrays, pointers, strings<br>• Structs/unions, dynamic memory, scope/linkage, preprocessor, file I/O<br>• Linked list, stack/queue, sorting/searching, bit manipulation<br>• Error handling, secure coding (CWE/CERT), embedded C, C11/C17<br>• Standards: C89, C99, C11, C17, C23 (each buildable alone)<br>• Visual Studio solution + CMake; 145 self-checks | Course |
| [ProgramC++](ProgramC++/) | [ProgramC++](ProgramC++/) | • 26 topics: basics, lambdas, classes, rule of 0/3/5, operators, polymorphism, templates/concepts<br>• STL containers, algorithms/ranges, strings/std::format, smart pointers/RAII, exceptions<br>• Move semantics, optional/variant, concurrency, filesystem, casts/constexpr, design patterns<br>• chrono/random, C++20, embedded and secure C++<br>• Standards: C++11, 14, 17, 20, 23 (each buildable alone)<br>• Visual Studio solution + CMake; 145 self-checks | Course |
| [Coding Rules](Coding-Rules/) | [MISRA and CERT](Coding-Rules/) | • [MISRA C:2012/2023](Coding-Rules/MISRA-C.md): rule groups, deviations<br>• [CERT C](Coding-Rules/CERT-C.md): top security rules with fixes<br>• [C++ rules](Coding-Rules/CPP-Rules.md): MISRA C++:2023, AUTOSAR C++14, CERT C++<br>• [Tools](Coding-Rules/Tools.md): cppcheck MISRA add-on, clang-tidy CERT, VS Code Analysis<br>• Compliant vs non-compliant code + real tool output | Guide + code |
| [AI Agents](AI-Agents/) | [AI Agents From Zero](AI-Agents/AI-Agents-From-Zero/) | • [00 Python basics](AI-Agents/AI-Agents-From-Zero/00_python_basics/)<br>• [01 LLM basics](AI-Agents/AI-Agents-From-Zero/01_llm_basics/)<br>• [02 Fine-tuning](AI-Agents/AI-Agents-From-Zero/02_fine_tuning/)<br>• [03 First agent](AI-Agents/AI-Agents-From-Zero/03_first_agent/)<br>• [04 Agent memory](AI-Agents/AI-Agents-From-Zero/04_agent_memory/)<br>• [05 One attack](AI-Agents/AI-Agents-From-Zero/05_one_attack/)<br>• [06 Many attacks](AI-Agents/AI-Agents-From-Zero/06_many_attacks/)<br>• [07 Multi-agent system](AI-Agents/AI-Agents-From-Zero/07_multi_agent/)<br>• Slides (docs/) | Course |
|  | [LLM Engineering Path](AI-Agents/LLM-Engineering-Path/) | • How LLMs work: tokenization, embeddings, transformer, self-attention<br>• Training: pretraining, instruction tuning, fine-tuning, LoRA, QLoRA<br>• Serving: quantization, inference optimization, vLLM<br>• Apps: RAG, function calling, MCP, agentic workflows<br>• Shipping: evaluation, guardrails, production deployment | 19-step path |
|  | [Simple MAS](AI-Agents/Simple%20MAS) | • Planner, Researcher, Writer, Reviewer<br>• A: demo mode · B: Claude API · C: local model | Project |
|  | [Tiny LLM Agent](AI-Agents/Tiny_LLM_Agent/) | • TinyGPT in numpy, layer by layer<br>• CAN-bus attack detection agent | Project |
|  | [Backprop Detection MAS](AI-Agents/Backprop_Detection_MAS/) | • 20 backprop-trained detector agents<br>• Coordinator voting on CAN-bus attacks | Project |
|  | [MAS Consensus Attack Lab](AI-Agents/MAS-Consensus-Attack-Lab/) | • Single agent → consensus<br>• Byzantine attacks<br>• W-MSR defense, experiments | Project |
|  | [Reading list](AI-Agents/Basics.md) | • Transformer and GPT explainers<br>• Key papers | Notes |
| [Cyberattacks](Cyberattacks/) | [Cyberattacks](Cyberattacks/) | • Attack types<br>• Automotive and AI attacks<br>• MITRE ATT&CK, TARA | Notes + diagram |
| [Ethical Hacking Lab](Ethical-Hacking-Lab/) | [Ethical Hacking Lab](Ethical-Hacking-Lab/) | • Methodology and legal boundaries<br>• [Exploitation](Ethical-Hacking-Lab/EXPLOITATION.md)<br>• [IoT security research guide](Ethical-Hacking-Lab/IoT_Security_Research_Guide.md) | Guide |
| [New Trends](New-Trends/) | [New Trends](New-Trends/) | • Post-quantum migration, AI agent security<br>• Confidential computing, SBOMs, UN R155/R156 | Notes + diagram |

## Build all C/C++ projects

| Way | Opens | Use when |
|---|---|---|
| **`Knowledge-Nexus.sln`** (repo root) | All 6 projects in folders *Learning* (ProgramC, ProgramCpp), *Coding Rules* (CodingRulesC, CodingRulesCpp) and *Cryptography* (CryptoC, CryptoCpp) | Day-to-day work in Visual Studio. Right-click a project → **Set as Startup Project**, then Ctrl+F5 |
| Per-folder `.sln` (`ProgramC/ProgramC.sln`, `ProgramC++/ProgramCpp.sln`, `Coding-Rules/examples-c/CodingRulesC.sln`, `Coding-Rules/examples-cpp/CodingRulesCpp.sln`, `Cryptography/C-Programs/CryptoC.sln`, `Cryptography/CPP-Programs/CryptoCpp.sln`) | One project | Sharing or studying a single course |
| **`CMakeLists.txt`** (repo root) | Same projects via CMake | VS "Open Folder", VS Code, **Raspberry Pi / Linux** (`cmake -S . -B build && cmake --build build && ctest --test-dir build`) |

Each project writes its output to its own `bin\<Platform>\<Configuration>\` folder, so every solution builds the same files.

## Folder layout

```
Knowledge-Nexus/
├── Home-Lab/                    rack, wiring, 7 step-by-step labs, CAN/UDS scripts
├── Development-Boards/
│   └── Dragon-Q6A-QCS6490/
│       └── Secure-Boot-and-APDP/
├── Security-Architecture/
│   ├── Security-Concepts/
│   ├── Diagnostic-Sessions/
│   ├── HSM-Concept/
│   ├── RH850-Secure-Boot/
│   ├── Qualcomm-SA8255-Secure-Boot/
│   └── Qualcomm-SA8255-Secure-JTAG/
├── Hardware-Security-Module/
│   ├── SHE/
│   ├── TEE/
│   ├── OP-TEE/
│   ├── QTEE/
│   └── HSM/
├── Operating-System/
│   ├── QNX/
│   ├── Linux/
│   ├── Android/
│   └── AUTOSAR/
├── Cryptography/
│   ├── docs/
│   ├── labs/
│   ├── C-Programs/
│   └── CPP-Programs/
├── Core-Concepts/
│   └── TCP_IP/
├── ProgramC/
├── ProgramC++/
├── Coding-Rules/
├── AI-Agents/
│   ├── AI-Agents-From-Zero/
│   ├── LLM-Engineering-Path/
│   ├── Simple MAS/
│   ├── Tiny_LLM_Agent/
│   ├── Backprop_Detection_MAS/
│   └── MAS-Consensus-Attack-Lab/
├── Cyberattacks/
├── Ethical-Hacking-Lab/
└── New-Trends/
```

## Finding things

- On the [website](https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/), use the search box at the top (press `/`).
- On GitHub, press `/` (or use the search box) and choose **In this repository** to search all notes and code.
- Each area's README lists everything in it with a one-line description.

## Git and VS Code

[Development-Hints.md](Development-Hints.md) lists the everyday commands: clone, pull, commit, push, tokens and SSH.

## Adding a new topic

1. Create a folder inside the right area, e.g. `Operating-System/RTOS-Comparison/`.
2. Add a `README.md` that says what the topic is and what the folder contains.
3. Add a row to the table above and to the area's README.
4. Add the page to the `nav:` list in `mkdocs.yml` so it appears in the website menu.
5. `git add .`, `git commit -m "Add <topic>"`, `git push`.

## Continuous integration

[.github/workflows/she-ci.yml](.github/workflows/she-ci.yml) runs the SHE tests (Python and C) whenever `Hardware-Security-Module/SHE` changes.

## Disclaimer

Attack material here is for learning and authorised testing on systems you own or have permission to test.
