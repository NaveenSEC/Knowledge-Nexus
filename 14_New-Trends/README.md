# New trends in embedded and automotive security

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

What is changing in the field now, why it matters, and where in this repo to start learning it.

> 📌 **Case study:** [Danfoss refrigeration controller attacks (Oct 2026)](Danfoss-Refrigeration-Controller-Attack-2026.md): how hundreds of French supermarkets' fridges were forced into defrost, the attack flow, timeline, key takeaways and lessons for automotive/embedded security.

![Security trends](Security_Trends.png)

## 1. Post-quantum cryptography (PQC)

| What | Status | Why it matters |
|---|---|---|
| **ML-KEM** (Kyber), FIPS 203 | Published by NIST in August 2024 | Key exchange that a quantum computer can't break |
| **ML-DSA** (Dilithium), FIPS 204 | Published August 2024 | General-purpose signatures |
| **SLH-DSA** (SPHINCS+), FIPS 205 | Published August 2024 | Hash-based signatures; conservative security |
| **LMS / XMSS** (NIST SP 800-208) | Approved, stateful | Firmware and secure-boot signing |
| Hybrid TLS (X25519 + ML-KEM) | Deployed in major browsers and servers | Protects today's traffic against "harvest now, decrypt later" |

**Automotive angle:** a car designed today is on the road for 15–20 years. Boot ROMs and HSM firmware need **crypto agility** (algorithm and key-size changes through updates) and room for much larger keys and signatures (ML-DSA-65 signatures are about 3.3 KB vs 64 bytes for ECDSA P-256).
→ [Cryptography: post-quantum](../06_Cryptography/docs/03-post-quantum/overview.md), [lab 09](../06_Cryptography/labs/09_post_quantum.py)

## 2. Software-defined vehicles (SDV) and zonal architectures

Fewer, more powerful computers (central compute + zone controllers), Ethernet backbones, frequent OTA updates and third-party apps. More software means a bigger attack surface, so isolation (hypervisors, containers), signed updates (UN R156) and runtime monitoring (IdsM, VSOC) become central.
→ [AUTOSAR](../05_Operating-System/AUTOSAR/), [QNX](../05_Operating-System/QNX/), [Home Lab](../01_Home-Lab/) (the Pis can act as zone controllers)

## 3. Regulation becomes engineering work

| Regulation / standard | What it requires |
|---|---|
| **UN R155** (UNECE) | Cybersecurity Management System (CSMS) for vehicle type approval |
| **UN R156** | Software Update Management System (SUMS) |
| **ISO/SAE 21434** | Cybersecurity engineering process (TARA, secure development, monitoring) |
| **EU Cyber Resilience Act** | Security requirements and vulnerability handling for products with digital elements sold in the EU (obligations phase in over the coming years) |
| **SBOMs** (SPDX, CycloneDX) | Know every component, so you can react to new CVEs |

## 4. Memory-safe languages

Most critical C/C++ vulnerabilities are memory-safety bugs. **Rust** is now accepted in the Linux kernel, Android and firmware projects. Meanwhile, C/C++ code is hardened with [coding rules](../10_Coding-Rules/), sanitizers and hardware features such as **Arm MTE** (memory tagging) and **PAC/BTI** (pointer authentication, branch target identification).

## 5. Confidential computing

Workloads that stay encrypted even from the cloud host or hypervisor: **AMD SEV-SNP**, **Intel TDX**, **Arm CCA** (realms). The attestation ideas match vehicle backends and edge AI. → [TEE](../04_Hardware-Security-Module/TEE/)

## 6. AI and security, both directions

| AI as a target | AI as a tool |
|---|---|
| Prompt injection, tool misuse, data/memory poisoning, model theft, insecure agent-to-agent protocols (OWASP Top 10 for LLM applications) | Faster log triage and alert correlation in a VSOC, AI-assisted fuzzing and code review, threat-model drafting |
| Edge AI on NPUs (e.g. the QCS6490 on the Dragon Q6A): model integrity, secure model updates | Anomaly detection on CAN/Ethernet traffic |

→ [AI-Agents](../11_AI-Agents/) (attacks, defences, multi-agent consensus attacks), [LLM Engineering Path](../11_AI-Agents/LLM-Engineering-Path/) (guardrails, evaluation)

## 7. Supply-chain security

Signed builds, reproducible builds, provenance (**SLSA**), signing services with HSM-held keys, and **VEX** documents that say whether a CVE in a component really affects the product.

## What to learn next (suggested order)

1. PQC basics and a crypto-agility plan → Cryptography labs 09–10
2. Rust fundamentals (ownership, borrowing), then rewrite one ProgramC exercise in Rust
3. TARA practice: pick one Home Lab board and do a mini ISO/SAE 21434 TARA
4. AI agent security → AI-Agents course projects 04–06
5. SBOM: generate one for the repo's C/C++ projects with `syft` or `cyclonedx` tools

## References

- NIST PQC standards (FIPS 203/204/205): https://csrc.nist.gov/projects/post-quantum-cryptography
- UNECE WP.29 (R155/R156): https://unece.org/
- EU Cyber Resilience Act: https://digital-strategy.ec.europa.eu/
- OWASP Top 10 for LLM Applications: https://genai.owasp.org/
- SLSA: https://slsa.dev/ · CycloneDX: https://cyclonedx.org/ · SPDX: https://spdx.dev/
