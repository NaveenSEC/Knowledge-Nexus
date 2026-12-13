# NIST cybersecurity publications: list, status and key takeaways

[← Knowledge-Nexus](../README.md) · Related: [Cryptography](../06_Cryptography/) · [HSM / SHE](../04_Hardware-Security-Module/) · [New Trends](../14_New-Trends/)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

NIST (the US National Institute of Standards and Technology) publishes the cryptography standards and security guidelines that most of the world's products and other standards build on. For example, when ST says the STM32U585's random number generator follows **NIST SP 800-90B**, that's a claim you can check against the document listed here.

**Status in this page: as of 13 December 2026.** NIST revises often; always confirm the current version at csrc.nist.gov.

![How NIST cybersecurity publications fit together](NIST_Cybersecurity_Map.png)

## How to read NIST document names

| Prefix | What it is | Binding? |
|---|---|---|
| **FIPS** (Federal Information Processing Standard) | Formal standards, mostly cryptographic algorithms and module validation | Mandatory for US federal systems; widely required by industry |
| **SP 800-xx** (Special Publication, 800 series) | Guidelines and recommendations: how to use algorithms, manage keys, run security programs | Federal agencies follow them; others adopt them as best practice |
| **IR / NISTIR** (Internal Report) | Reports, profiles, transition plans, research results | Informational, but often turned into policy (e.g. IR 8547) |
| **CSWP** (Cybersecurity White Paper) | Frameworks such as CSF 2.0 | Voluntary |
| **AI 100-x / 600-x** | AI risk publications | Voluntary |
| **Rev. / r** | Revision number (e.g. SP 800-61r3 = Revision 3) | |
| **ipd / fpd** | Initial / final public **draft**: not yet final | Don't build compliance on a draft |

## Contents

