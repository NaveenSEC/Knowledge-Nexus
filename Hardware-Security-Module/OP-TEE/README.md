# OP-TEE

**OP-TEE** (Open Portable TEE) is the open-source trusted OS for Arm Cortex-A TrustZone, maintained under TrustedFirmware.org. It implements the GlobalPlatform TEE APIs, runs with **Trusted Firmware-A (TF-A)**, and has drivers in mainline Linux and U-Boot.

![OP-TEE architecture](OP-TEE_Architecture.png)

## Components

| Repository | Runs in | Role |
|---|---|---|
| `optee_os` | Secure world, S-EL1 | Trusted OS: thread scheduling, MMU per TA, crypto (LibTomCrypt / mbedTLS), secure storage, pseudo TAs |
| `optee_client` | Normal world | `libteec` (GlobalPlatform Client API) + **`tee-supplicant`** (file system and RPMB services for OP-TEE, TA loading) |
| Linux `drivers/tee/optee` | Normal world kernel | `/dev/tee0` (clients), `/dev/teepriv0` (supplicant), shared-memory management |
| `optee_test` | Both | **`xtest`** regression + GlobalPlatform compliance tests |
| `optee_examples` | Both | hello_world, aes, secure_storage, acipher, random ... |
| `build` + `manifest` | Host | `repo` manifests and Makefiles for QEMU, Raspberry Pi 3, STM32MP1, i.MX, Rockchip, TI ... |

## Boot flow with TF-A

```
BL1 (ROM) ─► BL2 (loads + verifies images, Trusted Board Boot with X.509 chain)
              ├─► BL31  EL3 runtime: secure monitor, PSCI, SMC dispatch   (stays resident)
              ├─► BL32  OP-TEE OS: initialises secure world, returns to BL31
              └─► BL33  U-Boot / UEFI ─► Linux (finds OP-TEE via device tree / FF-A)
```

## Kinds of trusted applications

| Type | Where it lives | Use |
|---|---|---|
| **User TA** | `<uuid>.ta` file in `/lib/optee_armtz/`, signed with the TA signing key, loaded on demand by the supplicant | Most application logic (key storage, crypto services) |
| **Early TA** | Linked into the OP-TEE OS binary | Needed before the root filesystem exists |
| **Pseudo TA (PTA)** | Part of the OP-TEE core, runs at S-EL1 | Platform services (e.g. hardware RNG, secure clock) |

## Secure storage

| Backend | How it works | Protects against |
|---|---|---|
| **REE FS** | Encrypted + authenticated files stored by `tee-supplicant` in `/data/tee` | Reading or modifying data from Linux. **Not** rollback, since Linux can restore old files |
| **RPMB** | eMMC Replay Protected Memory Block, authenticated with a key derived from the HUK | Rollback / replay. The key is programmed once (⛔ permanent) |

Keys come from the **hardware unique key (HUK)**: Secure Storage Key → per-TA Storage Key → per-file encryption key.

## Hardening checklist for a product

- [ ] Replace the default **TA signing key** (`keys/default_ta.pem`) with your own HSM-held key
- [ ] Provide a real HUK from fuses (the default dev HUK is public)
- [ ] Enable `CFG_RPMB_FS` with anti-rollback for critical objects
- [ ] TF-A Trusted Board Boot + SoC secure boot enabled
- [ ] Disable debug and test TAs/PTAs, set `CFG_TEE_CORE_LOG_LEVEL=0`
- [ ] Memory firewall (TZASC/TZC-400) configured so secure DRAM is really secure (the Raspberry Pi 3 can't do this, hence "not secure")
- [ ] Run `xtest` and the GlobalPlatform test suite on every release

## Hands-on

**[Home Lab guide 4](../../Development-Boards/Home-Lab/04-Raspberry-Pi-OP-TEE.md)**: build for Raspberry Pi 3 or QEMU v8, run `xtest`, then write a TA that keeps an HMAC key in secure storage.

## References

- OP-TEE documentation: https://optee.readthedocs.io/
- Source: https://github.com/OP-TEE
- Trusted Firmware-A: https://trustedfirmware-a.readthedocs.io/
