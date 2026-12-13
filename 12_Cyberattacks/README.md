# Cyberattacks

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

A map of attack types, how they are described (frameworks and scoring), and how they apply to **vehicles and embedded systems**, with the controls that stop each step. Hands-on practice lives in the [Ethical Hacking Lab](../13_Ethical-Hacking-Lab/) and the [Home Lab](../01_Home-Lab/).

![Vehicle attack surface](Vehicle_Attack_Surface.png)

## Attack types

| Category | Examples | Typical defence |
|---|---|---|
| **Malware / ransomware** | Trojans, worms, wipers, ransomware on factory IT/OT | Patching, EDR, segmentation, offline backups |
| **Social engineering** | Phishing, pretexting, malicious dealer tools | Training, MFA, signed tools |
| **Network attacks** | Scanning, **MITM / ARP spoofing**, DNS spoofing, session hijack | TLS 1.3, MACsec, port security, IDS |
| **Denial of service** | SYN flood, DDoS on backends, **CAN bus flooding**, bus-off attacks | Rate limiting, gateway filtering, CAN IDS |
| **Software exploitation** | Buffer overflows, use-after-free, format strings, injection | [Coding Rules](../10_Coding-Rules/), sanitizers, fuzzing, ASLR/CFI |
| **Supply chain** | Compromised libraries, build systems or update servers | SBOM, signed builds, reproducible builds, SLSA |
| **Hardware attacks** | **Side channels** (power, EM, timing), **fault injection** (voltage/clock glitch, laser), **JTAG/UART** access, flash dump | Locked debug, secure boot, glitch detectors, constant-time crypto, HSM |
| **Automotive-specific** | CAN injection, **key-fob relay / roll-jam**, telematics compromise, UDS abuse (weak 0x27), TPMS spoofing, malicious OBD dongles | Gateway, SecOC, UDS 0x29, UWB distance bounding, IDS + VSOC |
| **Attacks on AI** | Prompt injection, tool misuse, data/memory poisoning, model extraction | See [AI-Agents attacks and defences](../11_AI-Agents/) |

## How attacks are described and rated

| Framework | Used for |
|---|---|
| **STRIDE** | Threat categories while designing: Spoofing, Tampering, Repudiation, Information disclosure, Denial of service, Elevation of privilege |
| **ISO/SAE 21434 TARA** | Automotive Threat Analysis and Risk Assessment: assets → damage scenarios → threat scenarios → attack paths → **attack feasibility** (time, expertise, knowledge, window of opportunity, equipment) → risk → cybersecurity goals |
| **MITRE ATT&CK** (Enterprise, ICS, Mobile) | Real attacker tactics and techniques: initial access → execution → persistence → lateral movement → impact |
| **Auto-ISAC / automotive ATT&CK-style matrices** | Vehicle-specific techniques |
| **CVE / CWE / CVSS** | CVE = one vulnerability, CWE = its weakness type, CVSS = severity score (0–10) |
| **Cyber kill chain** | Recon → weaponise → deliver → exploit → install → command and control → act |

## Case studies (public)

| Case | Year | Path | Lesson |
|---|---|---|---|
| **Jeep Cherokee remote attack** (Miller & Valasek) | 2015 | Cellular → infotainment (Uconnect) → reflashed a chip that bridged to CAN → steering/brakes at low speed | Recall of 1.4 million vehicles; the head unit must not be able to write to safety buses. Gateway isolation, signed firmware |
| **Keyless relay theft** | 2016 → today | Two radios extend the key fob's range | UWB with distance bounding; motion-sensing fobs |
| **CAN injection theft** ("headlight" attack) | 2022–2023 | Wire into the CAN bus behind a headlight, inject fake "key valid" messages | Authenticate safety-relevant messages (SecOC), protect harnesses, IDS |
| **Tesla research by Keen Lab** | 2016–2017 | Browser → infotainment → gateway → CAN | Fast OTA fixes, code signing on the gateway |
| **TPMS spoofing** (research) | 2010 | Spoofed tyre-pressure radio packets | Authenticate or plausibility-check sensor data |

## Attack chain on a vehicle, with the control for each step

| Step | Example | Control |
|---|---|---|
| Initial access | Exploit in a media parser via USB, or an exposed telematics service | Fuzzing, sandboxing, least privilege, patching |
| Code execution | Shellcode in the infotainment process | ASLR, CFI, SELinux, no root daemons |
| Persistence | Modify the root filesystem | Secure boot, dm-verity, AVB |
| Pivot | From infotainment to the gateway | Gateway firewall, authenticated IPC, separate domains |
| Act on the vehicle | Send CAN/UDS commands | SecOC, UDS 0x29, ECU plausibility checks |
| Avoid detection | Clear logs | IdsM → VSOC, tamper-evident logs |

## Hands-on

- [Ethical Hacking Lab](../13_Ethical-Hacking-Lab/): exploitation and IoT research guides.
- [Home Lab guide 5](../01_Home-Lab/05-CAN-and-Automotive-Network.md): CAN replay/flooding, the weak 0x27 bypass and its fixes, network attacks on the lab subnet.
- [Cryptography labs](../06_Cryptography/labs/): padding oracle, nonce reuse, length extension, ECDSA key recovery.
- [MAS Consensus Attack Lab](../11_AI-Agents/MAS-Consensus-Attack-Lab/): Byzantine attacks on multi-agent systems.

## References

- MITRE ATT&CK: https://attack.mitre.org/ · CWE: https://cwe.mitre.org/ · CVSS: https://www.first.org/cvss/
- ISO/SAE 21434 (road vehicles cybersecurity engineering) and UN Regulation No. 155 (UNECE WP.29): https://unece.org/
- Auto-ISAC: https://automotiveisac.com/
- Miller & Valasek, "Remote Exploitation of an Unaltered Passenger Vehicle" (2015 white paper)
