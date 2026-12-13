# Knowledge Nexus

**Website:** https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/ (searchable, organised by topic)

My knowledge base for security engineering and research: notes, diagrams, and hands-on projects, organised by topic.
Every folder has its own README that explains what is inside and how to run it.

## Contents

| Area | Topic | What's inside | Status |
|---|---|---|---|
| [Security Architecture](Security-Architecture/) | [Security Concepts](Security-Architecture/Security-Concepts/) | Secure boot, secure JTAG, root of trust: concept + Qualcomm chip comparison | Concept pages |
| | [Diagnostic Sessions](Security-Architecture/Diagnostic-Sessions/) | UDS 0x27 / 0x29 security, sequence and comparison diagrams | Notes + diagrams |
| | [HSM Concept](Security-Architecture/HSM-Concept/) | How an HSM works inside an MCU | Overview |
| | [RH850 Secure Boot](Security-Architecture/RH850-Secure-Boot/) | HSM-checked boot on Renesas RH850 | Overview |
| | [Qualcomm SA8255 Secure Boot](Security-Architecture/Qualcomm-SA8255-Secure-Boot/) | Chain of trust on SA8255 | Overview |
| | [Qualcomm SA8255 Secure JTAG](Security-Architecture/Qualcomm-SA8255-Secure-JTAG/) | Debug lock and signed unlock | Overview |
| [AI Agents](AI-Agents/) | [AI Agents From Zero](AI-Agents/AI-Agents-From-Zero/) | 8-step course: Python, LLMs, fine-tuning, agents, memory, attacks, multi-agent systems (with slides) | Course |
| | [Simple MAS](AI-Agents/Simple%20MAS/) | Planner, Researcher, Writer, Reviewer agents with demo, Claude API and local-model backends | Project |
| | [Tiny LLM Agent](AI-Agents/Tiny_LLM_Agent/) | Miniature GPT in numpy as the brain of a CAN-bus attack detector | Project |
| | [Backprop Detection MAS](AI-Agents/Backprop_Detection_MAS/) | 20 backprop-trained agents voting on CAN-bus attacks | Project |
| | [MAS Consensus Attack Lab](AI-Agents/MAS-Consensus-Attack-Lab/) | Byzantine attack on distributed consensus, with the W-MSR defense | Project |
| | [Reading list](AI-Agents/Basics.md) | Papers and visual explainers on LLMs | Notes |
| [Development Boards](Development-Boards/) | [Dragon Q6A (QCS6490)](Development-Boards/Dragon-Q6A-QCS6490/) | Edge-AI board; specs, use in this repo, comparison with SA8775P/SA8255P and other Qualcomm chips | Overview + comparison |
| [Hardware Security Module](Hardware-Security-Module/) | [SHE](Hardware-Security-Module/SHE/) | SHE key update protocol M1–M5, Python + C99, with tests | Project |
| | [TEE](Hardware-Security-Module/TEE/) | Trusted execution environments | To do |
| | [OP-TEE](Hardware-Security-Module/OP-TEE/) | Open-source TEE for Arm TrustZone | To do |
| | [QTEE](Hardware-Security-Module/QTEE/) | Qualcomm TEE | To do |
| | [HSM](Hardware-Security-Module/HSM/) | Hardware security modules | To do |
| [Operating System](Operating-System/) | [QNX](Operating-System/QNX/) | Microkernel RTOS security | To do |
| | [Linux](Operating-System/Linux/) | Linux security mechanisms | To do |
| | [Android](Operating-System/Android/) | Android platform security | To do |
| | [AUTOSAR](Operating-System/AUTOSAR/) | Classic and Adaptive AUTOSAR security | To do |
| [Core Concepts](Core-Concepts/) | [TCP_IP](Core-Concepts/TCP_IP/) | Networking fundamentals | To do |
| [Others](Others/) | [Cyberattacks](Others/Cyberattacks/) | Attack types and frameworks | To do |
| | [Ethical Hacking Lab](Others/Ethical-Hacking-Lab/) | IoT and embedded vulnerability research method | Guide |
| | [Cryptography](Others/Cryptography/) | Symmetric, asymmetric, post-quantum, TLS, comparisons | Guide |
| | [New Trends](Others/New-Trends/) | Emerging topics to watch | To do |

## Folder layout

```
Knowledge-Nexus/
├── Security-Architecture/
│   ├── Security-Concepts/
│   ├── Diagnostic-Sessions/
│   ├── HSM-Concept/
│   ├── RH850-Secure-Boot/
│   ├── Qualcomm-SA8255-Secure-Boot/
│   └── Qualcomm-SA8255-Secure-JTAG/
├── AI-Agents/
│   ├── AI-Agents-From-Zero/
│   ├── Simple MAS/
│   ├── Tiny_LLM_Agent/
│   ├── Backprop_Detection_MAS/
│   └── MAS-Consensus-Attack-Lab/
├── Development-Boards/
│   └── Dragon-Q6A-QCS6490/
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
├── Core-Concepts/
│   └── TCP_IP/
└── Others/
    ├── Cyberattacks/
    ├── Ethical-Hacking-Lab/
    ├── Cryptography/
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
