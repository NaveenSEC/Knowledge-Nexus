# Renesas R-Car Gen4 secure boot (S4, V4H, V4M)

R-Car Gen4 covers the S4 (communication gateway / vehicle server, 8× Cortex-A55 plus real-time cores) and the V4H / V4M (ADAS). The big change from Gen3 is a dedicated security CPU, the ICUMX, which starts first and verifies the loaders; upstream TF-A notes that Gen4 uses only TF-A BL31 during boot.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Renesas R-Car Gen4 secure boot (S4, V4H, V4M) flow](RCar_Gen4_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · ICUMX boots first:** Security CPU runs its ROM/firmware; application and real-time cores wait
2. **ICUMX verifies the loaders:** Checks the initial program loader and real-time-core firmware against keys/references in secure storage
3. **Real-time cores start:** Safety / gateway firmware (S4: CAN-FD, TSN switch) runs early under ASIL D
4. **Application cores: TF-A BL31 → U-Boot / hypervisor:** Signed images for the Cortex-A55 / A76 side; OP-TEE on S4 for Linux
5. **Runtime security:** ICUMX/ICUMH serve crypto and keys; SHIP-S / AES accelerators for network crypto (S4); firewall IP isolates masters

- **If a check fails:** ICUMX keeps the failing cores in reset or starts only a recovery image; event recorded
- **Gateway use:** On S4, secure boot protects the device that routes CAN-FD and Ethernet: a compromise there reaches the whole vehicle network

## Key concepts

- **ICUMX:** Intelligent Cryptographic Unit (Master, extended) on Gen4; Renesas lists ICU-M firmware support for S4, V4H, V4M
- **S4 security HW (public Zephyr board doc):** ICUMX, ICUMH, 3× SHIP-S, 8× AES accelerators
- **Firewall IP** isolates bus masters (multiple HSMs and firewalls per Renesas S4 page)
- **TF-A:** Gen4 uses only BL31 during boot (TF-A commit message)

## How it differs

| Compared with | Difference |
|---|---|
| vs R-Car Gen3 | Dedicated security CPU (ICUMX) verifies loaders; Gen3 relies on boot ROM + full TF-A chain |
| vs NXP S32G | Similar gateway role; S32G uses the HSE core with SMR/CR tables, S4 uses ICUMX |

## To add

- [ ] Which core verifies which image on your Gen4 device
- [ ] Key storage and provisioning in ICUMX
- [ ] Firewall configuration and lock
- [ ] Debug lock and authenticated unlock

## Related

- [R-Car Gen3 secure boot](../Renesas-R-Car-Gen3-Secure-Boot/)
- [RH850 secure boot](../RH850-Secure-Boot/)
- [NXP S32G secure boot](../NXP-S32G-Secure-Boot/)
- [Vehicle ECU placement](../../17_Automotive-IVI-Unit/04-Vehicle-ECU-Placement.md)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Renesas R-Car S4: https://www.renesas.com/en/products/r-car-s4 · R-Car V4H: https://www.renesas.com/en/products/r-car-v4h
- Renesas automotive security software table: https://www.renesas.com/en/key-technologies/security/automotive-security
- Zephyr, R-Car Spider S4 hardware list: https://docs.zephyrproject.org/boards/renesas/rcar_spider_s4/doc/rcar_spider_a55.html
- TF-A CI commit adding R-Car S4/V4H/V4M: https://git.trustedfirmware.org/plugins/gitiles/ci/tf-a-ci-scripts/+/6634e6fe1ae1017a4d9d1d6978c803fd1ccbd9f0%5E%21

Diagram source: [diagram-sources](diagram-sources/)
