# CRA: what you need to implement

[← CRA overview](README.md) · [FAQ](02-FAQ.md)

> [!WARNING]
> **Heads-up: how this content was made.** Requirements paraphrased from **Regulation (EU) 2024/2847** (Articles 13, 14, 31, 32 and Annexes I, II, VII) and the **Commission guidance C/2026/6013**, turned into engineering tasks **with the help of Claude**. Status 14 Dec 2026. Paraphrases are simplified; check the legal text for exact wording. Not legal advice.

## 1. The work in one picture

```mermaid
flowchart LR
    subgraph DESIGN["Design and build (before placing on market)"]
        RA["Cybersecurity risk assessment<br/>(Art. 13(2-3))"] --> REQ["Annex I Part I<br/>13 product requirements"]
        REQ --> SBOM["SBOM + component due diligence<br/>(Art. 13(5), Annex I Part II(1))"]
        SBOM --> DOC["Technical documentation<br/>(Annex VII)"]
        DOC --> CA["Conformity assessment<br/>(module A / B+C / H / EUCC)"]
        CA --> CE["EU declaration of conformity<br/>+ CE marking"]
    end
    subgraph RUN["Operate (support period, usually ≥ 5 years)"]
        VH["Vulnerability handling<br/>Annex I Part II (8 requirements)"] --> UPD["Free security updates,<br/>kept available ≥ 10 years"]
        VH --> REP["Report to ENISA SRP:<br/>24 h / 72 h / 14 d (or 1 month)"]
        VH --> CVD["Coordinated vulnerability disclosure,<br/>advisories"]
    end
    CE --> RUN
```

## 2. Annex I Part I: product requirements → engineering tasks

The product must be designed, developed and produced to ensure an appropriate level of cybersecurity based on the risks, and must:

| # | Requirement (paraphrased) | What to implement in an embedded / automotive-style product |
|---|---|---|
| a | Be placed on the market **without known exploitable vulnerabilities** | CVE scan of all components before release (SBOM + vulnerability DB), pen test, fuzzing; release gate |
| b | **Secure by default** configuration, with the possibility to reset to the original state | No default passwords (unique per device), debug locked, unused services off, factory-reset function |
| c | Vulnerabilities can be **addressed through security updates**, automatic updates on by default with an opt-out where appropriate, and users notified | Signed OTA / update mechanism, A/B and rollback protection ([OTA page](../../17_Automotive-IVI-Unit/02-OTA.md)) |
| d | **Protection from unauthorised access** (authentication, identity or access management) and report possible unauthorised access | Authenticated interfaces (UDS 0x29-style, mutual TLS), role-based access, logging failed logins |
| e | **Confidentiality** of stored, transmitted or processed data (e.g. encryption) | AES-GCM for storage and links, keys in HSM/TEE ([crypto](../../06_Cryptography/docs/08-flow-diagrams.md)) |
| f | **Integrity** of data, commands, programs and configuration, and report corruption | Secure boot, signed configuration, MACs (SecOC-style), integrity checks |
| g | **Data minimisation**: process only data needed for the intended purpose | Data inventory, no unnecessary telemetry |
| h | **Availability** of essential functions, incl. resilience against denial of service | Rate limiting, watchdogs, safe degraded modes |
| i | **Minimise negative impact** on other devices or networks | Traffic limits, no flooding, well-behaved network stack |
| j | **Limit attack surfaces**, incl. external interfaces | Close ports, remove debug shells, minimal OS image ([Ways to build Linux](../../05_Operating-System/Linux/Ways-to-Build-Linux.md)) |
| k | **Reduce the impact of incidents** with exploitation mitigation | Least privilege, sandboxing, MPU/MMU, stack protector, ASLR, hypervisor isolation |
| l | **Provide security information** by recording and monitoring relevant internal activity (with an opt-out for users) | Security event log, IDS events (IdsM), tamper-resistant logs |
| m | Let users **securely and easily remove all data and settings** and transfer data securely | Secure erase / crypto-erase, factory reset that wipes keys and user data |

