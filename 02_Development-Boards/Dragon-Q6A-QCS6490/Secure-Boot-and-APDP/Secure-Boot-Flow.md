# Secure Boot flow on the QCS6490 (Dragon Q6A)

[← Secure Boot and APDP](README.md)

![Secure boot flow](Secure_Boot_Flow.png)

Secure boot means the chip runs only images signed by **your** key. The anchor is a hash of your root certificate burned into QFPROM fuses. The boot ROM (PBL) trusts nothing else.

## 1. The boot chain and what each stage checks

| Stage | Where it lives | Checks before running the next stage |
|---|---|---|
| PBL (boot ROM) | Inside the SoC, cannot change | Hashes the root certificate in the XBL signature, compares it with **PK hash 0** in fuses, then verifies the XBL signature |
| XBL + `xbl_config` | Boot storage (SPI NOR on the Dragon Q6A) | DDR init; verifies TZ, hypervisor, devcfg, AOP, CPUCP and other firmware |
| TZ (QTEE), hyp, devcfg | Boot storage | QTEE sets up the secure world; the debug policy (APDP) is applied during this phase |
| UEFI (`uefi.elf`) | Boot storage | Last stage covered by the Qualcomm signing chain |
| systemd-boot / UKI → Linux | EFI partition | Only if **UEFI Secure Boot** is also turned on (PK / KEK / db variables); not enabled by default in Qualcomm Linux |

The image names match a Qualcomm Linux QCS6490 build: `xbl.elf`, `xbl_config.elf`, `tz.mbn`, `hypvm.mbn`, `devcfg.mbn`, `aop.mbn`, `cpucp.elf`, `uefi.elf`, `multi_image.mbn` and others.

So there are **two layers**: Qualcomm secure boot (fuses → firmware up to UEFI) and, optionally, UEFI Secure Boot (UEFI → bootloader, kernel, initrd). A fully trusted Linux needs both, plus dm-verity or a signed root filesystem.

## 2. QCS6490 fuses that matter

From Qualcomm's public "Set the QFPROM fuses" page, QCS5430/QCS6490 tab. The addresses are public; still double-check them against the page before generating anything.

| Group | Fuse | Address / bit | Purpose |
|---|---|---|---|
| Root of trust | PK hash 0 [383:0] | 0x780248 | SHA-384 of your root certificate |
| Secure boot | OEM_SECURE_BOOT1/2/3_PK_HASH_IN_FUSE | 0x780728 bits 4 / 12 / 20 | Use the fused OEM hash as the root for each configuration |
| Secure boot | OEM_SECURE_BOOT1/2/3_AUTH_EN | 0x780728 bits 5 / 13 / 21 | Turn on signature checking (config 1 covers apps and peripheral images) |
| IDs | OEM_HW_ID, OEM_PRODUCT_ID | 0x7801CC | Bind signed images to your hardware and product |
| Anti-rollback | ANTI_ROLLBACK_FEATURE_EN[0..3] | 0x7801D4 bits 32–35 | Boot, TZ apps, PIL subsystems, MSA |
| Debug | APPS_DBGEN_DISABLE / APPS_NIDEN_DISABLE | 0x7801C4 bits 38 / 39 | Close application-processor JTAG / non-invasive debug |
| Debug | SHARED_QSEE_SPIDEN / SPNIDEN_DISABLE | 0x7801C0 bits 30 / 31 | Close secure-world (QTEE) debug |
| Debug | SHARED_NS / MSS / CP / MISC debug disables | 0x7801C4 bits 32–37, 40 | Close the other debug domains |
| Hardening | WDOG_EN, EKU_ENFORCEMENT_EN | 0x7801C0 bit 14, 0x7801C8 bit 30 | Watchdog can't be turned off by GPIO; enforce certificate EKU |
| Lock | Write-disable for PK hash, OEM config, secure boot, FEC, read permissions | 0x7801B0 | Nobody can change these fuses later |
| Secret | Secondary key derivation key [255:0] + read/write disable | 0x780738 | Device-unique key input; unreadable after provisioning |

Qualcomm splits provisioning into two stages:

| Stage | What it blows | Result |
|---|---|---|
| **Stage 1: basic secure boot** | PK hash 0, OEM HW/product ID, SECURE_BOOT1/2/3 PK_HASH_IN_FUSE + AUTH_EN | Only signed images boot; debug still open |
| **Stage 2: complete secure boot** | Stage 1 + FEC, watchdog, all debug disables, EKU enforcement, anti-rollback, key-derivation key, write and read locks | Production state: debug closed (open again only with [APDP](APDP-Debug-Policy-Flow.md)), fuses locked |

## 3. The flow, step by step

### Step 1: OEM ID
Get one from Qualcomm, or use `0` for practice.

### Step 2: Keys and certificates
Create a root CA and an attestation (signing) CA. Qualcomm's guide uses OpenSSL 1.1.1g with a local signer and names the files `qpsa_rootca.cer`, `qpsa_attestca.cer` and `qpsa_attestca.key`. Qualcomm warns that local keys are exposed on the signing machine. For a real product, keep them in an HSM or use Qualcomm's signing service.

### Step 3: Root certificate hash

```bash
openssl dgst -sha384 OEM-KEYS/qpsa_rootca.cer > sha384rootcert.txt
```

This value becomes `--fuse-pk-hash-0`.

### Step 4: Sign the boot images
SecTools v2 is in the meta build at `<chipset>.LE.x/common/sectoolsv2/ext/Linux/sectools` (minimum version 1.43). Qualcomm has also published SecTools on the Qualcomm Software Center. The security profile for this chip is `kodiak_security_profile.xml`. It lists the image IDs and which images must be signed.

