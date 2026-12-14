# Regulatory: cybersecurity laws that apply to products

> [!WARNING]
> **Heads-up: how this content was made.** Compiled from **public legal texts and official pages** (EUR-Lex, UNECE, ENISA, national agencies) and industry summaries **with the help of Claude** (Anthropic's AI assistant), status 14 Dec 2026. Dates change (delays, "omnibus" simplification packages): check the official source before relying on a date. Not legal advice.

**Regulation vs standard:** a *regulation* is law (you must comply, authorities enforce it, penalties apply). A *standard* is a technical document that shows **how** to comply; some standards become "harmonised" and give a presumption of conformity. Standards are in [19_Standards](../19_Standards/README.md).

## Folders

| Folder | Content |
|---|---|
| [CRA](CRA/README.md) | **EU Cyber Resilience Act**: overview and timeline, [what to implement](CRA/01-Implementation.md), [FAQ from the Commission, ENISA, chip vendors and automotive](CRA/02-FAQ.md) |

## Which law applies to which product?

```mermaid
flowchart TB
    P{"What is the product?"} --> V["Type-approved road vehicle"]
    P --> R["Radio device (Wi-Fi, BLE, cellular)"]
    P --> D["Any other product with digital elements<br/>(IoT, MCU, software, charger, OBD dongle)"]
    P --> S["Service / operator<br/>(energy, transport, cloud, telecom)"]
    P --> AI["AI system"]
    V --> R155["UN R155 (CSMS) + UN R156 (SUMS)<br/>via EU Reg. 2019/2144; China GB 44495/44496;<br/>India AIS-189/190; Japan, Korea"]
    R --> RED["EU RED delegated act (EN 18031)<br/>until Dec 2027, then CRA"]
    D --> CRA["EU Cyber Resilience Act<br/>(UK: PSTI Act; US: voluntary labels)"]
    S --> NIS2["EU NIS2 Directive (operators),<br/>DORA (finance)"]
    AI --> AIA["EU AI Act<br/>(high-risk AI: robustness and cybersecurity)"]
    CRA -. "also" .-> PLD["EU Product Liability Directive (2024/2853):<br/>software is a product, security defects → liability"]
```

## Overview of regulations

| Region | Regulation | Applies to | Key cybersecurity duties | Status (Dec 2026) | In this repo |
|---|---|---|---|---|---|
| EU | **Cyber Resilience Act** (Reg. 2024/2847) | Products with digital elements | Annex I requirements, CE mark, support period, vulnerability handling, 24 h reporting | Reporting since 11 Sep 2026; full from 11 Dec 2027 | [CRA](CRA/README.md) |
| UNECE / EU / JP / KR | **UN R155** | Vehicle types | Certified CSMS, TARA, monitoring, supplier management | Mandatory for all new EU vehicles since July 2024 | [IVI security](../17_Automotive-IVI-Unit/03-Security.md) |
| UNECE / EU | **UN R156** | Vehicle types with updatable software | Certified SUMS, RXSWIN, safe updates | Mandatory for all new EU vehicles since July 2024 | [OTA](../17_Automotive-IVI-Unit/02-OTA.md) |
| EU | **RED delegated act** (2022/30), standards EN 18031-1/-2/-3 | Internet-connected radio equipment | Network protection, personal data, fraud prevention | Applies since 1 Aug 2025; repealed by Reg. 2026/339 with effect from 11 Dec 2027 (CRA takes over) | [RED-DA page](RED-DA/README.md) · [CRA FAQ C8](CRA/02-FAQ.md) |
| EU | **NIS2** (Dir. 2022/2555) | Essential/important **entities** (operators, manufacturers in some sectors) | Risk management, incident reporting (24 h / 72 h / 1 month), supply chain | Transposed by Member States since Oct 2024 | – |
| EU | **AI Act** (Reg. 2024/1689) | AI systems, esp. high-risk | Accuracy, robustness, **cybersecurity** of high-risk AI | Staged application 2025–2027 (check for changes) | [AI agents](../11_AI-Agents/README.md) |
| EU | **Product Liability Directive** (2024/2853) | Products incl. software | Liability for defects incl. missing security updates | Member States apply it from Dec 2026 | – |
| UK | **PSTI Act** (consumer connectable products) | Consumer IoT | No default passwords, vulnerability disclosure policy, declared support period | In force since 29 Apr 2024 | – |
| China | **GB 44495** (vehicle cybersecurity), **GB 44496** (software update) | Vehicles | CSMS/SUMS-like, aligned with R155/R156 | Mandatory for new types from 2026 | [OEM comparison](../17_Automotive-IVI-Unit/05-OEM-Comparison.md) |
| India | **AIS-189** (cybersecurity), **AIS-190** (software update) | Vehicles | CSMS/SUMS aligned with R155/R156 | Draft rules (MoRTH, June 2026), phased from Oct 2026 | [OTA](../17_Automotive-IVI-Unit/02-OTA.md) |
| US | No vehicle cyber type approval; **NHTSA** best practices; **FCC Cyber Trust Mark** (voluntary IoT label) | Vehicles / consumer IoT | Guidance and voluntary labels | Voluntary | [NIST](../16_NIST-Cybersecurity/README.md) |
| Japan | **JC-STAR** (IoT labelling) | IoT products | Security levels with self-assessment / third party | Running since 2025 | – |

## How the regulations relate for an automotive / embedded engineer

| If you work on… | Mainly | Also |
|---|---|---|
| ECU for a type-approved car | UN R155/R156 (via OEM), ISO/SAE 21434 process | CRA if the same product is also sold separately |
| Chips (MCU, SoC, secure element) | **CRA** (important class I/II or critical) | RED for radio parts until 2027 |
| Aftermarket device, EV charger, diagnostic tool | **CRA** | RED (radio), Reg. 2026/699 for OBD tool access |
| Cloud backend for vehicles/devices | NIS2 (if in scope), GDPR | CRA for remote data processing that is part of a product |
| AI features in the car or product | AI Act | R155 / CRA for cybersecurity of the product |

## Related

- [Standards (19_Standards)](../19_Standards/README.md) · [NIST publications](../16_NIST-Cybersecurity/README.md) · [Danfoss case study (why regulation matters)](../14_New-Trends/Danfoss-Refrigeration-Controller-Attack-2026.md)
