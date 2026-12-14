# CRA: frequently asked questions

[← CRA overview](README.md) · [What you need to implement](01-Implementation.md)

> [!WARNING]
> **Heads-up: how this content was made.** Questions and answers **paraphrased** from public sources: the **European Commission** FAQ (Dec 2025) and guidance (C/2026/6013), the **ENISA** Single Reporting Platform FAQ, **chip-vendor** CRA pages (NXP, STMicroelectronics, Infineon, Microchip, Nordic), and **automotive** industry and law-firm analyses, compiled **with the help of Claude** on 14 Dec 2026. Each answer names its source; read the original before acting. Commission guidance is not legally binding. Not legal advice.

## A. Scope and timing (Commission FAQ and guidance)

| # | Question | Short answer | Source |
|---|---|---|---|
| A1 | When do the obligations apply? | Reporting from **11 Sep 2026**; everything else from **11 Dec 2027**; rules for notified bodies from 11 Jun 2026 | Regulation Art. 71; Commission guidance |
| A2 | Does reporting also cover products sold **before** Dec 2027? | **Yes.** Article 14 reporting applies to all products with digital elements on the market, including those placed earlier | Regulation Art. 69(3) |
| A3 | Do products placed on the market before 11 Dec 2027 have to be redesigned? | No, unless they are **substantially modified** afterwards; the essential requirements apply to products placed on the market from that date | Regulation Art. 69(2); guidance on "placing on the market" |
| A4 | When is standalone software "placed on the market"? | When manufacturing is complete and it is supplied for the first time for distribution or use in the EU | Commission guidance (as summarised by Orrick) |
| A5 | What counts as a "data connection"? | More than mere transmission of bits: the data must be deliberately encoded as information and decodable at the destination | Commission guidance |
| A6 | Is cloud / SaaS in scope? | Only **remote data processing** without which the product can't perform a function is part of the product; other services are out of scope (NIS2 may apply) | Regulation Art. 3(2); guidance on remote data processing |
| A7 | Is open-source software in scope? | Not when developed or supplied outside a commercial activity; organisations that systematically support commercial-use OSS can be **stewards** with lighter duties; companies that monetise OSS are manufacturers | Regulation Art. 3, 24; guidance on FOSS |
| A8 | Does a **software update** make it a new product? | Only if it is a **substantial modification** (changes intended purpose or increases risk beyond the original assessment); security patches normally don't | Guidance chapter 4.3 |
| A9 | Are **spare parts** covered? | Identical replacements manufactured to the same specification are excluded; others are not | Regulation Art. 2(6); guidance chapter 4.2 |
| A10 | How long must the **support period** be? | At least **5 years**, unless the product is expected to be used for less; it should reflect how long users expect to use it | Regulation Art. 13(8); guidance on support periods |
| A11 | Does the CRA replace the **RED** cybersecurity delegated act (EN 18031)? | For radio equipment, the CRA takes over cybersecurity from **December 2027**; RED delegated act rules apply until then | NXP CRA presentation (Jan 2026); Commission |
| A12 | Is the guidance binding? | No. It is the Commission's interpretation; only the Court of Justice gives an authoritative interpretation, so document your own reasoning | Commission guidance; industry commentary |

## B. Reporting (ENISA Single Reporting Platform FAQ)

