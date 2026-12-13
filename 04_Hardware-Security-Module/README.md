# Hardware Security Module

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Hardware that protects keys and runs cryptography away from the main software: from small automotive key stores to full trusted execution environments.

| Folder | Topic | Status |
|---|---|---|
| [SHE](SHE/) | Secure Hardware Extension: key update protocol M1–M5 in Python and C99, with an emulator and tests | Project |
| [TEE](TEE/) | Trusted execution environments in general | Notes + diagram |
| [OP-TEE](OP-TEE/) | Open-source TEE for Arm TrustZone | Notes + diagram |
| [QTEE](QTEE/) | Qualcomm's TEE | Notes + diagram |
| [HSM](HSM/) | Dedicated hardware security modules (automotive and data-centre) | Notes + diagram |
| [Hardware-Deep-Dive](Hardware-Deep-Dive/) | **Hardware level:** anatomy of HSM / TEE / secure processors, MAC request flow, lifecycle, physical attacks; **RH850 ICU-S vs ICU-M** and **Qualcomm TrustZone/QTEE on SA8155P, SA8255P, SA8775P (Ride Flex)** compared | Deep dive + 11 diagrams |

## How they relate

- **SHE** is a small, fixed-function key store and AES engine specified for automotive ECUs.
- An automotive **HSM** is a separate secure core with its own firmware, able to do much more (asymmetric crypto, secure boot, secure storage).
- A **TEE** isolates a secure world on the main processor; **OP-TEE** and **QTEE** are two implementations of it.
