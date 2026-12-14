# RED Delegated Act (EU) 2022/30: cybersecurity for radio equipment

[← Regulatory](../README.md) · [CRA](../CRA/README.md) · [Regulations mapping for secure boot / debug / flashing](../../03_Security-Architecture/Security-Concepts/Regulations-Mapping.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public sources** (EUR-Lex texts of Directive 2014/53/EU, Delegated Regulation (EU) 2022/30, Implementing Decision (EU) 2025/138, Delegated Regulation (EU) 2026/339, Commission guidance, notified-body summaries) **with the help of Claude** (Anthropic's AI assistant), 14 Dec 2026. EN 18031 texts are paid standards: only named and paraphrased. This is not legal advice; check the Official Journal and your notified body.

## 1. In one paragraph

The Radio Equipment Directive (RED, 2014/53/EU) has three cybersecurity essential requirements in **Article 3(3)(d), (e) and (f)** that were dormant until the Commission "switched them on" with **Delegated Regulation (EU) 2022/30**. Since **1 August 2025**, radio equipment in the covered classes must meet them to carry the CE mark. The harmonised standards **EN 18031-1/-2/-3:2024** were cited in the Official Journal on 28 Jan 2025 (Implementing Decision (EU) 2025/138) **with restrictions**. **Delegated Regulation (EU) 2026/339** (16 Feb 2026) repeals 2022/30 **with effect from 11 Dec 2027**, when the CRA applies in full, because the CRA's Annex I covers all elements of (d), (e) and (f).

## 2. Timeline

```mermaid
timeline
    title RED cybersecurity: from switched-off requirements to the CRA
    2014 : RED 2014/53/EU with Art. 3(3)(d)(e)(f) not yet active
    Oct 2021 : Delegated Regulation 2022/30 adopted (published Jan 2022)
    Oct 2023 : Amendment 2023/2444 moves application date to 1 Aug 2025
    Aug 2024 : EN 18031-1/-2/-3 finalised by CEN-CENELEC JTC 13
    28 Jan 2025 : EN 18031 cited in OJ with restrictions (Dec. 2025/138)
    1 Aug 2025 : RED DA applies to new products placed on the EU market
    16 Feb 2026 : Delegated Regulation 2026/339 repeals 2022/30 with effect from 11 Dec 2027
    11 Dec 2027 : CRA applies in full, RED DA no longer applies
```

## 3. The three essential requirements

| Article | Requirement (paraphrased) | Who it applies to (2022/30) | Main EN 18031 part |
|---|---|---|---|
| **3(3)(d)** | The equipment does not harm the network or its functioning, and does not misuse network resources causing unacceptable degradation of service | Radio equipment that can communicate over the internet, directly or via other equipment | **EN 18031-1** |
| **3(3)(e)** | The equipment includes safeguards to protect personal data and privacy of the user and subscriber | Internet-connected radio equipment that processes personal / traffic / location data; plus childcare equipment, toys, wearables (even if not internet-connected) | **EN 18031-2** |
| **3(3)(f)** | The equipment supports features that protect against fraud | Internet-connected radio equipment that enables the holder to transfer money, monetary value or virtual currency | **EN 18031-3** |

Exclusions: products already covered by sector law with their own cybersecurity rules are excluded from (e) and/or (f), including certain medical devices and IVDs, vehicle type-approval (Regulation (EU) 2019/2144), civil aviation equipment, and electronic road-toll systems. Check Article 1(3)-(4) of 2022/30 for the exact list. A telematics unit sold **as part of a type-approved vehicle** is therefore treated differently from the **same module sold standalone** or as aftermarket radio equipment.

## 4. Decision flow: does it apply and how do I show conformity?

```mermaid
flowchart TB
    A([Product]) --> B{"Radio equipment?<br/>(intentionally emits/receives radio waves)"}
    B -- no --> Z1["RED not applicable<br/>(CRA from Dec 2027)"]
    B -- yes --> C{"Placed on EU market<br/>between 1 Aug 2025 and 10 Dec 2027?"}
    C -- "after 11 Dec 2027" --> Z2["CRA applies instead<br/>(2022/30 repealed)"]
    C -- yes --> D{"Internet-connected<br/>(directly or via another device)?"}
    D -- yes --> D1["3(3)(d) applies"]
    D -- no --> E2{"Toy / childcare / wearable?"}
    D1 --> E{"Processes personal,<br/>traffic or location data?"}
    E -- yes --> E1["3(3)(e) applies<br/>(unless excluded sector)"]
    E2 -- yes --> E1
    E2 -- no --> Z3["Only traditional RED<br/>requirements (safety, EMC, spectrum)"]
    E --> F{"Transfers money /<br/>monetary value / virtual currency?"}
    E1 --> F
    F -- yes --> F1["3(3)(f) applies"]
    F -- no --> G
    F1 --> G{"Apply EN 18031 fully,<br/>respecting OJ restrictions?"}
    G -- "yes, no restricted option used" --> H["Module A: internal production control<br/>(self-declaration + technical file)"]
    G -- "no / restricted clause hit /<br/>partial application" --> I["Notified body:<br/>Module B (EU type examination) + C,<br/>or Module H (full QA)"]
    H --> J["EU Declaration of Conformity + CE mark"]
    I --> J
```

### Restrictions that force a notified body

The OJ citation restricts EN 18031 where the standard lets the manufacturer accept weak options. The best-known example: clauses **6.2.5.1 and 6.2.5.2** (authentication) allow a user to choose not to set a password; if your product relies on that option, the presumption of conformity is lost. Further restrictions concern parental / guardian access control for toys and childcare equipment (EN 18031-2) and specific clauses of EN 18031-3. In those cases, use a notified body (Module B+C or H).

## 5. EN 18031 mechanisms (what engineering must implement)

EN 18031 is organised as **security mechanisms**, each with requirements and a decision tree to show whether the requirement is met or not applicable.

| Mechanism | Meaning | Typical implementation in an embedded / automotive radio device |
|---|---|---|
| **ACM** Access control | Only authorised entities access security / network / privacy assets | Role-based access on diagnostic and management interfaces; no open debug ports |
| **AUM** Authentication | Authenticate entities before access; no universal default passwords; brute-force protection | Unique per-device credentials, rate limiting, certificate-based authentication |
| **SUM** Secure update | Update mechanism exists, updates are authentic and integrity-protected, automatic / timely | Signed images, secure boot verification, anti-rollback ([Secure flashing](../../03_Security-Architecture/Secure-Flashing/README.md)) |
| **SSM** Secure storage | Protect stored security, network and privacy assets | Keys in HSM / TEE / secure element, encrypted storage |
| **SCM** Secure communication | Protect confidentiality / integrity of communication | TLS 1.2/1.3, DTLS, authenticated Bluetooth pairing |
| **RLM** Resilience | Remain functional / recover under DoS | Rate limiting, watchdog, network stack hardening |
| **NMM** Network monitoring | (Network equipment) monitor for attacks | Mostly for routers / gateways |
| **TCM** Traffic control | (Network equipment) control traffic | Firewall rules |
| **CCK** Confidential cryptographic keys | Generate, store and use keys securely; no shared hard-coded secrets | Per-device keys, TRNG |
| **GEC** General equipment capabilities | Up-to-date software without known exploitable vulnerabilities, minimised exposed services, documented interfaces | SBOM + vulnerability scan, closed unused ports/services |
| **CRY** Cryptography | Best-practice algorithms and key sizes | AES-128+, SHA-256+, ECC P-256+, RSA-2048+ (per standard's guidance) |
| **LGM** Logging *(EN 18031-2/-3)* | Record security-relevant events | Persistent event log, protected |
| **DLM** Deletion *(EN 18031-2)* | User can delete personal data | Factory reset that really erases (incl. keys bound to the user) |
| **UNM** User notification *(EN 18031-2)* | Inform user of changes / data processing | App / HMI notifications |

## 6. Engineering flow for a product team

```mermaid
sequenceDiagram
    participant PM as Product / compliance
    participant SE as Security engineering
    participant DEV as Development
    participant NB as Notified body (if needed)
    PM->>PM: Classify: radio? internet? personal data? money? sector exclusion? (§4)
    PM->>SE: Applicable articles (d)/(e)/(f) → EN 18031 parts 1/2/3
    SE->>SE: Identify assets (security, network, privacy, financial) and interfaces
    SE->>SE: Walk each mechanism's decision tree (ACM … UNM), record "met / not applicable" with rationale
    SE->>DEV: Requirements: unique credentials, secure update, secure storage, TLS, logging, deletion
    DEV->>DEV: Implement + test (pen test, update tests, credential tests, fuzzing)
    SE->>PM: Check against OJ restrictions (e.g. optional password)
    alt EN 18031 fully applied, no restricted option
        PM->>PM: Module A: technical file + EU DoC
    else restricted option / partial standard / other method
        PM->>NB: Module B type examination (or H)
        NB-->>PM: EU type-examination certificate
    end
    PM->>PM: CE marking, DoC lists 2022/30 and EN 18031 parts
    Note over PM,SE: Until 11 Dec 2027: maintain. Plan CRA transition (support period, vulnerability reporting from 11 Sep 2026 already applies under CRA Art. 14)
```

## 7. RED DA vs CRA (why the transition matters)

| | RED DA (2022/30) | CRA (2024/2847) |
|---|---|---|
| Scope | Radio equipment only, certain classes | All products with digital elements (radio or not) |
| Requirements | Three essential requirements (d), (e), (f) | Annex I Part I (13 properties) + Part II (vulnerability handling) |
| Lifecycle obligations | At placing on market | Support period ≥ 5 years, updates, SBOM, vulnerability handling |
| Reporting | None specific | Actively exploited vulnerabilities and severe incidents to ENISA SRP (24 h / 72 h / 14 days or 1 month) |
| Standards | EN 18031-1/-2/-3 (with restrictions) | EN 40000 series and product-specific standards |
| Ends / starts | Repealed with effect from 11 Dec 2027 | Applies in full from 11 Dec 2027 |

Practical advice: build to EN 18031 now, but design the update, vulnerability-handling and SBOM processes to the CRA level so that the same product line passes both.

## 8. Automotive notes

- A vehicle type-approved under Regulation (EU) 2019/2144 (which brings in UN R155/R156) is excluded from parts of the RED DA; radio components **sold separately** (aftermarket telematics units, OBD dongles, wireless chargers) need case-by-case checks with your notified body.
- EV chargers with radio (Wi-Fi/LTE), OBD Bluetooth dongles and diagnostic tools are typical RED DA products and later CRA products.
- Secure boot, signed updates and per-device credentials from the [03_Security-Architecture](../../03_Security-Architecture/README.md) pages are reusable evidence for SUM, SSM, CCK and AUM.

## References

- [Delegated Regulation (EU) 2022/30 (EUR-Lex, with consolidated history)](https://eur-lex.europa.eu/legal-content/EN/ALL/?uri=CELEX:32022R0030)
- [Implementing Decision (EU) 2025/138 citing EN 18031 with restrictions](https://eur-lex.europa.eu/eli/dec_impl/2025/138/oj/eng)
- [Delegated Regulation (EU) 2026/339 repealing 2022/30 from 11 Dec 2027](https://eur-lex.europa.eu/legal-content/EN/TXT/?uri=CELEX:32026R0339)
- European Commission guidance on applying EN 18031 with the restrictions (published with the 2025 citation)
- EN 18031-1:2024, EN 18031-2:2024, EN 18031-3:2024 (CEN-CENELEC JTC 13; paid standards, named only)
