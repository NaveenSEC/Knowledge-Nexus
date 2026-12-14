# Secure boot, secure debug and secure flashing vs ISO/SAE 21434, UN R155, UN R156, GB 44495 and GB 44496

[← Security concepts](README.md) · [Secure Boot](Secure-Boot.md) · [Secure JTAG](Secure-JTAG.md) · [Secure flashing](../Secure-Flashing/README.md) · [Regulatory folder](../../20_Regulatory/README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public sources** (UNECE regulation texts, public summaries of GB 44495-2024 / GB 44496-2024, public descriptions of ISO/SAE 21434 clause structure) **with the help of Claude** (Anthropic's AI assistant), 14 Dec 2026. ISO/SAE 21434 and the GB standards are paid or official texts: they are **named and paraphrased only**, never copied. Clause references are for orientation; confirm against the official text and your type-approval authority / technical service before relying on them.

## 1. Who asks for what

| | Type | What it requires | Who is checked | Status (Dec 2026) |
|---|---|---|---|---|
| **ISO/SAE 21434** (2021) | Standard (how to do it) | Cybersecurity engineering process across the lifecycle: TARA, goals, concept, design, verification, validation, production, operations, end of support | OEM and suppliers (via contracts / CSMS audits) | Basis that type-approval authorities accept as evidence of a CSMS |
| **UN R155** | Regulation (UNECE 1958 Agreement) | **CSMS certificate** for the manufacturer + **vehicle type approval** for cybersecurity; Annex 5 lists threats and mitigations to consider | Vehicle manufacturer (suppliers indirectly) | Mandatory in EU for all new vehicles since July 2024; also Japan, Korea and other contracting parties |
| **UN R156** | Regulation | **SUMS certificate** + vehicle type approval for software updates; RXSWIN; safe and secure updates | Vehicle manufacturer | Mandatory in EU for all new vehicles since July 2024 |
| **GB 44495-2024** | Chinese mandatory national standard | Vehicle cybersecurity: management-system requirements, basic vehicle requirements, technical requirements and **test methods** (China tests the vehicle more directly than R155) | Vehicle manufacturer for China type approval | New type approvals since 1 Jan 2026; already approved types from 1 Jan 2028 |
| **GB 44496-2024** | Chinese mandatory national standard | Software update management system + vehicle requirements + test methods (R156 counterpart) | Vehicle manufacturer | In force since 1 Jan 2026 |

```mermaid
flowchart TB
    STD["ISO/SAE 21434<br/>engineering process<br/>(+ ISO 24089 for updates)"]
    R155["UN R155<br/>CSMS + vehicle type"]
    R156["UN R156<br/>SUMS + vehicle type, RXSWIN"]
    GB95["GB 44495-2024<br/>CSMS + vehicle tests (China)"]
    GB96["GB 44496-2024<br/>SUMS + vehicle tests (China)"]
    STD -- "evidence for" --> R155
    STD -- "evidence for" --> GB95
    ISO24089["ISO 24089<br/>software update engineering"] -- "evidence for" --> R156
    ISO24089 -- "evidence for" --> GB96
    R155 -. "similar intent,<br/>China adds test cases" .- GB95
    R156 -. "similar intent" .- GB96
    R155 --> F["Secure boot · secure debug ·<br/>secure flashing in each ECU"]
    R156 --> F
    GB95 --> F
    GB96 --> F
```

## 2. The sequence: from regulation to an ECU feature

```mermaid
sequenceDiagram
    participant OEM as OEM (CSMS / SUMS owner)
    participant TS as Technical service / authority
    participant T1 as Tier-1 supplier
    participant ECU as ECU (boot ROM, FBL, HSM)
    Note over OEM: ISO/SAE 21434 cl. 5-8: organisation, policies, CSMS/SUMS processes, supplier management
    OEM->>TS: CSMS assessment (R155 §7.2) / SUMS (R156 §7.1), China: system review per GB 44495 / GB 44496
    TS-->>OEM: CSMS / SUMS certificate of compliance (valid max. 3 years)
    Note over OEM: ISO/SAE 21434 cl. 9 concept: item definition, TARA (cl. 15), cybersecurity goals
    OEM->>T1: Cybersecurity interface agreement (CIA) + requirements (e.g. "secure boot", "debug locked", "signed updates, anti-rollback")
    Note over T1: cl. 10 product development: design secure boot chain, debug lifecycle, FBL, key handling
    T1->>ECU: Implement + unit/integration verification (cl. 10), pen test / fuzzing (cl. 11 validation input)
    T1-->>OEM: Work products: TARA input, design, test reports, vulnerability analysis, cybersecurity case
    Note over OEM: cl. 11 validation at vehicle level, R155 Annex 5 threat coverage, R156 update tests
    OEM->>TS: Vehicle type approval: R155 §7.3 + R156 §7.2 documentation, China: GB 44495 / 44496 vehicle tests
    TS-->>OEM: Type approval (vehicle type, RXSWIN recorded for R156)
    Note over OEM,ECU: cl. 12 production: key injection, fuse/lifecycle closing (⛔), EOL check of debug lock
    Note over OEM,ECU: cl. 13 operations: monitoring, vulnerability management, signed updates with higher SVN, incident reporting (R155 monitoring + reports to authority)
    Note over OEM,ECU: cl. 14 end of support / decommissioning
```

## 3. Requirements to adhere to, per feature

### 3.1 Secure boot

| Source | What it asks for (paraphrased) | How secure boot fulfils it | Evidence |
|---|---|---|---|
| ISO/SAE 21434 cl. 9 / 15 | TARA finds threats such as "malicious code runs on ECU" and derives goals | Goal: "Only OEM-authorised software executes"; concept: chain of trust | TARA, cybersecurity goals, concept |
| ISO/SAE 21434 cl. 10 | Requirements refined to design, verified | Boot ROM → FBL → app signature checks, key storage in HSM/OTP | Design spec, verification report, fault-injection tests |
| UN R155 Annex 5 | Threats include manipulation of vehicle software and firmware; mitigations include security controls that protect software integrity and authenticity | Signature verification at every start; anti-rollback | Type-approval documentation mapping threat → mitigation |
| UN R155 §7.3 | Manufacturer shows risks were identified and managed for the vehicle type, including from suppliers | Secure boot in each ECU with external interfaces / safety relevance | Supplier evidence, test results |
| GB 44495 | Technical requirements on software/data integrity, plus test methods the technical service runs on the vehicle (e.g. trying to run tampered software) | Same as above; **must survive the Chinese test cases** | Test reports per GB 44495 test methods |
| UN R156 / GB 44496 | Software integrity and authenticity for updates | Secure boot is the "last line": an update that bypassed checks still won't run | SUMS records, RXSWIN |

### 3.2 Secure debug (JTAG / SWD / EUD / UART consoles)

| Source | What it asks for (paraphrased) | Implementation | Evidence |
|---|---|---|---|
| ISO/SAE 21434 cl. 9 / 15 | Physical-access attack paths in TARA (attack feasibility: equipment, expertise, window) | Debug ports as attack paths with rated feasibility | TARA |
| ISO/SAE 21434 cl. 12 (production) | Production control plan: cybersecurity-relevant steps at end of line | Debug lock / fuse closing, check at EOL ⛔ | Production control plan, EOL logs |
| UN R155 Annex 5 | Threats via physical access, debug interfaces, extraction of keys/code | Closed debug, authenticated unlock, keys wiped/unavailable when reopened | Mapping table |
| GB 44495 | Requirements on the vehicle's external interfaces / debug access; no undisclosed access paths; test of interface protection | Lock JTAG, disable consoles, authenticated diagnostic access | Test report |
| ISO/SAE 21434 cl. 13 / 14 | Field-return analysis, decommissioning | Device-bound signed debug token; process approval and logging | Procedure, logs |

### 3.3 Secure flashing / software update

| Source | What it asks for (paraphrased) | Implementation | Evidence |
|---|---|---|---|
| **UN R156 §7.1 (SUMS)** | Processes to identify software and versions (RXSWIN), manage dependencies, identify affected vehicles, record update history, protect update integrity, assess impact on type approval | Software identification DIDs (F180-F195), dependency check routine, backend records | SUMS documentation, audit |
| **UN R156 §7.2 (vehicle)** | Protect authenticity and integrity of updates; RXSWIN readable; for OTA: safe execution (power, user information, vehicle state, recovery on failure) | Signed images + HSM verification; preconditions; A/B or recovery; readable versions | Vehicle test, documentation |
| UN R155 Annex 5 | Threats to update procedures (compromised update, unauthorised flashing, downgrade) | Tester authentication (0x29), backend authorisation, signature, anti-rollback | Mapping table |
| ISO 24089 | Engineering of update packages, campaigns, infrastructure | Package signing, campaign management | Process evidence |
| **GB 44496** | SUMS requirements + vehicle requirements for update (including user notification, failure handling, version consistency) with Chinese test methods | Same as R156 plus Chinese test cases | Test report |
| **GB 44495** | Software update security in the vehicle's technical requirements (authenticity/integrity of update packages, protection of update channel) | Signature + secure channel (TLS / SecOC / DoIP-TLS) | Test report |
| ISO/SAE 21434 cl. 13 | Updates as the response to vulnerabilities | Signed fix with higher SVN; counter commit policy | Vulnerability management records |

## 4. Combined flow: secure flashing with the regulation checkpoints

```mermaid
flowchart TB
    A["Vulnerability found or feature ready<br/>(ISO/SAE 21434 cl. 8 / 13)"] --> B["Impact analysis: does the update change<br/>the type-approved system? (R156 §7.1, GB 44496)"]
    B --> C["Build + sign in backend HSM<br/>raise SVN if security fix"]
    C --> D["Record: RXSWIN / software IDs,<br/>affected VINs, dependencies (R156 SUMS)"]
    D --> E{"Delivery"}
    E -- OTA --> F["Inform user, check vehicle state,<br/>power, safe mode (R156 §7.2 OTA rules)"]
    E -- Workshop --> G["Authorised tester / backend token<br/>(R155 Annex 5 mitigation)"]
    F --> H["ECU: authenticate + verify signature<br/>+ SVN ≥ counter (R155, R156, GB 44495/44496)"]
    G --> H
    H -- fail --> I["Keep old SW, report failure,<br/>log security event (R155 monitoring)"]
    H -- ok --> J["Install, reboot via secure boot,<br/>commit anti-rollback counter"]
    J --> K["Report result + new versions to backend<br/>(R156 update record)"]
    K --> L["Monitoring and incident handling<br/>(R155 §7.2, CSMS)"]
```

## 5. Differences that bite in projects

| Topic | UN R155 / R156 | GB 44495 / GB 44496 |
|---|---|---|
| Style | Process + documentation; technical service reviews evidence | Process + **explicit test methods** run on the vehicle |
| Data | General | China adds data-security expectations (e.g. personal data and data leaving China are handled by separate Chinese rules) |
| Crypto | Algorithm-neutral | Algorithm-neutral in the standard, but projects for China frequently also support Chinese algorithms (**SM2** signatures/key exchange, **SM3** hash, **SM4** block cipher) because of other Chinese rules and OEM requirements: check per project. Details and differences: [SM2, SM3, SM4](../../06_Cryptography/docs/09-chinese-sm-algorithms.md) |
| Existing types | EU: all new vehicles since July 2024 | New types from 1 Jan 2026; existing types from 1 Jan 2028 (GB 44495) |
| Supplier impact | Via OEM CSMS and CIA | Same, plus suppliers support test cases with test access and documentation |

## 6. Checklist per ECU (what an assessor will ask)

- [ ] TARA covers: code tampering, downgrade, debug access, flashing abuse, key extraction
- [ ] Secure boot chain documented down to the immutable root; keys in HSM/OTP
- [ ] Debug lifecycle: closed in production (⛔ fuse), authenticated reopen, keys protected, EOL check
- [ ] Flashing: authentication, signature, anti-rollback, power-fail safety, logging
- [ ] Software identification (RXSWIN mapping, DIDs) and update records
- [ ] Test evidence: penetration test, fuzzing, fault injection where TARA rates physical attacks relevant
- [ ] China variant: GB 44495 / 44496 test cases executed and reported
- [ ] Vulnerability monitoring and update process in operation (cl. 8 / 13)

## References

- UNECE: [UN Regulation No. 155 (Cyber security and CSMS)](https://unece.org/transport/documents/2021/03/standards/un-regulation-no-155-cyber-security-and-cyber-security) and [UN Regulation No. 156 (Software update and SUMS)](https://unece.org/transport/documents/2021/03/standards/un-regulation-no-156-software-update-and-software-update)
- ISO/SAE 21434:2021 *Road vehicles: Cybersecurity engineering* (name only; paid standard)
- ISO 24089:2023 *Road vehicles: Software update engineering* (name only)
- GB 44495-2024 *Technical requirements for vehicle cybersecurity*; GB 44496-2024 *General technical requirements for software update of vehicles* (SAMR / SAC, published Aug 2024)
- [19_Standards](../../19_Standards/README.md) and [20_Regulatory](../../20_Regulatory/README.md) in this repo
