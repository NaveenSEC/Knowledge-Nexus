# Security Concepts

One page per security concept: what it is, how it works in general, and how it differs across Qualcomm chips.

| Concept | What it covers |
|---|---|
| [Secure Boot](Secure-Boot.md) | Chain of trust from ROM to OS; how Qualcomm's design changed across three generations; automotive chip table |
| [Secure JTAG (Secure Debug)](Secure-JTAG.md) | Closing debug in production, re-opening it per device with a signed debug policy; Qualcomm debug fuses and domains |
| [Root of Trust and Fuses](Root-of-Trust.md) | What anchors trust: ROM, QFPROM fuses, and the Trust Management Engine (TME) on newer chips; how secure boot is enabled |

Chip-specific pages: [Qualcomm SA8255 Secure Boot](../Qualcomm-SA8255-Secure-Boot/) · [Qualcomm SA8255 Secure JTAG](../Qualcomm-SA8255-Secure-JTAG/) · [RH850 Secure Boot](../RH850-Secure-Boot/)

> Written from public Qualcomm documentation and other public sources (listed on each page). Add project details in your own words; keep NDA material out of this public repository.