| # | Question | Short answer | Source |
|---|---|---|---|
| B1 | Where do I report? | Only through ENISA's **Single Reporting Platform (SRP)**: https://portal.cra-srp.enisa.europa.eu/ | ENISA SRP page; Irish NCSC |
| B2 | Who receives the report? | The SRP routes it to the **CSIRT designated as coordinator** in the Member State of your main establishment, and to ENISA, at the same time | ENISA; Irish NCSC |
| B3 | What must be reported? | **Actively exploited vulnerabilities** and **severe incidents** that affect the security of your product, not every bug | Regulation Art. 14 |
| B4 | Deadlines? | 24 h early warning → 72 h notification → final report (14 days after a fix for vulnerabilities, 1 month for incidents) | Regulation Art. 14 |
| B5 | Can I report voluntarily (e.g. a vulnerability not yet exploited)? | Yes; the SRP added voluntary reporting after 11 Sep 2026 | ENISA SRP FAQ |
| B6 | What if the SRP is down? | National CSIRTs publish an emergency fallback (e.g. the Irish NCSC "SRP offline only" protocol) | Irish NCSC CRA page |
| B7 | Do I also have to tell users? | Yes, inform impacted users about the vulnerability or incident and mitigations, in a structured, machine-readable format where appropriate | Regulation Art. 14(8) |
| B8 | Does CRA reporting replace NIS2, GDPR or DORA reporting? | No, they run in parallel where each applies | Commission guidance; law-firm commentary |

## C. Questions customers ask chip and component vendors

These are the questions semiconductor vendors answer on their CRA portals and in their FAQ documents (NXP, STMicroelectronics, Infineon, Microchip, Nordic):

| # | Question | Typical answer | Where |
|---|---|---|---|
| C1 | "Is your MCU CRA-compliant, so my product is compliant?" | **No such shortcut.** The final product's manufacturer must assess the whole product. A chip vendor can supply evidence (secure boot, crypto, certifications, PSIRT) that makes your assessment easier | NXP CRA FAQ document; ST CRA page; Infineon |
| C2 | "Is the chip itself under the CRA?" | Yes when sold as a separate product; MCUs/microprocessors with security functionality are listed as **important class I**, tamper-resistant ones as **class II**, secure elements as **critical** | Regulation Annex III/IV; vendor pages |
| C3 | "Will you give me an SBOM for your SDK, firmware and libraries?" | Vendors are moving to provide SBOMs for software they ship (SDKs, secure firmware, middleware) | Vendor CRA pages |
| C4 | "Do you have a PSIRT and CVD process? How do you tell us about vulnerabilities?" | Yes; vendors publish PSIRT contacts and advisories, and stress that reporting duties started on 11 Sep 2026 across the supply chain | NXP PSIRT blog (11 Sep 2026) |
| C5 | "How long will you support security updates for this part/SDK?" | Vendors publish software security / maintenance policies so you can set your own support period | ST "STM32 software security policies Q&A"; vendor portals |
| C6 | "Which features help me meet Annex I?" | Secure boot and firmware update, hardware crypto and key storage, TrustZone/isolation, secure debug, device identity/attestation, lifecycle management, PQC-ready crypto | ST (STM32Trust), Infineon (PQC-capable MCUs), Nordic (nRF Cloud lifecycle/FOTA), Microchip, NXP |
| C7 | "Do certifications (PSA Certified, SESIP, Common Criteria, IEC 62443) count?" | They are good **evidence**; EUCC certification can be used for some classes; others are not automatically recognised as CRA conformity | Vendor pages; Regulation Art. 27 |
| C8 | "What about radio products sold today?" | RED delegated act (EN 18031) applies now; the CRA replaces it in Dec 2027 | ST, NXP |

## D. Automotive questions

| # | Question | Short answer | Source |
|---|---|---|---|
| D1 | Are cars under the CRA? | **No.** Products to which Regulation (EU) 2019/2144 (vehicle type approval, which makes UN R155/R156 mandatory) applies are excluded | Regulation Art. 2(2)(c); Council document ST-12435-2025 |
| D2 | Are **suppliers' ECUs** excluded too? | Only to the extent 2019/2144 applies to them; the Commission guidance (section 9.3.1) addresses the interplay. Products not covered by type approval fall under the CRA, so suppliers must decide product by product | Commission guidance 9.3.1; Finite State; UL |
| D3 | Which automotive products are typically **in scope**? | Aftermarket devices (OBD-II dongles, dashcams, retrofit telematics), **EV charging equipment**, standalone **diagnostic tools**, companion apps, products sold separately to connect to the car | Automotive IQ; Finite State |
| D4 | Is an **original-equipment spare ECU** in scope? | Identical spare parts made to the same specification are excluded | Regulation Art. 2(6) |
| D5 | How do diagnostic-tool makers prove security to OEMs? | Delegated Regulation (EU) 2026/699 lets vehicle makers authenticate diagnostic tools and verify they meet relevant cybersecurity requirements | Reg. (EU) 2026/699 |
| D6 | Can we reuse our R155 CSMS / ISO/SAE 21434 process? | Largely yes for method (TARA, vulnerability management, monitoring); but CRA adds **CE marking, 24 h reporting to ENISA, public advisories, SBOM, a declared support period** | UL; VDA position paper |
| D7 | Does the industry want a single regime? | Yes: VDA asked for streamlined rules so that the whole automotive supply chain is not regulated twice | VDA position (Sept 2023) |

