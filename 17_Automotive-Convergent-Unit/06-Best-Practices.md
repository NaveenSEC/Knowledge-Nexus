# 6. Best practices for convergent units and vehicle cybersecurity

[← Automotive Convergent Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Compiled from **publicly available documents** (UN R155/R156, ISO/SAE 21434, ISO 24089, Uptane, AUTOSAR, NHTSA cybersecurity best practices, Android and QNX security documentation) **with the help of Claude**. Use it as a starting checklist, not as a compliance argument.

## 6.1 Lifecycle view

```mermaid
flowchart LR
    C["Concept<br/>TARA, goals"] --> D["Development<br/>secure design, coding, testing"]
    D --> V["Validation<br/>pen-test, fuzzing, audit"]
    V --> P["Production<br/>key injection, fuses, debug lock"]
    P --> O["Operation<br/>VSOC monitoring, OTA patches"]
    O --> E["End of support<br/>decommission, key revocation"]
    O -- "new threats" --> C
```

## 6.2 Checklist

### Architecture

| # | Best practice | Why | Standard link |
|---|---|---|---|
| A1 | **Treat the IVI / Android guest as untrusted**; design so its full compromise doesn't affect cluster, ADAS or vehicle control | Biggest attack surface | R155 Annex 5, ISO/SAE 21434 cl. 9 |
| A2 | Use a **certified hypervisor** (or separate SoCs) for mixed criticality; enforce CPU/GPU/memory budgets and SMMU isolation | Freedom from interference (safety and security) | ISO 26262-6, ISO/SAE 21434 |
| A3 | Keep **vehicle-bus access in the safety MCU / gateway**, never in the IVI VM; expose an **allow-list** of signals | Prevents Jeep-style pivots | R155 Annex 5 (in-vehicle comms) |
| A4 | **Defence in depth**: secure boot + isolation + SecOC/MACsec + firewall + IDS | One layer will fail | ISO/SAE 21434 |
| A5 | **Minimise interfaces** in production: no ADB, no UART shell, no open debug ports, unused radios off | Each port is an entry point | NHTSA best practices |
| A6 | Plan **crypto agility and PQC migration** (algorithms and key sizes updatable by OTA) | Cars live 15+ years, past 2035 | [NIST IR 8547](../16_NIST-Cybersecurity/README.md) |

### Keys and boot

| # | Best practice | Why |
|---|---|---|
| K1 | **Unique keys per vehicle/ECU**, generated or injected in a secure production environment, stored only in HSM/TEE | One extracted key must not unlock the fleet |
| K2 | **Secure boot on every programmable ECU**, root key hash in fuses/OTP, anti-rollback counters | Stops persistent malware and downgrades |
| K3 | Separate keys per purpose (OTA signing, SecOC, TLS, diagnostics, V2X) and per ECU family | Limits blast radius |
| K4 | Backend signing keys in **HSMs**, offline root, documented rotation and revocation | Backend compromise = fleet compromise |
| K5 | Burn fuses / lock debug **at end of line**, verify it in the production test | Unlocked debug in the field is a common finding |

### Software

| # | Best practice | Why |
|---|---|---|
| S1 | Follow [secure coding guidelines](../10_Coding-Rules/Secure-Coding-Guidelines.md) (MISRA + CERT + crypto rules); prefer **memory-safe languages** (Rust) for new parsers | Most IVI exploits are memory bugs |
| S2 | **Fuzz** every external parser: Bluetooth, Wi-Fi, USB, media codecs, virtio/vsock, SOME/IP, UDS | Finds what reviews miss |
| S3 | Android: **SELinux enforcing**, AVB locked, monthly security patches, minimal privileged apps | Keeps Android close to Google's security baseline |
| S4 | QNX: **secpol + abilities**, pathtrust, no unnecessary root processes, signed binaries | Least privilege in the host |
| S5 | **SBOM** for every image; continuous CVE monitoring with patch SLAs | Open-source vulnerabilities appear weekly |
| S6 | Third-party apps: store review, signing, runtime permissions, no access to vehicle-control APIs | Apps are attacker-controlled code |

### OTA and operation

| # | Best practice | Why |
|---|---|---|
| O1 | Use an **Uptane-style** design: signed metadata, two repositories, end-to-end verification on each ECU | Survives a compromised server or TCU |
| O2 | **A/B updates** with automatic rollback; install only in a safe vehicle state | No bricked or unsafe cars |
| O3 | Keep a **software inventory per VIN** (RXSWIN) and report installs | Required by R156 / AIS-190 |
| O4 | Run a **VSOC**: collect IDS events (IdsM), correlate across the fleet, respond with OTA | R155 requires monitoring and response |
| O5 | Public **vulnerability disclosure** / bug bounty; join Auto-ISAC | Researchers find bugs before criminals |
| O6 | Define **end of support**: how long security updates are provided; what happens to keys and data at end of life | Customers and regulations (EU CRA-like expectations) |

### Organisation and supply chain

| # | Best practice | Why |
|---|---|---|
| G1 | Certified **CSMS (R155)** and **SUMS (R156)**; in India **AIS-189/190**; in China **GB 44495/44496** | Type approval |
| G2 | **TARA** per item (ISO/SAE 21434) updated after every incident or major change | Keeps risks current |
| G3 | **Cybersecurity interface agreements (CIA)** with every supplier: who does what, SBOM delivery, vulnerability handling | Most ECU software comes from suppliers |
| G4 | Train developers on automotive attacks (CAN injection, relay, IVI exploits) | People are the first control |
| G5 | Independent **penetration testing** and audits before SOP and after major updates | Fresh eyes |

## 6.3 Top 10 (if you remember nothing else)

1. Android in the car is **untrusted**: isolate it.
2. **Never** give the infotainment direct CAN/Ethernet access to safety ECUs.
3. Secure boot + anti-rollback on **every** ECU.
4. **Unique keys** in hardware, never in software or source code.
5. **SecOC** on safety-relevant CAN, **MACsec** on the Ethernet backbone.
6. Signed, end-to-end-verified **OTA** with A/B rollback.
7. Lock debug and diagnostics (UDS **0x29**) in production.
8. **Fuzz** all external parsers; patch Android monthly.
9. Monitor the fleet (**IDS + VSOC**) and fix by OTA.
10. Run the whole thing under a certified **CSMS/SUMS** for every market (R155/R156, GB 44495/44496, AIS-189/190).

## 6.4 Lab exercises with your boards

| Exercise | Hardware | Pages |
|---|---|---|
| Two-VM idea without a hypervisor: QNX "cluster" on Pi 4 #1, Android "IVI" on Pi 4 #2, vehicle signals only through a small allow-list service | 2× Raspberry Pi 4 | [QNX build](../05_Operating-System/QNX/Build-QNX-Image-Raspberry-Pi-4.md), [Android build](../05_Operating-System/Android/Build-Android-Image-Raspberry-Pi-4.md) |
| STM32 as "safety MCU": SecOC-style CMAC on messages from the Pi, reject bad MAC or old freshness | STM32 B-U585I-IOT02A + Pi | [STM32 guide](../01_Home-Lab/07-STM32-Discovery.md), [SecOC lab](../06_Cryptography/labs/04_cmac_secoc.py) |
| Heartbeat watchdog: STM32 resets the Pi if heartbeats stop | STM32 + Pi | [Home lab connections](../01_Home-Lab/Connections.md) |
| A/B OTA with signed bundles and rollback | Pi 4 (RAUC/SWUpdate or Android A/B) | [OTA page](02-OTA.md) |
| Security audit of the QNX image (rows 71–90) | Pi 4 QNX | [QNX commands](../05_Operating-System/QNX/QNX-Commands.md) |
| Android checks: SELinux, AVB state, open ports | Pi 4 Android | [Security page](03-Security.md#34-quick-checks-on-a-real-or-lab-system) |

> ⚠ Keep all attack exercises on the **isolated lab subnet** with fake data, as in the rest of this repo.

## References

- UN R155 / R156: https://unece.org/transport/vehicle-regulations-wp29/standards/addenda-1958-agreement-regulations-141-160
- ISO/SAE 21434 (road vehicles: cybersecurity engineering), ISO 24089 (software update engineering)
- NHTSA, Cybersecurity Best Practices for the Safety of Modern Vehicles (2022): https://www.nhtsa.gov/research-data/automotive-cybersecurity
- Uptane: https://uptane.org · Auto-ISAC best practice guides: https://automotiveisac.com/best-practice-guides
- India AIS-189/190 draft rules (MoRTH, June 2026): https://www.autocarindia.com/industry/india-drafts-cybersecurity-rules-for-connected-vehicles-440072
