# Standards: cybersecurity and safety standards for automotive and embedded products

> [!WARNING]
> **Heads-up: how this content was made.** Compiled from **publicly available information** about each standard (publisher pages, public summaries) **with the help of Claude** (Anthropic's AI assistant), status 14 Dec 2026. Standard texts (ISO, IEC, SAE, CEN) are **copyrighted and paid**: this page only names them and explains their purpose in our own words. Check the publisher for current editions.

**Standard vs regulation:** standards explain **how** to do something well; regulations ([20_Regulatory](../20_Regulatory/README.md)) say **what is legally required**. A regulation often points to standards (e.g. UN R155 → ISO/SAE 21434; CRA → EN 40000 series).

## Map

```mermaid
flowchart TB
    subgraph AUTO["Automotive"]
        A1["ISO/SAE 21434<br/>cybersecurity engineering"]
        A2["ISO 24089<br/>software update engineering"]
        A3["ISO 26262<br/>functional safety"]
        A4["ISO 21448 SOTIF<br/>safety of intended function"]
        A5["ISO/PAS 8800<br/>AI safety in vehicles"]
        A6["AUTOSAR (SecOC, Crypto, IdsM)"]
    end
    subgraph IND["Industrial / IoT / products"]
        I1["IEC 62443<br/>industrial automation security"]
        I2["ETSI EN 303 645<br/>consumer IoT"]
        I3["EN 18031<br/>RED cybersecurity"]
        I4["EN 40000 series<br/>CRA horizontal standards"]
    end
    subgraph EVAL["Evaluation and certification"]
        E1["Common Criteria ISO/IEC 15408 / EUCC"]
        E2["SESIP, PSA Certified"]
        E3["FIPS 140-3 / ISO/IEC 19790"]
    end
    subgraph ORG["Organisation and process"]
        O1["ISO/IEC 27001<br/>ISMS"]
        O2["ISO/IEC 29147 / 30111<br/>vulnerability disclosure and handling"]
        O3["NIST SSDF, CSF"]
    end
    subgraph CODE["Code and crypto"]
        C1["MISRA, CERT"]
        C2["NIST FIPS 203/204/205 (PQC)"]
    end
```

## Standards list

| Area | Standard | What it is for | Used by regulation | In this repo |
|---|---|---|---|---|
| Automotive security | **ISO/SAE 21434** (2021) | Cybersecurity engineering across the vehicle lifecycle: TARA, goals, requirements, verification, operations | UN R155 (de-facto method) | [IVI security](../17_Automotive-IVI-Unit/03-Security.md), [best practices](../17_Automotive-IVI-Unit/06-Best-Practices.md) |
| Automotive updates | **ISO 24089** (2023) | Software update engineering (organisation, project, vehicle and infrastructure) | UN R156 | [OTA](../17_Automotive-IVI-Unit/02-OTA.md) |
| Functional safety | **ISO 26262** (2018) | Safety lifecycle, ASIL A–D, hardware and software safety | Type approval practice | [IVI architecture](../17_Automotive-IVI-Unit/01-Architecture.md) |
| Safety of intended functionality | **ISO 21448** (SOTIF, 2022) | Hazards from performance limits (sensors, ADAS) without faults | ADAS approval practice | – |
| AI safety | **ISO/PAS 8800** (2024) | Safety of AI/ML in road vehicles | – | [AI agents](../11_AI-Agents/README.md) |
| Automotive SW architecture | **AUTOSAR** Classic / Adaptive (SecOC, Crypto Stack, IdsM, UCM) | Standard ECU software incl. security modules | – | [AUTOSAR](../05_Operating-System/AUTOSAR/), [SecOC flow](../06_Cryptography/docs/08-flow-diagrams.md#autosar-secoc) |
| Diagnostics | **ISO 14229** (UDS), **ISO 13400** (DoIP) | Diagnostic services incl. 0x27 security access and 0x29 authentication | – | [Security Architecture](../03_Security-Architecture/README.md) |
| Industrial / IoT | **IEC 62443** (-4-1 secure development, -4-2 component requirements, -3-3 system) | Security levels SL1–4, secure development lifecycle | NIS2, CRA evidence | – |
| Consumer IoT | **ETSI EN 303 645** | 13 baseline provisions (no default passwords, updates, disclosure…) | UK PSTI, CRA evidence | – |
| Radio | **EN 18031-1/-2/-3** | RED delegated act cybersecurity | RED (until Dec 2027) | [Regulatory](../20_Regulatory/README.md) |
| CRA horizontal | **EN 40000-1-1** (vocabulary), **-1-2** (risk management, lifecycle), **-1-3** (vulnerability handling) | First CRA harmonised standards; -1-1 and -1-2 published Nov 2026, -1-3 delayed | CRA | [CRA implementation](../20_Regulatory/CRA/01-Implementation.md#6-conformity-assessment-and-standards) |
| Security evaluation | **ISO/IEC 15408** Common Criteria, **EUCC** scheme | Evaluated assurance (EAL / AVA_VAN) for chips, OS, devices | CRA (critical products), EU certification | [Hardware attacks](../18_SoC-Hardware-Attacks/03-Papers-and-Study.md#standards-that-rate-hardware-attack-resistance) |
| IoT / MCU certification | **SESIP** (EN 17927), **PSA Certified** | Lightweight evaluation of IoT platforms and MCUs | CRA evidence | – |
| Crypto modules | **FIPS 140-3** / **ISO/IEC 19790** | Cryptographic module security levels 1–4 | US federal; HSM procurement | [NIST](../16_NIST-Cybersecurity/README.md) |
| Vehicle HSM profiles | **EVITA** (research spec), **SHE** | HSM levels full / medium / light | – | [EVITA comparison](../04_Hardware-Security-Module/Hardware-Deep-Dive/README.md#5a-evita-full-medium-and-light) |
| ISMS | **ISO/IEC 27001** (2022), TISAX (automotive) | Organisation-level information security | NIS2, OEM supplier requirements | – |
| Vulnerability handling | **ISO/IEC 29147** (disclosure), **ISO/IEC 30111** (handling), CSAF, VEX | PSIRT processes and advisory formats | CRA Annex I Part II | [CRA implementation](../20_Regulatory/CRA/01-Implementation.md) |
| Secure development | **NIST SP 800-218** (SSDF), **IEC 62443-4-1** | Secure software development practices | US federal, CRA evidence | [NIST](../16_NIST-Cybersecurity/README.md) |
| Coding | **MISRA C/C++**, **SEI CERT C/C++**, ISO/IEC TS 17961 | Safe and secure code | ISO 26262 (coding guidelines) | [Coding Rules](../10_Coding-Rules/README.md) |
| Post-quantum crypto | **FIPS 203/204/205**, NIST IR 8547 | ML-KEM, ML-DSA, SLH-DSA; migration timeline | – | [NIST](../16_NIST-Cybersecurity/README.md), [Cryptography](../06_Cryptography/) |
| OTA security | **Uptane** (IEEE-ISTO 6100) | Secure OTA framework | R156 practice | [OTA](../17_Automotive-IVI-Unit/02-OTA.md) |

## Which standards to learn first (automotive security engineer)

| Order | Standard | Why |
|---|---|---|
| 1 | ISO/SAE 21434 | The core method for every automotive security job (TARA) |
| 2 | ISO 14229 UDS + AUTOSAR SecOC / Crypto | Day-to-day ECU security features |
| 3 | ISO 26262 (basics) | Security and safety must be co-engineered |
| 4 | ISO 24089 + Uptane | OTA is everywhere |
| 5 | IEC 62443-4-1/-4-2 + EN 40000 series | Needed as soon as products leave the vehicle (CRA) |
| 6 | Common Criteria / SESIP / FIPS 140-3 | To read chip and HSM certificates correctly |

## Related

- [Regulatory (20_Regulatory)](../20_Regulatory/README.md) · [CRA](../20_Regulatory/CRA/README.md) · [NIST publications](../16_NIST-Cybersecurity/README.md) · [Coding rules](../10_Coding-Rules/README.md)
