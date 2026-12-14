# Secure flashing: learnings from OEMs and Tier-1s

[← Secure flashing](README.md) · [Anti-rollback storage](Anti-Rollback-Storage.md)

> [!WARNING]
> **Heads-up: how this content was made.** Collected from **public information only** (OEM service bulletins and terms of use, tool-vendor help pages, published research and standards bodies) **with the help of Claude** (Anthropic's AI assistant), 14 Dec 2026. Internal OEM specifications, seed/key algorithms, certificates and token formats are confidential and **not** included. Where the public picture is incomplete, the text says so. Don't add NDA content here.

## 1. The common pattern behind every OEM

```mermaid
flowchart LR
    U["Technician / factory / OTA"] --> ID["1. Identify the person or tool<br/>(account, certificate, 2FA)"]
    ID --> BE["2. Backend authorises the action<br/>for this VIN + ECU + function"]
    BE --> GW["3. Vehicle gateway unlocks<br/>diagnostic access (time-limited)"]
    GW --> ECU["4. ECU authenticates tester / token<br/>(0x29 or 0x27)"]
    ECU --> V["5. ECU verifies signed software<br/>+ anti-rollback"]
    V --> B["6. Post-flash: configuration,<br/>vehicle binding, logging"]
```

Every OEM moved from **"knowledge of a secret algorithm in the tester"** (classic 0x27 seed/key, often leaked) to **"online, per-vehicle, per-action authorisation from the OEM backend, logged"**.

## 2. OEM learnings

### Volkswagen Group: SFD / SFD2 (Schutz Fahrzeug Diagnose)

- Introduced with the MQB-evo / Golf 8 generation (MY2020 onward), first in new models and control units.
- Protects write access (coding, adaptation, basic settings, output tests, programming) in selected ECUs; read access stays open.
- Unlock = **token** from the VW backend for one vehicle (VIN) and ECU; online in ODIS happens in the background; an offline fallback produces a token through a portal that is single-use and vehicle-bound.
- Gateway unlock is time-limited (community documentation for VCDS states 90 minutes for the gateway SFD online unlock).
- Access for independent workshops via a GeKo account / paid SFD access; third-party tools (VCDS, OBDeleven, Autel, Carista) request tokens from VW servers.
- SFD2 is stricter and needs deeper backend integration.

**Learning:** authorisation is **per action, per vehicle, from the backend, time-limited and logged**; the ECU only trusts the signed token, not the tester.

### Stellantis (FCA heritage): Secure Gateway (SGW) + AutoAuth + wiTECH 2.0

- Secure Gateway Module (from 2018 models) blocks write/clear commands from the OBD port unless the tool is authenticated.
- Independent tools authenticate via **AutoAuth** (registered user + registered tool, online); dealer tool is wiTECH 2.0.
- Service bulletin information shows SGW calibration states such as **Default**, **Assembly** (no authentication, in-plant only) and **Customer** (authentication required); a DTC indicates an ECU left in "in-plant mode".

**Learning:** a **plant mode** that disables security must be impossible to leave on in the field: detect it (DTC), make leaving it mandatory at end-of-line, and never allow re-entering it without OEM authorisation.

### General Motors: Global B / Vehicle Intelligence Platform (VIP)

- New electrical architecture (Global B, "VIP") with more Ethernet, more ECUs supporting authentication and encrypted/signed software.
- Programming through **SPS2** (Service Programming System 2) with an online connection; access for independent shops via the TIS2Web / SPS2 subscription.
- **Serial Data Authentication Configuration (SDAC)**: a post-programming step where ECUs are configured to trust each other in this vehicle; missing it leaves communication-authentication DTCs (U1962 family is reported by technicians).

**Learning:** programming is not finished at "flash OK": **in-vehicle key/trust provisioning** (SecOC keys, authentication config) is a separate, authorised step.

### Toyota

- Reprogramming via Techstream / GTS with Toyota TIS; for newer vehicles a **Security Signature** (online authorisation) is needed before reprogramming some ECUs.

**Learning:** same online-authorisation pattern; independent access through subscription.

### Tesla

- Fully OTA-driven; signed update packages verified on the vehicle; the gateway coordinates ECU updates.
- Public research (e.g. Keen Lab 2016/2017, later fault-injection work on the AMD-SP in the infotainment unit, Black Hat 2023) showed that **code signing on the gateway update path** and **hardware root-of-trust robustness** both matter.

**Learning:** signed OTA alone is not enough if the platform can be glitched or an early update path skips verification.

### Mercedes-Benz, BMW and others (public pattern)

- Online diagnostic systems (Xentry, ISTA) with account-bound access, certificates, and backend authorisation for SCN / FSC-style coding.
- Security researchers (Tencent Keen Lab on BMW 2018, on Mercedes MBUX 2021) found issues mostly in **interfaces around** flashing (USB update paths, diagnostic services), rarely in the signature itself.

### Uptane-based OTA (Automotive Grade Linux, multiple OEMs/Tier-1s)

- Separates **Image repository** (what software exists, signed offline) from **Director repository** (what this vehicle should install, signed online).
- Defends against rollback, freeze, mix-and-match and arbitrary software attacks with metadata roles, thresholds and version checks.
- Full verification on the **primary** ECU; partial verification (director metadata only) on low-end **secondaries**.

## 3. Tier-1 / tool-vendor learnings

| Source | Public learning |
|---|---|
| **HIS (Herstellerinitiative Software)** flashing and security-module specifications | Industry baseline for flash bootloaders; the security module defines verification classes from checksum-only up to asymmetric signatures; most FBL products still reference them |
| **Vector Flash Bootloader** | Modular FBL with a security module that plugs in checksum / MAC / signature verification and HSM-based crypto; supports compression, encryption, delta updates, A/B |
| **ETAS / ESCRYPT (CycurHSM)** | HSM firmware providing secure boot, secure flash, key management and anti-rollback counters for AURIX, RH850 and others |
| **Elektrobit (EB tresos / corbos)** | Bootloaders and Adaptive AUTOSAR UCM (Update and Configuration Management) for HPCs |
| **AUTOSAR** | Classic: Crypto stack (Csm/CryIf/Crypto), KeyM, FBL outside the standard; Adaptive: **UCM / UCM Master** for software packages with authentication and version checks |
| **NXP / Infineon / Renesas / ST** | MCU HSMs provide secure boot (NXP SMR/CR), monotonic counters, A/B swap, firewall-protected key storage |
| **Research (escar, CHES)** | Fault injection on bootloader signature checks and on 0x27 key comparison is practical: harden decisions |

## 4. Failures we can learn from

| Case (public) | What went wrong | Lesson |
|---|---|---|
| Leaked 0x27 seed/key algorithms across many brands | Same secret algorithm in thousands of tools | Use per-ECU keys, certificates (0x29) and backend authorisation |
| ECU left in plant / development mode | Security disabled after production | End-of-line check, DTC, lock lifecycle |
| CVE-2024-45555 (Qualcomm automotive OS) | Image could be overwritten **after** verification | Verify and run from a protected copy |
| Bootloader glitching (escar 2023 and others) | Single `if` for "signature OK" | Redundant checks, fault detection |
| Downgrade attacks on infotainment (several public talks) | Old, signed, vulnerable versions accepted | Monotonic SVN counter |
| Unsigned calibration / config data | Only code signed | Sign every security-relevant block, including calibration |

## 5. What to copy into your own concept

1. Backend authorisation per **VIN + ECU + action**, time-limited, logged (VW SFD, Stellantis AutoAuth, GM SPS2).
2. Gateway enforces it; the **ECU still verifies** independently (defence in depth).
3. Certificates and UDS 0x29 instead of shared 0x27 secrets.
4. Signed images and signed metadata; HSM verifies; anti-rollback in HSM/OTP/RPMB.
5. Lifecycle: plant mode is detectable and can't be re-entered in the field.
6. Post-flash trust provisioning (SecOC keys, authentication configuration) as an authorised step (GM SDAC).
7. OTA: Uptane-style metadata separation and version reports.
8. Evidence for UN R155/R156 / GB 44495/44496 type approval: process, logs, RXSWIN / software identification ([mapping](../Security-Concepts/Regulations-Mapping.md)).

## References

- Ross-Tech wiki and VCDS help on SFD; VW SFD terms of use (datenschutz.volkswagen.de); vcds.de wiki "Komponentenschutz SFD UNECE"
- Stellantis / FCA Secure Gateway and AutoAuth public pages; NHTSA-published Stellantis technical service bulletins
- GM service information (public summaries) on SPS2 and SDAC
- Uptane Standard, https://uptane.org
- AUTOSAR Adaptive Platform: Specification of Update and Configuration Management (public)
- Pozzobon et al., escar Europe 2023; Werling et al., Black Hat USA 2023 (Tesla AMD-SP)
