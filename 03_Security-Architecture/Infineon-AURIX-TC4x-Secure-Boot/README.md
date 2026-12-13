# Infineon AURIX TC4x secure boot (CSRM + CSS)

AURIX TC4x is Infineon's third-generation TriCore family for zone controllers, vehicle computers and e-motor control (5 Gbit Ethernet, PCIe, CAN XL, 10BASE-T1S). Security moves from one HSM to a **cyber security cluster**: the **CSRM** (Cybersecurity Real-time Module) is the root of trust, and the **CSS** (Cybersecurity Satellite) adds fast crypto close to the communication peripherals.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Infineon AURIX TC4x secure boot (CSRM + CSS) flow](AURIX_TC4x_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · start-up software:** Evaluates configuration and starts the CSRM
2. **CSRM boots (root of trust):** CSRM firmware with dedicated memory loads keys and reference values
3. **CSRM verifies the active software bank:** Signature / MAC check of bootloader and application in the active A/B partition
4. **Release TriCore cores:** Cores start; CSRM hands session keys to the CSS for high-rate crypto
5. **Runtime:** CSS accelerates SecOC / MACsec-class traffic; CSRM manages keys; virtual instances with their own access rights and ASIL levels

- **If a check fails:** Stay on / swap back to the last good A/B bank; keep cores in reset; report the event
- **SOTA:** Optimised A/B swap partitioning supports zero-downtime software updates over the air

## Key concepts

- **CSRM** = root of trust in TC4x, 5–15× faster than the previous generation (Infineon)
- **CSS** = cybersecurity satellite for hardware-accelerated crypto; key management between CSS and CSRM by the HSM firmware
- **PQC readiness:** the security concept is described as supporting post-quantum cryptography
- **ISO/SAE 21434** compliance claimed for the family; firmware from ETAS CycurHSM 3.x, Vector MICROSAR HSM, wolfHSM

## How it differs

| Compared with | Difference |
|---|---|
| vs AURIX TC3xx | Single HSM → CSRM + CSS cluster; more performance and parallel sessions; A/B swap for SOTA |
| vs NXP S32K3 / S32G | NXP uses the HSE secure core with SMR/CR tables; TC4x uses CSRM firmware verification |

## To add

- [ ] Which CSRM firmware you use and its secure-boot configuration
- [ ] A/B swap and rollback rules
- [ ] Which keys move to the CSS and how they are protected
- [ ] PQC migration plan (signature algorithms for boot)

## Related

- [AURIX TC3xx secure boot](../Infineon-AURIX-TC3xx-Secure-Boot/)
- [HSM concept](../HSM-Concept/)
- [OTA updates](../../17_Automotive-IVI-Unit/02-OTA.md)
- [NIST PQC status](../../16_NIST-Cybersecurity/README.md)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Infineon AURIX TC4x cybersecurity architecture (CSRM, CSS): https://infineon.com/cms/en/product/promopages/safety-security-and-connectivity
- Vector MICROSAR HSM on TC4x (CSS/CSRM key management): https://www.vector.com/en/business-unit/software-platform/resources/joint-hardware-and-software-solution-from-vector-and-infineon/
- ETAS CycurHSM 3.x on TC4x CSRM: https://www.eenewseurope.com/en/infineon-adds-more-security-for-aurix-tc4x-controllers
- wolfHSM on TC4xx: https://www.wolfssl.com/?p=47987

Diagram source: [diagram-sources](diagram-sources/)
