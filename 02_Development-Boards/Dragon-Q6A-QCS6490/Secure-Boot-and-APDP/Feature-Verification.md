# What else you can verify on the Dragon Q6A (QCS6490)

[← Secure Boot and APDP](README.md)

Secure boot and APDP are two features. Qualcomm lists many more security features for the QCS6490, and most of them can be **checked without changing anything on the board**. This page lists each one, what it protects, how to check it, and what you should see.

**Quick start:** copy [`verify_security.sh`](verify_security.sh) to the board and run

```bash
sudo bash verify_security.sh | tee security_report_$(date +%F).txt
```

It is read-only: it never writes fuses, RPMB, EFI variables or partitions. It prints PASS / WARN / MISS / INFO for every check below, and masks the chip serial number.

## First: which image are you running?

Most Qualcomm security features ship only in the **Qualcomm Linux (Yocto) image**. RidgeRun notes that Qualcomm's Ubuntu 24.04 image doesn't include secure boot, storage encryption, debug security, QCOMTEE or the Qualcomm hypervisor. Radxa OS is Debian/Ubuntu-based, so expect the same on the Dragon Q6A out of the box. A **MISS** on Radxa OS is a finding about the image, not about the chip.

| Column | Meaning |
|---|---|
| Radxa OS | Can be checked on the stock Radxa / Ubuntu image |
| QLI | Needs the Qualcomm Linux (Yocto) image |
| Risk | ✅ read-only · ⚠️ reversible change · ⛔ permanent, don't do it on your only board |

## 1. Boot and root of trust

| Feature | Protects against | How to check | Expected | Image | Risk |
|---|---|---|---|---|---|
| Qualcomm secure boot state | Running unsigned firmware | Debug UART at power-on: look for `Secure Boot: On/Off` in the XBL log; the same lines show OEM ID, JTAG ID and serial number | `Off` on an unfused dev board | Both | ✅ |
| Firmware images loaded | Missing or substituted firmware | XBL log lines `Image Load, Start` / `Image Loaded` for DEVCFG, QSEE (TZ), QHEE (hypervisor) and APDP | Each image loads once | Both | ✅ |
| UEFI Secure Boot | Unsigned bootloader, kernel, DTB | `mokutil --sb-state`, or the `SecureBoot` EFI variable (the script reads it) | Disabled by default | Both | ✅ to read · ⚠️ to enable |
| UEFI keys (PK / KEK / db) | Who may sign the OS | `efi-readvar` (efitools) | Empty → Setup Mode | Both | ✅ |
| **Negative test: unsigned UKI** | Proves UEFI SB really enforces | Enrol your own PK/KEK/db, boot a signed UKI, then an unsigned one | Unsigned one refused | QLI | ⚠️ reversible (clear keys) |
| Anti-rollback (fuse) | Downgrade to old vulnerable firmware | Only after fusing; sign with a lower `--anti-rollback-version` | Image refused | QLI | ⛔ |

## 2. Trusted execution (QTEE)

| Feature | Protects against | How to check | Expected | Image | Risk |
|---|---|---|---|---|---|
| QCOMTEE driver | (Path from Linux to TrustZone) | `ls /dev/tee0` | Present | QLI | ✅ |
| Mink / GlobalPlatform client libraries | (TEE client API) | `ls /usr/lib/libmink*` | Mink adaptor and Mink TEEC libraries | QLI | ✅ |
| QTEE supplicant | (Services the TEE needs from Linux, e.g. file storage) | `systemctl status qteesupplicant.service` | `active (running)` | QLI | ✅ |
| Secure File System (SFS) | Keys and secrets readable from Linux | Trusted-app level only; check that SFS files on disk are unreadable ciphertext | Encrypted + HMAC per app; anti-rollback on by default | QLI (UFS only) | ✅ |
| PKCS#11 key management | Keys leaving the TEE | Generate a key with the PKCS#11 library (`libckqteec`), try to export it | Private key not exportable | QLI (UFS only) | ✅ |
| RPMB status | Replay of secure storage | `rpmb_client -p` → option **2** (status only) | `RPMB_KEY_NOT_PROVISIONED` on a dev board | QLI | ✅ option 2 · ⛔ provisioning |

> ⛔ **Never provision RPMB on an unfused board.** Qualcomm warns that provisioning with a test key on a non-secure device is permanent and stops you from ever turning on secure boot.

## 3. Isolation and subsystems

| Feature | Protects against | How to check | Expected | Image | Risk |
|---|---|---|---|---|---|
| Secure PIL (subsystem authentication) | Modified DSP / Wi-Fi / video firmware | `cat /sys/class/remoteproc/*/{name,state,firmware}` and `dmesg \| grep remoteproc` | `running`, "is now up" for aDSP, cDSP, WLAN | Both | ✅ |
| **Experiment: tampered subsystem firmware** | Proves PIL authentication | Copy one `.mbn` from `/lib/firmware/qcom/...`, flip one byte, point the remoteproc at it, restart it; then restore | Record whether it is refused. Expected refused, since Qualcomm signs these images even on unfused boards; confirm on yours | Both | ⚠️ keep a backup |
| SMMU / IOMMU | DMA attacks from devices | `dmesg \| grep -i smmu`, `ls /sys/kernel/iommu_groups` | SMMU active, devices in groups | Both | ✅ |
| Hypervisor (EL2) | One domain reading another's memory | XBL log shows QHEE loaded; content-protection features rely on it | Loaded | Both | ✅ |
| xPU access control | Linux touching secure registers or memory | Read a TZ-reserved address with `devmem` (from `/proc/iomem` / DT `reserved-memory`) | Access blocked (bus error or reset) | Both | ⚠️ may reboot the board |