```bash
# One image (example: TrustZone)
$SECTOOLS secure-image --sign <path>/tz.mbn --image-id=TZ \
  --security-profile <meta>/common/sectoolsv2/kodiak_security_profile.xml \
  --oem-id=0x0 --oem-product-id=0xabcd --anti-rollback-version=0x0 \
  --signing-mode=LOCAL \
  --root-certificate=OEM-KEYS/qpsa_rootca.cer \
  --ca-certificate=OEM-KEYS/qpsa_attestca.cer --ca-key=OEM-KEYS/qpsa_attestca.key \
  --outfile signed/tz.mbn

# Whole meta build in one go
$SECTOOLS metabuild-secure-image --image-finder <meta>/common/build/app/image_finder.py \
  --chipset <chipset> --storage ufs --outdir signed/ <same OEM, cert and key options>

# Check what you produced
$SECTOOLS secure-image --inspect signed/tz.mbn   # check the exact option with: $SECTOOLS secure-image --help
```

### Step 5: Generate the fuse blower `sec.elf`
Stage 1 example from Qualcomm's public page, with placeholders:

```bash
$SECTOOLS fuse-blower --generate \
  --security-profile <meta>/common/sectoolsv2/kodiak_security_profile.xml \
  --fuse-pk-hash-0=<sha384 of qpsa_rootca.cer> \
  --fuse-oem-secure-boot1-pk-hash-in-fuse --fuse-oem-secure-boot1-auth-en \
  --fuse-oem-secure-boot2-pk-hash-in-fuse --fuse-oem-secure-boot2-auth-en \
  --fuse-oem-secure-boot3-pk-hash-in-fuse --fuse-oem-secure-boot3-auth-en \
  --fuse-oem-hw-id=0x0001 --fuse-oem-product-id=0xabcd \
  <signing options> --outfile basic_sec.elf
```

For Stage 2, copy the complete flag list from Qualcomm's [Sign and flash the images](https://dragonwingdocs.qualcomm.com/System/Security/sign-and-flash-the-images) page rather than typing it. It is long, and the write-disable flags are final.

### Step 6: Flash the signed images *without* `sec.elf`, and check that it boots
If the board doesn't boot with signed images while unfused, it will never boot after fusing.

### Step 7: Flash `sec.elf` and reboot
In the right `rawprogramX.xml`, find the entry with `label="secdata"` and set `filename="sec.elf"`. Flash with the Qualcomm tools (QDL / PCAT), or with `edl-ng ... rawprogram` on the Dragon Q6A. On the next boot the fuses are blown. **This cannot be undone.**

Before this step, make sure the device is **not** RPMB-provisioned. RPMB is provisioned with production keys automatically after the secure-boot fuses are blown.

### Step 8: Verify
Follow Qualcomm's "Verify the security configurations" section. Then confirm that an **unsigned** or wrongly signed image is rejected; that negative test is the real proof. After secure boot is on, flash only through VIP (validated image programming).

## Safe practice path (no fuses blown)

You can learn the full flow on a Dragon Q6A without any risk:

1. Enter EDL (hold the EDL button, power on, release) and back up the SPI NOR firmware with `edl-ng` (see Radxa's "Flashing BIOS Firmware" page).
2. Generate test keys, compute the SHA-384 root hash, and sign one image with `--signing-mode=LOCAL`.
3. Run `sectools secure-image --inspect` on Radxa's original image and on your signed one. Compare the hash segment, certificate chain, OEM ID and anti-rollback version.
4. Generate `basic_sec.elf`, inspect it, and **don't flash it**.
5. Turn on **UEFI Secure Boot** only (PK/KEK/db, signed systemd-boot and UKI). It is software-only and reversible, so it is the right place to practise "a signed boot chain rejects an unsigned kernel".
6. Write your observations in this folder.

## Common mistakes

| Mistake | Result |
|---|---|
| Fusing before every boot image (including Radxa's SPI firmware) is signed with your key | Board will not boot |
| Wrong PK hash (SHA-256 instead of SHA-384, or the hash of the wrong certificate) | Board will not boot |
| Stage 2 write-disables blown with wrong IDs | Wrong values locked forever |
| Losing the root key | No more updates can ever be signed for that device |
| RPMB provisioned before fusing | Secure storage keys don't match the production state |
| Anti-rollback version bumped too early | Older (and recovery) images refused |

## Sources

- Qualcomm Dragonwing: [Enable secure boot](https://dragonwingdocs.qualcomm.com/System/Security/enable-secure-boot)
- Qualcomm Dragonwing: [Sign and flash the images](https://dragonwingdocs.qualcomm.com/System/Security/sign-and-flash-the-images)
- Qualcomm Dragonwing: [Set the QFPROM fuses](https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses) (QCS5430/QCS6490 tab)
- Qualcomm Dragonwing: [Security tools (SecTools v2)](https://dragonwingdocs.qualcomm.com/System/Security/security-tools)
- Qualcomm Linux: [QFPROM fuse appendix](https://docs.qualcomm.com/doc/80-70018-11/topic/appendix-fuse-configurations.html)
- Qualcomm Linux: [Configure and secure boot with systemd-boot and UKI](https://docs.qualcomm.com/bundle/publicresource/80-80020-27/topics/configure_and_secure_boot_with_systemd_boot_and_uki.md)
- Radxa: [Flashing BIOS firmware](https://docs.radxa.com/en/dragon/q6a/low-level-dev/spi-fw) and [Entering EDL mode](https://docs.radxa.com/en/dragon/q6a/hardware-use/edl)
- RidgeRun: [Qualcomm Dragonwing secure boot guide](https://developer.ridgerun.com/wiki/index.php/Qualcomm_Dragonwing_Technical_Guide/Security_Features/Secure_Boot)