| Group | Count |
|---|---|
| [A. Post-quantum cryptography](#a-post-quantum-cryptography) | 9 |
| [B. Symmetric crypto, hashes, MACs](#b-symmetric-cryptography-hashes-and-macs) | 12 |
| [C. Public-key crypto, key establishment, transitions](#c-public-key-cryptography-key-establishment-and-transitions) | 8 |
| [D. Random numbers](#d-random-number-generation) | 4 |
| [E. Keys and crypto modules](#e-key-management-and-cryptographic-modules) | 4 |
| [F. Firmware, embedded, IoT, OT](#f-firmware-embedded-iot-and-ot) | 6 |
| [G. Frameworks and risk management](#g-frameworks-and-risk-management) | 9 |
| [H. Software, identity, operations](#h-software-identity-and-operations) | 7 |
| [I. AI security](#i-ai-security) | 4 |

Status: ✅ final · 📝 draft · 🔄 being revised (final version still valid)

## A. Post-quantum cryptography

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 1 | **FIPS 203** | ML-KEM (Kyber) | ✅ Aug 2024 | The main post-quantum **key encapsulation** standard. Parameter sets ML-KEM-512/768/1024; ML-KEM-768 is the usual default. Replaces RSA/ECDH key exchange, usually first in **hybrid** with X25519/ECDH | [Crypto lab 09](../06_Cryptography/labs/09_post_quantum.py), [ML-KEM notes](../06_Cryptography/docs/03-post-quantum/ml-kem.md), TLS 1.3 hybrid |
| 2 | **FIPS 204** | ML-DSA (Dilithium) | ✅ Aug 2024 | The main post-quantum **signature** standard. Larger signatures and keys than ECDSA (kilobytes). The default choice for firmware and certificate signing | [PQ signatures](../06_Cryptography/docs/03-post-quantum/pq-signatures.md), secure boot of future ECUs |
| 3 | **FIPS 205** | SLH-DSA (SPHINCS+) | ✅ Aug 2024 | **Hash-based** signature: security rests only on hash functions (very conservative), but signatures are large and signing is slow. Good backup if lattices are ever broken | Long-lived roots of trust |
| 4 | **FIPS 206** (draft) | FN-DSA (Falcon) | 📝 Draft (submitted for approval Aug 2025; final expected late 2026–2027) | Smallest PQ signatures and keys, but needs floating-point arithmetic, which makes constant-time, side-channel-safe implementation hard. **Test only** until final | Bandwidth-limited links (e.g. V2X, CAN-FD) later |
| 5 | **FIPS 207** (planned) | HQC-KEM | 📝 Draft in preparation; final expected 2027 | Code-based KEM, a **backup** to ML-KEM built on different mathematics. Bigger keys and ciphertexts | Algorithm agility planning |
| 6 | **SP 800-227** | Recommendations for KEMs | ✅ Sep 2025 | How to use any KEM safely: definitions, key confirmation, proof of possession, and **combining** a classical and a PQ KEM into one hybrid secret | Hybrid key exchange design |
| 7 | **SP 800-208** | Stateful hash-based signatures (LMS, XMSS) | ✅ 2020 | Quantum-safe signatures you can use **today** for firmware signing. ⚠ They're **stateful**: reusing a one-time key index breaks security, so the signer (an HSM) must never lose its counter | PQ-safe secure boot / OTA signing |
| 8 | **SP 800-230** (draft) | Extra SLH-DSA parameter sets | 📝 ipd Apr 2026 | Smaller/faster SLH-DSA variants for uses with a **limited number of signatures** (such as firmware signing keys) | Firmware signing |
| 9 | **IR 8547** | Transition to PQC standards | ✅ **Final Oct 2026** | The **timeline**: quantum-vulnerable public-key algorithms (RSA, ECDSA, EdDSA, ECDH, DH) are **deprecated after 2030 and disallowed after 2035**, whatever the key size. Start inventory and migration now; transitions historically take 10–20 years | Every product with a 10+ year life: cars, ECUs, HSM key ceremonies |

## B. Symmetric cryptography, hashes and MACs

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 10 | **FIPS 197** | AES | ✅ 2001 (updated 2023) | The block cipher (128-bit block; 128/192/256-bit keys). Not affected by quantum computers in a practical sense: AES-128 is still fine; AES-256 for long-term margin | Everywhere; STM32U585 AES unit, SHE |
| 11 | **SP 800-38A** | Modes: ECB, CBC, CFB, OFB, CTR | ✅ 2001 | **ECB** leaks patterns, never use it for data. **CBC** needs an unpredictable IV and padding (padding-oracle risk); **CTR** needs a unique counter | [Lab 01](../06_Cryptography/labs/01_aes_modes.py), [lab 03 padding oracle](../06_Cryptography/labs/03_cbc_padding_oracle.py) |
| 12 | **SP 800-38B** | CMAC | ✅ 2005 | Block-cipher MAC. The basis of **AUTOSAR SecOC** and **SHE** key-update (M1–M5) authentication. Truncated MACs need freshness values against replay | [Lab 04 CMAC/SecOC](../06_Cryptography/labs/04_cmac_secoc.py), [SHE](../04_Hardware-Security-Module/SHE/) |
| 13 | **SP 800-38C** | CCM | ✅ 2004 | Authenticated encryption (CTR + CBC-MAC). Common in constrained radios (BLE, Zigbee, 802.15.4) | IoT radios |
| 14 | **SP 800-38D** | GCM / GMAC | ✅ 2007 (revision planned) | Fast authenticated encryption. **A repeated nonce under the same key is catastrophic**: it breaks confidentiality and lets attackers forge tags | [Lab 02 nonce reuse](../06_Cryptography/labs/02_aead_and_nonce_reuse.py), TLS, storage |
| 15 | **SP 800-38E** | XTS-AES | ✅ 2010 | Disk/storage encryption mode (confidentiality only, no integrity) | eMMC/UFS encryption, Android/Linux storage |
| 16 | **SP 800-38F** | Key wrap (KW, KWP) | ✅ 2012 | How to encrypt keys with keys (deterministic, integrity-protected) | HSM key export/import, key ladders |
| 17 | **FIPS 180-4** | SHA-1, SHA-2 | ✅ 2015 (SHA-1 being removed) | Use **SHA-256/384/512**. SHA-2 (except with special constructions) is vulnerable to **length extension**, so use HMAC, not `H(key‖msg)` | [Lab 05 hash/HMAC/KDF](../06_Cryptography/labs/05_hash_hmac_kdf.py) |
| 18 | **FIPS 202** | SHA-3, SHAKE | ✅ 2015 | Sponge construction, no length extension. SHAKE128/256 are extendable-output functions used inside ML-KEM and ML-DSA | PQC internals |
| 19 | **FIPS 198-1** | HMAC | ✅ 2008 | The standard keyed hash MAC; secure with SHA-2 or SHA-3 | Message authentication, KDFs |
| 20 | **SP 800-185** | cSHAKE, KMAC, TupleHash | ✅ 2016 | SHA-3-based MAC (KMAC) and domain-separated hashing | Modern protocol design |
| 21 | **SP 800-232** | Ascon lightweight crypto | ✅ Aug 2025 | AEAD, hash and XOF designed for **small devices** (Ascon-AEAD128, Ascon-Hash256, Ascon-XOF128, Ascon-CXOF128). Smaller and cheaper than AES-GCM in software on tiny MCUs | Sensors, small ECUs, IoT nodes |

## C. Public-key cryptography, key establishment and transitions

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 22 | **FIPS 186-5** | Digital Signature Standard | ✅ 2023 | RSA, ECDSA and **EdDSA (Ed25519/Ed448)**. Classic DSA no longer approved for new signatures. ECDSA needs a fresh secret nonce per signature, **or use deterministic ECDSA**: a repeated nonce leaks the private key | [Lab 08 signatures (nonce reuse)](../06_Cryptography/labs/08_signatures.py), secure boot |
| 23 | **SP 800-186** | Elliptic curves for government use | ✅ 2023 | Approved curves: P-256/384/521, Curve25519/448 (Edwards and Montgomery forms) | [ECC notes](../06_Cryptography/docs/02-asymmetric/ecc.md) |
| 24 | **SP 800-56A Rev. 3** | Key agreement with (EC)DH | ✅ 2018 | How to do ECDH/DH correctly: validate public keys, then derive keys with an approved KDF; never use the raw shared secret as a key | [Lab 07 key exchange](../06_Cryptography/labs/07_key_exchange.py) |
| 25 | **SP 800-56B Rev. 2** | Key establishment with RSA | ✅ 2019 | RSA-OAEP / RSA-KEM rules; no PKCS#1 v1.5 encryption for new designs (padding oracles) | [Lab 06 RSA](../06_Cryptography/labs/06_rsa.py) |
| 26 | **SP 800-56C Rev. 2** | Key derivation after key agreement | ✅ 2020 | One-step and HKDF-style extract-and-expand from a shared secret | TLS, SecOC key derivation |
| 27 | **SP 800-108 Rev. 1** | KDFs using PRFs | ✅ 2022 (update 2024) | Counter/feedback/pipeline KDFs (HMAC or CMAC based) for deriving many keys from one master key | ECU key hierarchies |
| 28 | **SP 800-132** | PBKDF2 | ✅ 2010 | Deriving keys from passwords with salt and many iterations. For new password hashing, memory-hard functions are preferred outside NIST | Device passwords, backups |
| 29 | **SP 800-131A** | Transitioning algorithms and key lengths | ✅ Rev. 2 (2019); 🔄 Rev. 3 draft (Oct 2024) | Which algorithms are acceptable, deprecated or disallowed, and when. The Rev. 3 draft raises the minimum security strength **from 112 to 128 bits after 2030**, retires SHA-1 by the end of 2030, and disallows **ECB for encrypting data** | Algorithm choice for products shipping today |

## D. Random number generation

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 30 | **SP 800-90A Rev. 1** | Deterministic RBGs (DRBGs) | ✅ 2015 | Hash_DRBG, HMAC_DRBG, CTR_DRBG. (The suspicious Dual_EC_DRBG was **removed** in Rev. 1.) A DRBG is only as good as its seed | Crypto libraries, HSMs |
| 31 | **SP 800-90B** | Entropy sources | ✅ 2018 | How to design and **validate a physical entropy source**: entropy estimation (IID and non-IID tests), and the **health tests** that must run continuously (repetition count, adaptive proportion). The **STM32U585's true RNG** follows this standard | [STM32 lab exercise 7](../01_Home-Lab/07-STM32-Discovery.md), TRNG evaluation |
| 32 | **SP 800-90C** | RBG constructions | ✅ Sep 2025 | Completes the series: how to combine an entropy source (90B) with a DRBG (90A) into a full RBG. Four classes: RBG1, RBG2, RBG3 and RBGC | Designing an RNG subsystem |
| 33 | **SP 800-22 Rev. 1a** | Statistical tests for RNGs | ✅ 2010 | 15 statistical tests (frequency, runs, FFT …). ⚠ Passing them does **not** prove an RNG is secure: a predictable generator can pass. Use 90B for entropy assessment | Quick sanity checks of RNG output |

## E. Key management and cryptographic modules

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 34 | **SP 800-57 Part 1 Rev. 5** | Key management, general | ✅ 2020; 🔄 Rev. 6 draft (Dec 2025) | Security strength tables (e.g. RSA-3072 ≈ 128-bit), **cryptoperiods**, the key life cycle (generation → use → rotation → destruction) and protecting keys by their purpose | Key hierarchies for ECUs/HSMs |
| 35 | **SP 800-133 Rev. 2** | Cryptographic key generation | ✅ 2020; 🔄 Rev. 3 draft | Keys must come from an approved RBG; rules for deriving and combining keys | Key provisioning |
| 36 | **FIPS 140-3** | Security requirements for crypto modules | ✅ 2019 | Validation of crypto modules (hardware, firmware, software) at **levels 1–4** through NIST's CMVP; builds on ISO/IEC 19790 / 24759. Level 3+ needs physical tamper evidence/response and identity-based authentication | HSMs, secure elements, "FIPS-validated" claims |
| 37 | **SP 800-140 series** | FIPS 140-3 derived test requirements | ✅ 2020+ | The details labs test against: approved functions, sensitive security parameters, self-tests, non-invasive (side-channel) security | Preparing a module for validation |

## F. Firmware, embedded, IoT and OT

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 38 | **SP 800-193** | Platform Firmware Resiliency | ✅ 2018 | Three principles for firmware: **protect** (authenticated updates, write protection), **detect** (verify integrity at boot) and **recover** (return to a known-good image automatically) | [Secure boot](../03_Security-Architecture/Security-Concepts/Secure-Boot.md), [Q6A secure boot](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md), A/B updates |
| 39 | **SP 800-147 / 147B** | BIOS protection (PCs / servers) | ✅ 2011 / 2014 | Only **signed** firmware updates may be applied; a root of trust for update verification; protect against rollback | Any boot firmware update path |
| 40 | **SP 800-213 / 213A** | IoT device cybersecurity guidance | ✅ 2021 | Requirements catalog for IoT devices used by government: device identity, configuration, data protection, logical access, software update, cybersecurity state awareness | Requirements for your IoT/automotive devices |
| 41 | **IR 8259 / 8259A** | IoT device cybersecurity baseline | ✅ 2020 | Six **core capabilities** every IoT device should have: device identification, device configuration, data protection, logical access to interfaces, software update, cybersecurity state awareness | Checklist for the STM32 and Pi devices |
| 42 | **IR 8425** | Consumer IoT product profile | ✅ 2022 | The consumer-IoT baseline used as the technical basis of the US **Cyber Trust Mark** labelling programme | Consumer device products |
| 43 | **SP 800-82 Rev. 3** | OT (industrial control systems) security | ✅ 2023 | Securing ICS/SCADA/PLC networks: segmentation, safety vs. security trade-offs, OT-specific risk management | Industrial and robotics systems |

## G. Frameworks and risk management

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 44 | **CSF 2.0** (CSWP 29) | Cybersecurity Framework | ✅ Feb 2024 | Six functions: **Govern** (new in 2.0), Identify, Protect, Detect, Respond, Recover. For any organisation size; use profiles to describe the current and target state | Structuring a security programme |
| 45 | **SP 800-37 Rev. 2** | Risk Management Framework (RMF) | ✅ 2018 | Prepare → Categorize → Select → Implement → Assess → Authorize → Monitor | System authorisation process |
| 46 | **SP 800-30 Rev. 1** | Risk assessments | ✅ 2012 | Threat sources and events, vulnerabilities, likelihood × impact. Compare with ISO/SAE 21434's TARA for vehicles | [TARA / security architecture](../03_Security-Architecture/) |
| 47 | **SP 800-53 Rev. 5** | Security and privacy controls | ✅ 2020; Release **5.2.0 (Aug 2025)** | The control catalog (20 families: AC, AU, CM, IA, SC, SI …). Release 5.2.0 added controls for **secure software updates and patches** (e.g. SA-15(13), SA-24, SI-02(07)) | Control mapping, audits |
| 48 | **SP 800-53B** | Control baselines | ✅ 2020 | Low / moderate / high baselines + privacy baseline | Choosing a control set |
| 49 | **SP 800-171 Rev. 3** | Protecting CUI in non-federal systems | ✅ May 2024 | Security requirements for companies holding US controlled unclassified information (contractors) | Supplier compliance (e.g. defence) |
| 50 | **SP 800-160 Vol. 1 Rev. 1 / Vol. 2** | Systems security engineering / cyber resiliency | ✅ 2022 / 2021 | Build security into the engineering life cycle; design for resilience: anticipate, withstand, recover, adapt | Architecture work, your PhD's MAS designs |
| 51 | **SP 800-207** | Zero Trust Architecture | ✅ 2020 | No implicit trust by network location; every access request is authenticated and authorised by a policy engine | Vehicle backend, lab network design |
| 52 | **SP 800-161 Rev. 1** | Supply chain risk management (C-SCRM) | ✅ 2022 (update 2024) | Managing risks from suppliers, components and software: SBOMs, provenance, supplier assessment | Third-party software/hardware |

## H. Software, identity and operations

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 53 | **SP 800-218** | Secure Software Development Framework (SSDF) | ✅ v1.1 (2022); 📝 v1.2 draft (SP 800-218r1, Dec 2025) | Four practice groups: Prepare the organisation, Protect the software, Produce well-secured software, Respond to vulnerabilities | [Coding Rules](../10_Coding-Rules/), CI pipelines |
| 54 | **SP 800-218A** | SSDF community profile for generative AI | ✅ Jul 2024 | Adds AI-model-specific practices (training data integrity, model provenance) to the SSDF | [AI Agents](../11_AI-Agents/) |
| 55 | **SP 800-63-4** | Digital Identity Guidelines | ✅ Jul 2025 | Assurance levels for identity proofing (IAL), authentication (AAL) and federation (FAL); phishing-resistant MFA, passkeys/syncable authenticators; no forced periodic password changes or composition rules | Logins for backends, tools, labs |
| 56 | **SP 800-61 Rev. 3** | Incident response | ✅ Apr 2025 | Incident response rebuilt around **CSF 2.0** (a community profile); IR is part of overall risk management, not a separate team activity | Vehicle SOC / product PSIRT |
| 57 | **SP 800-40 Rev. 4** | Enterprise patch management | ✅ 2022 | Treat patching as preventive maintenance; plan for maintenance windows and emergency patches | OTA update planning |
| 58 | **SP 800-88 Rev. 2** | Media sanitization | ✅ 2025 | Clear / purge / destroy, and how to verify it; cryptographic erase for self-encrypting storage | Decommissioning boards, test vehicles |
| 59 | **SP 800-115** | Technical security testing | ✅ 2008 (old) | Planning and running security tests: review, target identification, vulnerability validation, reporting | [Ethical Hacking Lab](../13_Ethical-Hacking-Lab/) |

## I. AI security

| S.No | Publication | Title (short) | Status | Key takeaways | Where it matters for you |
|---|---|---|---|---|---|
| 60 | **AI 100-1** | AI Risk Management Framework (AI RMF 1.0) | ✅ 2023 | Govern, Map, Measure, Manage; characteristics of trustworthy AI (valid, safe, secure, accountable, explainable, privacy-enhanced, fair) | AI governance |
| 61 | **AI 600-1** | Generative AI Profile | ✅ Jul 2024 | Applies the AI RMF to GenAI; lists 12 risks (e.g. confabulation, information security, data privacy, harmful content) with suggested actions | LLM agents |
| 62 | **AI 100-2 E2025** | Adversarial machine learning taxonomy | ✅ 2025 | Taxonomy of attacks on AI: evasion, poisoning, privacy attacks, and attacks on GenAI (prompt injection, jailbreaks) with mitigations | [MAS attack labs](../11_AI-Agents/MAS-Consensus-Attack-Lab/), your PhD |
| 63 | **IR 8596** (draft) | Cyber AI Profile | 📝 Preliminary draft (Dec 2025) | Uses CSF 2.0 for AI in three focus areas: **securing AI systems**, **AI-enabled cyber defence**, **thwarting AI-enabled attacks** | Multi-agent system security research |

## Top 10 takeaways for an automotive / embedded security engineer

1. **Plan PQC now:** IR 8547 deprecates RSA/ECC after 2030 and disallows them after 2035. A car designed today is still on the road then. Use ML-KEM and ML-DSA, with LMS/XMSS for firmware signing where you need quantum-safe signatures today.
2. **Design for crypto agility:** algorithms and key sizes will change during a product's life (SP 800-131A, IR 8547).
3. **Never reuse a nonce** in GCM (SP 800-38D) or ECDSA (FIPS 186-5): it's one of the most common real-world crypto failures.
4. **CMAC (SP 800-38B) is the automotive MAC:** SecOC and SHE depend on it; add freshness against replay.
5. **Randomness is a hardware feature:** an entropy source per SP 800-90B, a DRBG per 90A, combined per 90C. Statistical tests (SP 800-22) alone prove nothing.
6. **Firmware must be protected, detected and recoverable** (SP 800-193): signed updates, verified boot, a fallback image.
7. **Use lightweight crypto where AES is too heavy:** Ascon (SP 800-232) for small MCUs and sensors.
8. **FIPS 140-3 validation** is what "certified crypto module" means for HSMs and secure elements.
9. **Map your work to CSF 2.0 and SP 800-53**, and cross-reference ISO/SAE 21434 and UN R155 for vehicles.
10. **Drafts are not standards:** FN-DSA (FIPS 206) and HQC (FIPS 207) are still drafts as of December 2026.

## References

- NIST Computer Security Resource Center, publication search (current status of every document): https://csrc.nist.gov/publications
- Post-quantum cryptography project (FIPS 203/204/205, FN-DSA, HQC): https://csrc.nist.gov/projects/post-quantum-cryptography
- NIST IR 8547 (final, October 2026): https://csrc.nist.gov/pubs/ir/8547/final
- SP 800-227 (final, September 2025): https://csrc.nist.gov/pubs/sp/800/227/final
- SP 800-90C (final, September 2025): https://csrc.nist.gov/pubs/sp/800/90/c/final
- SP 800-232 Ascon (final, August 2025): https://csrc.nist.gov/pubs/sp/800/232/final
- SP 800-131A Rev. 3 (draft): https://csrc.nist.gov/pubs/sp/800/131/a/r3/ipd · NIST policy on hash functions (SHA-1 to 2030): https://csrc.nist.gov/Projects/hash-functions/NIST-Policy-on-Hash-Functions
- SP 800-53 Release 5.2.0: https://csrc.nist.gov/projects/risk-management/sp800-53-controls
- SP 800-63-4 (final, July 2025): https://csrc.nist.gov/pubs/sp/800/63/4/final
- SP 800-61 Rev. 3 (final, April 2025): https://csrc.nist.gov/pubs/sp/800/61/r3/final
- NIST IR 8596 Cyber AI Profile (preliminary draft): https://csrc.nist.gov/pubs/ir/8596/iprd
- AI RMF and AI 600-1: https://www.nist.gov/itl/ai-risk-management-framework
- Cybersecurity Framework 2.0: https://www.nist.gov/cyberframework
- STM32U585 (true RNG per NIST SP 800-90B): https://www.st.com/en/microcontrollers-microprocessors/stm32u585ai.html
