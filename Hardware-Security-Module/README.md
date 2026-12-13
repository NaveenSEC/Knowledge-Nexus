# Hardware Security Module

Hardware that protects keys and runs cryptography away from the main software: from small automotive key stores to full trusted execution environments.

| Folder | Topic | Status |
|---|---|---|
| [SHE](SHE/) | Secure Hardware Extension: key update protocol M1–M5 in Python and C99, with an emulator and tests | Project |
| [TEE](TEE/) | Trusted execution environments in general | Notes + diagram |
| [OP-TEE](OP-TEE/) | Open-source TEE for Arm TrustZone | Notes + diagram |
| [QTEE](QTEE/) | Qualcomm's TEE | Notes + diagram |
| [HSM](HSM/) | Dedicated hardware security modules (automotive and data-centre) | Notes + diagram |

## How they relate

- **SHE** is a small, fixed-function key store and AES engine specified for automotive ECUs.
- An automotive **HSM** is a separate secure core with its own firmware, able to do much more (asymmetric crypto, secure boot, secure storage).
- A **TEE** isolates a secure world on the main processor; **OP-TEE** and **QTEE** are two implementations of it.
