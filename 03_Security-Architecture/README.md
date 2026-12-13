# Security Architecture

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Security concepts, designs and features for automotive ECUs and SoCs.

| Folder | Topic | Status |
|---|---|---|
| [Security-Concepts](Security-Concepts/) | One page per concept (secure boot, secure JTAG, root of trust), with how it differs across Qualcomm chips | Concept pages + diagram |
| [Diagnostic-Sessions](Diagnostic-Sessions/) | UDS diagnostic security: Security Access (0x27) and Authentication (0x29), with sequence and comparison diagrams | Notes + 12 diagrams |
| [HSM-Concept](HSM-Concept/) | How a hardware security module works inside a microcontroller | Overview + diagram |
| [RH850-Secure-Boot](RH850-Secure-Boot/) | Secure boot on Renesas RH850 with the HSM core | Overview + diagram |
| [Qualcomm-SA8255-Secure-Boot](Qualcomm-SA8255-Secure-Boot/) | Chain of trust on the Snapdragon SA8255 automotive SoC | Overview + diagram |
| [Qualcomm-SA8255-Secure-JTAG](Qualcomm-SA8255-Secure-JTAG/) | Locking and re-opening debug access on SA8255 | Overview + diagram |

> **Public repository.** Keep NDA material from Renesas, Qualcomm or your employer (register names, fuse maps, key formats, internal tools) out of these notes.

Each folder has a `diagram-sources/` folder with the editable HTML for its diagrams.
