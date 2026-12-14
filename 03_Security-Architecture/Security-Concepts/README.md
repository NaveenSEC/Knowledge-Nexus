# Security Concepts

One page per security concept: what it is, flow diagrams of how it works in general, and how it differs across Qualcomm chips. Secure flashing and anti-rollback storage: [Secure-Flashing](../Secure-Flashing/README.md).

| Concept | What it covers |
|---|---|
| [Secure Boot](Secure-Boot.md) | Chain of trust from ROM to OS; how Qualcomm's design changed across three generations; automotive chip table |
| [Secure JTAG (Secure Debug)](Secure-JTAG.md) | Closing debug in production, re-opening it per device with a signed debug policy; Qualcomm debug fuses and domains |
| [Regulations mapping](Regulations-Mapping.md) | ISO/SAE 21434, UN R155, UN R156, GB 44495, GB 44496: sequence from CSMS to ECU feature, requirements per feature |
| [Root of Trust and Fuses](Root-of-Trust.md) | What anchors trust: ROM, QFPROM fuses, and the Trust Management Engine (TME) on newer chips; how secure boot is enabled |

Chip-specific pages: [Qualcomm SA8255 Secure Boot](../Qualcomm-SA8255-Secure-Boot/) · [Qualcomm SA8255 Secure JTAG](../Qualcomm-SA8255-Secure-JTAG/) · [RH850 Secure Boot](../RH850-Secure-Boot/)

> Written from public Qualcomm documentation and other public sources (listed on each page). Add project details in your own words; keep NDA material out of this public repository.