## 3. Annex I Part II: vulnerability handling → process tasks

| # | Requirement (paraphrased) | What to set up |
|---|---|---|
| 1 | Identify and document vulnerabilities and components, incl. an **SBOM** in a common machine-readable format covering at least the top-level dependencies | SBOM per release (SPDX / CycloneDX) from the build (Yocto, Buildroot, compiler toolchains) |
| 2 | Address and remediate vulnerabilities **without delay**, incl. security updates; where technically feasible, separately from functionality updates | Patch process with SLAs; separate "security-only" update channel |
| 3 | Apply **effective and regular tests and reviews** of security | Regression security tests, periodic pen tests, fuzzing in CI |
| 4 | Once an update is available, **publicly disclose** fixed vulnerabilities (description, affected products, impact, severity, remediation), with possible delay where risks outweigh benefits | Security advisories page, CSAF/VEX documents |
| 5 | Put in place and enforce a **coordinated vulnerability disclosure (CVD) policy** | Published CVD policy (ISO/IEC 29147 / 30111), `security.txt` |
| 6 | Facilitate sharing of information, incl. a **contact address** for reporting vulnerabilities | PSIRT e-mail / portal, PGP key |
| 7 | **Securely distribute** updates (automatically where applicable) | Signed updates, secure distribution channel |
| 8 | Disseminate security updates **without delay, free of charge**, with advisory messages for users | Free updates for the whole support period |

## 4. Other manufacturer obligations (Article 13)

| Obligation | Task |
|---|---|
| **Risk assessment** (13(2–3)) | Documented assessment covering intended use, reasonably foreseeable misuse, operating environment, assets; decide which Annex I requirements apply and how ([TARA methods](../../19_Standards/README.md)) |
| **Due diligence on components** (13(5)) | Check third-party and open-source components don't compromise security; ask suppliers for SBOM, PSIRT contact, support period |
| **Support period** (13(8)) | Declare end date at purchase; at least **5 years** unless the product is expected to be used for less; reflect the expected use time |
| **Keep updates available** (13(9)) | Each security update stays available for at least **10 years** after release or the rest of the support period, whichever is longer |
| **Technical documentation** (Annex VII) | Description, design, risk assessment, SBOM (on request), test reports, support period, standards applied; keep **10 years** |
| **Instructions for users** (Annex II) | Contact point, support period end, secure use, how to install updates, how to securely decommission |
| **EU declaration of conformity + CE marking** | Per product; reference applied standards |
| **Report vulnerabilities in components** (13(6)) | Tell the component's maintainer about vulnerabilities you find in it |
| **Act on non-compliance** | Corrective measures, withdrawal or recall |

## 5. Reporting (Article 14): already mandatory since 11 Sep 2026

```mermaid
sequenceDiagram
    participant M as Manufacturer (PSIRT)
    participant SRP as ENISA Single Reporting Platform
    participant CSIRT as National CSIRT (coordinator)
    participant U as Users
    Note over M: Becomes aware of an ACTIVELY EXPLOITED vulnerability<br/>or a SEVERE INCIDENT affecting product security
    M->>SRP: Early warning within 24 h
    SRP->>CSIRT: Routed automatically (and to ENISA)
    M->>SRP: Notification within 72 h (details, mitigations)
    M->>SRP: Final report: 14 days after a fix is available (vulnerability)<br/>or 1 month after the notification (incident)
    M->>U: Inform affected users, incl. mitigations (Art. 14(8))
```

| Event | 24 h | 72 h | Final report |
|---|---|---|---|
| **Actively exploited vulnerability** | Early warning | Vulnerability notification | Within **14 days** after a corrective measure is available |
| **Severe incident** affecting product security | Early warning | Incident notification | Within **1 month** after the 72 h notification |

**Already applies to products placed on the market before December 2027.** To do now: register on the SRP, define who can submit, define "aware" and "actively exploited" internally, rehearse the 24 h path, and plan a fallback in case the platform is offline.