## 4. Crypto and storage

| Feature | Protects against | How to check | Expected | Image | Risk |
|---|---|---|---|---|---|
| QCrypto (hardware crypto engine) | Slow or side-channel-prone software crypto | `grep -iE 'qce\|qcom' /proc/crypto` | `qcom-…` drivers listed | Both (if driver built) | ✅ |
| Hardware RNG (PRNG) | Weak keys | `cat /sys/class/misc/hw_random/rng_current`, then `rngtest -c 1000 < /dev/hwrng` | Qualcomm RNG; rngtest failures ≈ 0 | Both | ✅ |
| Inline Crypto Engine (ICE) | Storage readable when removed | `ls /sys/block/sd*/queue/crypto/modes` | AES-256-XTS listed | Both (UFS/eMMC module only) | ✅ |
| File-based encryption (fscrypt + ICE) | Data at rest | `fscrypt status /`, then encrypt a test dir and check the raw block device for plaintext | Ciphertext on disk | QLI | ⚠️ test dir only |
| Hardware-wrapped keys | Storage key visible in Linux RAM | Kernel cmdline parameter; `fscrypt` policy shows wrapped key | Key never visible in clear | QLI | ⚠️ |
| Read-only rootfs | Persistent tampering | `mount \| grep " on / "` | `ro` | QLI | ✅ |
| dm-verity | Offline rootfs modification | `dmsetup table` / `veritysetup status` | `verity` target | If built | ✅ |

ICE only works on the **UFS or eMMC module**, not on microSD or NVMe. To test storage encryption, boot from UFS.

## 5. OS hardening

| Feature | How to check | Expected |
|---|---|---|
| SELinux | `getenforce`, `seinfo` | `Enforcing` on QLI (Qualcomm's guide shows policy version 33, MLS enabled) |
| KASLR / ASLR | `/proc/cmdline` (no `nokaslr`), `/proc/sys/kernel/randomize_va_space` | Randomised, value `2` |
| Kernel pointer and log restriction | `kptr_restrict`, `dmesg_restrict` | `1` or higher |
| Compiler hardening | Kernel config: `STACKPROTECTOR_STRONG`, `FORTIFY_SOURCE`, `STRICT_KERNEL_RWX`; Cortex-A78 adds pointer authentication | `y` |
| Kernel lockdown | `cat /sys/kernel/security/lockdown` | `integrity` or `confidentiality` with UEFI SB |
| Module signing | `CONFIG_MODULE_SIG`, try `insmod` of an unsigned module | Refused when enforced |
| Userspace binaries | `checksec --file=/usr/bin/<binary>` | PIE, RELRO, canary, NX |

## 6. Debug exposure

| Path | How to check | What to expect on a dev board |
|---|---|---|
| JTAG (APPS DBGEN) | Connect a probe | Open (unfused). After Stage 2 fusing: closed until an [APDP](APDP-Debug-Policy-Flow.md) is flashed |
| EUD (USB debug) | Qualcomm's OpenOCD guide says QCS6490 kernel debug over EUD must be turned on from the console | Off until you turn it on; note that root in Linux can turn it on |
| Debug UART | Serial console on the header | Full boot log: also an information leak in production |
| EDL | Hold EDL button at power-on | Always reachable; after secure boot only signed programmers run |
| debugfs, ADB, SSH | `mount \| grep debugfs`, `systemctl status ssh` | On for development; remove for production |

## 7. Not available on this board

| Feature | Why |
|---|---|
| Qualcomm WES (device attestation, feature licensing) | Licensed users only; listed as UFS-only |
| Discrete TPM | An external TPM 2.0 chip over SPI on select platforms; Qualcomm lists it as Alpha on QCS6490. You could add one on the 40-pin header as a project |
| Anything after fusing (anti-rollback fuse, debug-disable fuses) | Permanent: only on a spare board |

## Suggested order

1. Run `verify_security.sh` on Radxa OS → save the report here as your baseline.
2. Flash the Qualcomm Linux image to a UFS module → run it again and compare.
3. Do the read-only checks (sections 2–5).
4. Do the reversible experiments: UEFI Secure Boot with your own keys, tampered subsystem firmware, fscrypt on a test directory.
5. Only then, on a spare board, consider Stage 1 secure boot ([Secure Boot flow](Secure-Boot-Flow.md)).

## Your results

| Check | Radxa OS | Qualcomm Linux | Notes |
|---|---|---|---|
| Secure Boot (XBL) | | | |
| UEFI Secure Boot | | | |
| /dev/tee0 + supplicant | | | |
| RPMB status | | | |
| PIL tamper test | | | |
| HW crypto / RNG | | | |
| ICE on UFS | | | |
| SELinux | | | |
| JTAG / EUD | | | |

## Sources

- Qualcomm Dragonwing: [Comprehensive list of features](https://dragonwingdocs.qualcomm.com/Key-Documents/Software-Release-Notes/comprehensive-list-of-features) (Security rows for QCS6490)
- Qualcomm Dragonwing: [Security features](https://dragonwingdocs.qualcomm.com/System/Security/security-features)
- Qualcomm Dragonwing: [Verify the security configurations of Qualcomm Linux](https://dragonwingdocs.qualcomm.com/System/Security/verify-the-security-configurations-of-qualcomm-linux)
- Qualcomm Linux: [Debug using OpenOCD](https://docs.qualcomm.com/bundle/publicresource/80-70029-12/topics/debug_using_openocd.md) (EUD on QCS6490)
- RidgeRun: [Qualcomm Dragonwing security features](https://developer.ridgerun.com/wiki/index.php/Qualcomm_Dragonwing_Technical_Guide/Security_Features) (what the Ubuntu image leaves out)
