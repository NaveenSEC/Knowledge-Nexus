# Qualcomm SA8255 secure boot

The SA8255 is a Snapdragon automotive SoC. Secure boot builds a chain of trust from a hash of the OEM root certificate in one-time-programmable fuses: each boot stage verifies the signature of the next before running it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material out of this public repository.

![SA8255 secure boot chain](SA8255_Secure_Boot_Chain.png)

## Key concepts

- **Hardware root of trust:** fuses (QFPROM) hold the secure-boot enable bit and the hash of the OEM root certificate
- **PBL:** the primary boot loader in mask ROM; it cannot be changed and verifies the first loadable stage
- **XBL and firmware:** the extensible boot loader, the secure world (QTEE / TrustZone), hypervisor and subsystem firmware, each signed
- **OS stage:** the OS boot loader verifies the OS images or virtual machines (QNX, Linux, Android)
- **Signed images:** each image carries a signed hash table; the certificate chain ends at the fused root
- **Anti-rollback:** version fuses stop older, vulnerable images from booting
- **Irreversible:** once the secure-boot fuses are blown, only images signed with the matching OEM key will boot

## To add

- [ ] Your signing infrastructure: where the OEM keys live (HSM), who can sign, how releases are approved
- [ ] Image list and which stage verifies which (from your project, in your own words)
- [ ] Fusing procedure in production and how it is tested
- [ ] Hypervisor and VM boot verification
- [ ] Recovery and update strategy (A/B partitions)

## Related

- [Concept page and comparison with other Qualcomm chips](../Security-Concepts/Secure-Boot.md)
- [QTEE topic page](../../04_Hardware-Security-Module/QTEE/)
- [SA8255 secure JTAG](../Qualcomm-SA8255-Secure-JTAG/)
- [Android](../../05_Operating-System/Android/)
- [QNX](../../05_Operating-System/QNX/)

Diagram source: [diagram-sources](diagram-sources/)
