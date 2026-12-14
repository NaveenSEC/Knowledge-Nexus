# EU Cyber Resilience Act (CRA): Regulation (EU) 2024/2847

[← Regulatory](../README.md) · [What you need to implement](01-Implementation.md) · [FAQ from the Commission, ENISA, vendors and automotive](02-FAQ.md)

> [!WARNING]
> **Heads-up: how this content was made.** Summarised from the **official regulation text** (EUR-Lex), the **Commission's guidance** (adopted 27 July 2026, published in the Official Journal as C/2026/6013 on 17 Nov 2026), **ENISA** Single Reporting Platform pages, CEN-CENELEC standard announcements, and vendor/industry pages, **with the help of Claude** (Anthropic's AI assistant). Status checked on **14 Dec 2026**. This is not legal advice: the regulation text is the only binding source, and only the Court of Justice can interpret it authoritatively.

## In one paragraph

The CRA is an EU **product law** for cybersecurity: every **product with digital elements** (hardware or software that can connect to a device or network) placed on the EU market must meet **essential cybersecurity requirements** (Annex I) for its whole life, carry a **CE mark** for cybersecurity, and its manufacturer must handle vulnerabilities, ship security updates for a declared **support period** (normally at least 5 years), and **report actively exploited vulnerabilities and severe incidents** to ENISA's platform within **24 hours**.

## Timeline

```mermaid
timeline
    title CRA milestones
    10 Dec 2024 : Regulation enters into force
    Dec 2025 : First Commission FAQ
    3 Mar 2026 : Draft Commission guidance for consultation
    11 Jun 2026 : Rules on notifying conformity assessment bodies apply
    27 Jul 2026 : Commission guidance adopted (OJ C/2026/6013, 17 Nov 2026)
    11 Sep 2026 : Reporting obligations (Art. 14) apply, ENISA Single Reporting Platform live
    Nov 2026 : EN 40000-1-1 and EN 40000-1-2 published, EN 40000-1-3 (vulnerability handling) still pending
    11 Dec 2027 : All obligations apply, CE marking under the CRA
```

**Now (Dec 2026):** reporting is **already mandatory**. ENISA reports that its platform became operational on 11 September 2026, the day Article 14 started to apply, and was upgraded to version 1.2.1 on 20 October 2026. The full product requirements apply from **11 December 2027**.

## Is my product in scope?

```mermaid
flowchart TB
    A{"Hardware or software product<br/>with a data connection to a device or network?"} -- "no" --> OUT1["Not in CRA scope"]
    A -- "yes" --> B{"Covered by excluded sector law?<br/>medical devices (2017/745, 2017/746),<br/>motor vehicles (2019/2144), aviation, marine,<br/>national security / defence"}
    B -- "yes" --> OUT2["Excluded: that sector law applies<br/>(cars: UN R155/R156)"]
    B -- "no" --> C{"Identical spare part made to the same spec?"}
    C -- "yes" --> OUT3["Excluded (Art. 2(6))"]
    C -- "no" --> D{"Pure SaaS / remote service<br/>not needed for a product's function?"}
    D -- "yes" --> OUT4["Not a product (maybe NIS2)"]
    D -- "no" --> E{"Free open-source software<br/>not monetised?"}
    E -- "yes" --> OUT5["Out of scope (stewards have light duties)"]
    E -- "no" --> F["IN SCOPE: classify it"]
    F --> G{"Listed in Annex III / IV?"}
    G -- "no" --> DEF["Default (~90 % of products):<br/>self-assessment (module A)"]
    G -- "Annex III class I" --> C1["Important class I<br/>module A only if harmonised standards fully applied,<br/>else third party (B+C or H)"]
    G -- "Annex III class II" --> C2["Important class II<br/>third party (B+C, H) or EUCC"]
    G -- "Annex IV" --> C3["Critical<br/>EUCC certification where required"]
```

### Product classes most relevant to your work

| Class | Examples (Annex III / IV, simplified) | Relevance |
|---|---|---|
| **Default** | Most IoT devices, apps, sensors, simple controllers | Self-assessment against Annex I |
| **Important class I** | Operating systems, boot managers, network interfaces, routers/modems, VPN, password managers, smart-home security devices, **microcontrollers and microprocessors with security-related functionalities**, ASICs/FPGAs with security functions | Your MCUs/SoCs with HSM, secure boot, TrustZone sold as components |
| **Important class II** | Hypervisors and container runtimes, firewalls and intrusion detection/prevention systems, **tamper-resistant microprocessors and microcontrollers** | Hypervisors (QNX Hypervisor, Gunyah), tamper-resistant secure MCUs |
| **Critical (Annex IV)** | Hardware devices with security boxes, smart-meter gateways, **smartcards and secure elements** | Secure elements, HSM-class devices |

The Commission has adopted technical descriptions of these categories in an implementing act (Art. 7(4)): check EUR-Lex for your exact category.

## Who has which role

| Role | Main duties |
|---|---|
| **Manufacturer** (incl. anyone who puts their name on it) | Meet Annex I, risk assessment, technical documentation, conformity assessment, CE mark, support period, vulnerability handling, **reporting** |
| **Importer** | Only place compliant products on the market; check CE mark and documentation |
| **Distributor** | Check CE mark and documents; act on non-compliance |
| **Open-source software steward** | Cybersecurity policy, cooperation with authorities, limited reporting |
| **Anyone substantially modifying** a product | Becomes the manufacturer for the modified product |

## Penalties

Up to **€15 million or 2.5 %** of worldwide annual turnover for breaching the essential requirements or the obligations in Articles 13–14; up to €10 million / 2 % for other obligations; up to €5 million / 1 % for supplying incorrect or misleading information.

## Pages

| Page | Content |
|---|---|
| [What you need to implement](01-Implementation.md) | Every requirement turned into tasks: Annex I Part I (product) and Part II (vulnerability handling), reporting, documentation, conformity assessment, standards, a 12-month plan, and how it maps to an embedded/automotive product |
| [FAQ](02-FAQ.md) | Questions answered by the Commission, ENISA, chip vendors (NXP, ST, Infineon, Microchip, Nordic) and the automotive industry |

## References

- Regulation (EU) 2024/2847 (consolidated text): https://eur-lex.europa.eu/eli/reg/2024/2847/oj
- Commission guidance C/2026/6013 (OJ, 17 Nov 2026): https://eur-lex.europa.eu/eli/C/2026/6013
- Commission CRA pages: https://digital-strategy.ec.europa.eu/en/policies/cyber-resilience-act · reporting: https://digital-strategy.ec.europa.eu/en/policies/cra-reporting
- ENISA Single Reporting Platform: https://www.enisa.europa.eu/cra-srp/ · SRP FAQ: https://www.enisa.europa.eu/topics/product-security/single-reporting-platform-srp/frequently-asked-questions