## 6. Conformity assessment and standards

| Product class | Allowed procedures |
|---|---|
| Default | **Module A** (internal control, self-assessment) |
| Important class I | Module A **only** if harmonised standards / common specifications / EU certification fully applied; otherwise **B+C** (EU-type examination + conformity to type) or **H** (full quality assurance) with a notified body |
| Important class II | **B+C**, **H**, or EU certification (EUCC) at assurance level at least "substantial" |
| Critical | EU cybersecurity certification where a delegated act requires it; otherwise as class II |

**Harmonised standards status (14 Dec 2026):**

| Standard | Content | Status |
|---|---|---|
| **EN 40000-1-1** | Vocabulary | Published 19 Nov 2026 |
| **EN 40000-1-2** | Principles, product risk management, lifecycle | Published 19 Nov 2026 |
| **EN 40000-1-3** | Vulnerability handling | Missed the 30 Nov 2026 deadline; still a final draft (BSI expects its UK edition in early 2027) |
| ETSI / CEN-CENELEC "vertical" standards | Product-type specific (e.g. OS, routers, MCUs, browsers) | Drafts being published |
| Existing useful standards | IEC 62443-4-1/-4-2, ETSI EN 303 645, EN 18031 (RED), ISO/IEC 29147/30111, ISO/SAE 21434 (method) | Not harmonised under the CRA, but good evidence |

A harmonised standard only gives **presumption of conformity** once its reference is published in the Official Journal.

## 7. A 12-month implementation plan (for Dec 2026 → Dec 2027)

| Month | Work |
|---|---|
| Now | Reporting process live (SRP registration, 24 h on-call, templates); product inventory and scope/class decision per product |
| 1–2 | Gap analysis against Annex I Part I/II; choose standards; decide support periods |
| 2–4 | Risk assessment per product family; SBOM in every build; supplier due-diligence requests |
| 3–6 | Engineering fixes: secure defaults, update mechanism, logging, secure erase, hardening |
| 4–8 | PSIRT + CVD policy + advisories (CSAF/VEX); test programme (pen test, fuzzing) |
| 6–9 | Technical documentation (Annex VII), user instructions (Annex II) |
| 8–11 | Conformity assessment: self-assessment, or book a notified body early for class I/II (capacity will be scarce) |
| 11–12 | DoC, CE marking, release gate; keep monitoring and reporting |

## 8. Mapping to an embedded / automotive product line

| You build… | CRA? | Note |
|---|---|---|
| A type-approved **vehicle** | No (excluded, Reg. 2019/2144 + UN R155/R156) | Keep CSMS/SUMS |
| **Aftermarket** OBD dongle, dashcam, retrofit telematics, phone-key app | **Yes** | Not covered by type approval |
| **EV charger** (wallbox, public charger) | **Yes** | Not under 2019/2144 |
| **Diagnostic tool** or software | **Yes** | Also check delegated Regulation (EU) 2026/699 on OBD access |
| **MCU / SoC** sold as a component (with HSM, secure boot) | **Yes**, likely important class I (class II if tamper-resistant) | Chip vendor is the manufacturer of the chip |
| **Development board** (Pi, Dragon Q6A, Discovery kits) | Depends on how they are placed on the market | Check the vendor's own CRA statement |
| **Identical spare part** | No (Art. 2(6)) | Only if same specification |

## References

- Regulation text: https://eur-lex.europa.eu/eli/reg/2024/2847/oj
- Commission guidance (OJ C/2026/6013): https://eur-lex.europa.eu/eli/C/2026/6013
- ENISA SRP: https://www.enisa.europa.eu/cra-srp/
- EN 40000-1-3 delay report (7 Dec 2026): https://www.cyberresilienceact.eu/news/en-40000-1-3-vulnerability-standard-misses-30-november-2026-deadline.html
- Commission CRA policy pages (incl. standardisation): https://digital-strategy.ec.europa.eu/en/policies/cyber-resilience-act
