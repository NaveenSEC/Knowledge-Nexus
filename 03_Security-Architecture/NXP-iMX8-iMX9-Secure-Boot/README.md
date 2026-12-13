# NXP i.MX 8 / i.MX 9 secure boot (HAB and AHAB)

i.MX application processors are common in instrument clusters, entry infotainment, telematics and industrial HMIs. Two schemes exist: **HAB** (High Assurance Boot) on i.MX 6/7/8M, and **AHAB** (Advanced HAB) on i.MX 8QM/8QXP/8ULP and i.MX 9, where a secure enclave (SECO or EdgeLock Enclave) verifies signed containers.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![NXP i.MX 8 / i.MX 9 secure boot (HAB and AHAB) flow](iMX_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · Boot ROM:** Reads fuses: SRK (Super Root Key) hash, security configuration (open / closed)
2. **Verify the first image:** HAB: Command Sequence File (CSF) with signatures over U-Boot SPL; AHAB: signed container checked by SECO / ELE
3. **SPL / U-Boot verifies next stages:** TF-A, OP-TEE and U-Boot proper, then a signed FIT or container with the kernel
4. **Close the device ⛔:** Burn the SRK hash, then set the 'closed' security configuration so unsigned images are rejected
5. **OS runs:** OP-TEE, dm-verity / signed rootfs; revoke SRKs if a key is compromised

- **If a check fails:** Closed device refuses the image; HAB/AHAB event log shows why (check it before closing!)
- **Test first:** On an open device, HAB/AHAB report events without blocking: fix all events before closing

## Key concepts

- **SRK table / hash:** up to four root keys, hash fused; keys can be revoked
- **CST** (Code Signing Tool) creates CSF / signed containers
- **HAB vs AHAB:** AHAB uses containers and a secure enclave (SECO, EdgeLock Enclave on i.MX 9)
- **Open vs closed:** only closed devices enforce secure boot

## How it differs

| Compared with | Difference |
|---|---|
| vs S32G | i.MX ROM verifies directly with SRK fuses; S32G uses the HSE core and SMR tables |
| vs TI Jacinto 7 | Both fuse a key hash; TI uses X.509-certificate-wrapped images and a keywriter |

## To add

- [ ] HAB or AHAB for your part
- [ ] SRK generation and storage (HSM)
- [ ] Event-log check procedure before closing
- [ ] Revocation plan

## Related

- [Root of trust and fuses](../Security-Concepts/Root-of-Trust.md)
- [OP-TEE](../../04_Hardware-Security-Module/OP-TEE/)
- [Ways to build Linux (Yocto signing)](../../05_Operating-System/Linux/Ways-to-Build-Linux.md)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- U-Boot docs, NXP HAB/AHAB secure boot: https://docs.u-boot.org/en/latest/board/nxp/index.html
- NXP i.MX secure boot overview (AN4581 HAB, AHAB guides): https://www.nxp.com/docs/en/application-note/AN4581.pdf

Diagram source: [diagram-sources](diagram-sources/)