## E. Practical "gotchas" raised in vendor and industry discussions

1. **Reporting started before the product rules**: many teams only planned for December 2027.
2. **"Actively exploited"** needs an internal definition and evidence; decide who declares it and who presses "submit" within 24 h.
3. **Notified-body capacity** will be tight for class I/II products in 2027: book early.
4. **Harmonised standards are late** (EN 40000-1-3 vulnerability handling missed its Nov 2026 deadline), so plan to show conformity directly against Annex I, using existing standards as evidence.
5. **Support period ≥ 5 years** drives costs: plan long-term maintenance of open-source components (Linux kernel LTS, Yocto LTS, Android).
6. **SBOM is required in the technical file**, even if not published; generate it from the build, not by hand.
7. **Substantial modification** analysis is needed for big feature updates delivered OTA.
8. **Components**: due diligence on every third-party/open-source part, plus reporting vulnerabilities upstream.

## References

- Commission guidance C/2026/6013: https://eur-lex.europa.eu/eli/C/2026/6013 · announcement (27 Jul 2026): https://digital-strategy.ec.europa.eu/en/library/commission-publishes-new-guidance-support-timely-cyber-resilience-act-implementation
- Orrick summary of the guidance: https://www.orrick.com/en/Insights/2026/09/EU-Cyber-Resilience-Act-New-Guidance-Clarifies-Scope-Reporting
- ENISA SRP: https://www.enisa.europa.eu/cra-srp/ · SRP FAQ: https://www.enisa.europa.eu/topics/product-security/single-reporting-platform-srp/frequently-asked-questions
- Irish NCSC CRA page: https://ncsc.gov.ie/cra/
- NXP CRA hub and FAQ: https://www.nxp.com/CRA · NXP PSIRT and CRA reporting (11 Sep 2026): https://www.nxp.com/company/about-nxp/smarter-world-blog/BL-CRA-NXP-PSIRT-SUPPORTS-VULNERABILITY
- STMicroelectronics CRA page: https://www.st.com/content/st_com/en/about/security-and-privacy/cyber-resilience-act.html
- Infineon CRA: https://reply.infineon.com/eu-cra-contact-us · Microchip CRA (Mouser): https://www.mouser.in/en/new/microchip/microchip-cyber-resilience-act/
- Automotive: Automotive IQ, https://www.automotive-iq.com/cybersecurity/articles/article-22c-exempts-your-vehicle-from-the-eu-cyber-resilience-act-it-doesnt-exempt-what-you-bolted-to-it · Finite State, https://finitestate.io/blog/cra-automotive-suppliers-product-scope · UL, https://www.ul.com/sis/blog/eu-cyber-resilience-act-implications-automotive-industry · VDA position: https://www.vda.de/dam/jcr:3830443e-1783-4cfb-88d9-818324db4fd5/Position%20Cyber%20Resilience%20Act%20Stand%20September%202023.pdf
- Council document on vehicle exclusion: https://data.consilium.europa.eu/doc/document/ST-12435-2025-INIT/en/pdf · Delegated Regulation (EU) 2026/699: https://eur-lex.europa.eu/eli/reg_del/2026/699/oj/eng
