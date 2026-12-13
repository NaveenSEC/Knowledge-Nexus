# Ways to build Linux: Yocto, Buildroot and the alternatives

> [!WARNING]
> **Heads-up: how this content was made.** This page was put together from **publicly available documents** (project manuals, release notes, vendor pages) **with the help of Claude (Anthropic's AI assistant)**. Versions and dates were checked on 13 Dec 2026, but projects move fast: confirm against the official docs before you rely on a detail for a product.

"Building Linux" can mean four very different things:

1. **Compile only the kernel** and drop it onto an existing distro.
2. **Assemble an image from a binary distro** (Debian, Ubuntu, Fedora …) that someone else already compiled.
3. **Build the whole system from source** with a build system (Yocto, Buildroot, PTXdist, OpenWrt).
4. **Build an immutable / image-based OS** that updates as one unit (Ubuntu Core, bootc, balenaOS, NixOS …).

This page explains why embedded and automotive teams use a build system at all, lists every common approach in tables, and helps you pick one. The hands-on Pi 4 build (Buildroot) is in [Build a Linux image for Raspberry Pi 4](Build-Linux-Image-Raspberry-Pi-4.md).

---

## 1. Why we need a build system (and not just "install Ubuntu")

On a laptop you install a ready-made distro. On an ECU, gateway or IoT device that is usually the wrong answer:

| Need | Why a desktop distro struggles | What a build system gives you |
|---|---|---|
| **Small footprint** | Thousands of packages, GBs of disk, slow boot | Only what you list: a few MB rootfs, boot in seconds |
| **Cross-compilation** | Distro binaries exist only for common CPUs and options | Builds a toolchain for *your* CPU, ABI, FPU and libc |
| **Reproducibility** | `apt upgrade` today ≠ `apt upgrade` next year | Same metadata + same sources ⇒ same image, years later |
| **Long product life** (10–15 years in a car) | Distro EOL decides your schedule | You pin versions and backport fixes yourself (or with an LTS) |
| **Security & compliance** | Hard to know exactly what is inside | SBOM, CVE check, licence manifest per image (needed for UN R155/R156, ISO/SAE 21434, CRA) |
| **Secure boot / verified rootfs** | Generic signing keys, writable rootfs | Your keys, read-only rootfs, dm-verity, signed FIT, A/B updates |
| **Board support** | Vendor BSP patches rarely in a distro | BSP layers / defconfigs carry kernel, bootloader and firmware for the board |
| **Licence control** | GPLv3 and copyleft pulled in silently | You can block licences (e.g. `INCOMPATIBLE_LICENSE` in Yocto) and ship source archives |

**Rule of thumb:** prototype on Raspberry Pi OS / Debian; ship products from a build system or a controlled image builder.

---

## 2. The four families at a glance

| Family | How it works | Examples | Built from | Typical user |
|---|---|---|---|---|
| **A. Source-based build systems** | Download sources → build toolchain → build every package → make image | **Yocto/OpenEmbedded**, **Buildroot**, PTXdist, OpenWrt buildroot | Source | Embedded, automotive, industrial products |
| **B. Binary distro image builders** | Take ready `.deb`/`.rpm` packages → install into a rootfs → make image | debootstrap / mmdebstrap, debos, ELBE, Isar, pi-gen, osbuild / image-builder, Alpine mkimage, KIWI | Binary packages | Gateways, prototypes, "Debian on a board" products |
| **C. Immutable / image-based OS** | Whole OS is one versioned image; apps in containers or snaps; atomic A/B updates | Ubuntu Core, Fedora IoT / bootc, balenaOS, Torizon OS, NixOS, Bottlerocket, Flatcar | Mostly binary (some are Yocto inside) | Fleets of connected devices |
| **D. Manual / from scratch** | You cross-compile toolchain, kernel, BusyBox, init by hand | Linux From Scratch, crosstool-NG + kernel + BusyBox + initramfs | Source | Learning, tiny one-off systems |

```
                     more control, more work ───────────────────────────────►
  D. by hand ◄───── A. Buildroot ───── A. Yocto ───── B. Debian builders ───── C. Immutable OS
  learn everything  simple, small      layers, SBOM,    familiar packages,       updates & fleet
                                       huge ecosystem   fast to start            management built in
```

---

## 3. Source-based build systems (family A)

| # | Tool | What it is | Current status (Dec 2026) | Strengths | Weaknesses | Best for |
|---|---|---|---|---|---|---|
| 1 | **Yocto Project / OpenEmbedded** | A framework (BitBake + recipes in **layers**) that builds your *own* distribution, SDK and images | **6.0 "Wrynose" LTS** (May 2026, supported to Apr 2030); **5.0 "Scarthgap" LTS** to Apr 2028; 6.1 "Blacksail" (Oct 2026, short support) | Industry standard; every SoC vendor ships a BSP layer; package feeds, SDK/eSDK, SBOM (SPDX), `cve-check`, licence manifests, sstate cache, multiconfig | Steep learning curve; first build takes hours and 100+ GB; debugging recipes takes practice | Automotive (AGL), industrial, any product with a vendor BSP |
| 2 | **Buildroot** | Kconfig + Makefiles that build toolchain, kernel, bootloader and one rootfs image | **LTS every 2 years, supported 3 years** (2025.02.x LTS); quarterly releases in between (2026.02 added better SBOM) | Very simple (`make menuconfig; make`); fast; tiny images; easy to understand end to end; CycloneDX SBOM + in-tree vulnerability scan | No package manager on target (rebuild image to change anything); less suited to big product families | Small devices, boot-time work, learning, single-purpose appliances |
| 3 | **PTXdist** (Pengutronix) | Kconfig-based like Buildroot, with packages (ipkg) and a BSP concept | Active, monthly releases | Clean, deterministic; good BSP structure | Smaller community | Industrial boards (mainly in Germany) |
| 4 | **OpenWrt build system** | Buildroot-derived system for routers | Active, roughly yearly stable releases | Package feeds (opkg/apk), great networking stack, UCI config | Focused on network devices | Routers, gateways, Wi-Fi access points |
| 5 | **Isar** (Siemens / ilbers) | **BitBake + Debian binary packages**: Yocto-style layers, but builds a Debian image | Active; used in Siemens and CIP projects | Yocto workflow with Debian's packages and security updates | Less flexible than building from source | Teams that want Debian + reproducible layered builds |
| 6 | **ELBE** (Linutronix) | Debian-based image builder driven by one XML file | Active | Simple, reproducible Debian images, source CDs for licence compliance | Debian only | Industrial Debian products |

### Yocto in one picture

```
 layers (meta-*)          BitBake                              output (tmp/deploy/)
 ─────────────────        ─────────────────────────────        ─────────────────────────
 openembedded-core  ┐     fetch → unpack → patch →             images/  *.wic, *.rootfs.ext4,
 meta-yocto (poky)  ├──►  configure → compile → install →  ──►          Image, *.dtb, u-boot
 meta-raspberrypi   │     package (rpm/ipk/deb) → rootfs →     ipk/rpm/ package feed
 meta-security      │     image   (all cached in sstate)       sdk/     cross SDK
 meta-mylayer       ┘                                          spdx/    SBOM, licences, CVE
```

Key words:

| Term | Meaning |
|---|---|
| **Recipe** (`.bb`) | How to fetch and build one piece of software; `.bbappend` changes someone else's recipe |
| **Layer** (`meta-*`) | A folder of recipes + config. Keep BSP, distro and your product in separate layers |
| **MACHINE** | The board (e.g. `raspberrypi4-64`) |
| **DISTRO** | The policy (init system, libc, features), e.g. `poky` |
| **Image** | A recipe that lists packages (`core-image-minimal`, your `my-product-image`) |
| **sstate cache** | Re-uses built outputs: second build takes minutes |
| **Poky** | The Yocto reference distro. ⚠ From 6.0 Wrynose there is **no combined `poky` git repo** any more: you get `bitbake` + `openembedded-core` (+ `meta-yocto`) separately, set up with **`bitbake-setup`** |

Changes in 6.0 that bite people migrating from Scarthgap: default init is now **systemd**, SPDX 2.2 support was removed, default config templates were moved out of meta-poky, and the U-Boot config flow changed. Read the [6.0 migration notes](https://docs.yoctoproject.org/6.0/migration-guides/release-6.0.html).

### Try Yocto on the Pi 4 (VirtualBox Ubuntu is fine, give it 150 GB+ disk and 8 GB+ RAM)

```bash
# 1. Host packages: see "Required packages for the build host" in the Yocto manual for your Ubuntu version
# 2. Get BitBake and run the setup tool (6.0 Quick Build flow)
git clone https://git.openembedded.org/bitbake
./bitbake/bin/bitbake-setup init        # interactive: pick the wrynose (6.0) config, distro poky
source <the-folder-it-created>/build/init-build-env   # the tool prints the exact path

# 3. Add the Raspberry Pi BSP layer (use the branch that matches your release)
git clone -b <release-branch> https://git.yoctoproject.org/meta-raspberrypi ../meta-raspberrypi
bitbake-layers add-layer ../meta-raspberrypi

# 4. Choose the board and build
echo 'MACHINE = "raspberrypi4-64"' >> conf/local.conf
echo 'ENABLE_UART = "1"'           >> conf/local.conf
bitbake core-image-minimal
# → tmp/deploy/images/raspberrypi4-64/core-image-minimal-raspberrypi4-64.rootfs.wic.bz2
bzcat ...wic.bz2 | sudo dd of=/dev/sdX bs=4M conv=fsync   # ⚠ check /dev/sdX twice
```

> Commands follow the public Quick Build and meta-raspberrypi README. Folder names created by `bitbake-setup` differ by choice, so copy the path it prints. Not yet run on the lab Pi.

Useful once it builds:

| Command | What you learn |
|---|---|
| `bitbake -e core-image-minimal \| grep ^IMAGE_INSTALL=` | Which packages go into the image |
| `bitbake-layers show-layers` / `show-appends` | Layer priorities and who changes what |
| `bitbake -g core-image-minimal` | Dependency graph (`task-depends.dot`) |
| `devtool modify <recipe>` | Edit a package's source in a workspace |
| `bitbake core-image-minimal -c populate_sdk` | Cross SDK for app developers |
| `INHERIT += "cve-check"` (or the 6.x VEX/SPDX tooling) | CVE report for every package |
| `tmp/deploy/spdx/` | SBOM for the image |

---

## 4. Binary distro image builders (family B)

You don't compile packages: you install already-built, signed packages from a distro and script the image.

| # | Tool | Distro | Input | Notes |
|---|---|---|---|---|
| 1 | **debootstrap / mmdebstrap** | Debian / Ubuntu | Command line | Makes a bare rootfs; you add kernel, bootloader, partitioning. `mmdebstrap` is faster and can run unprivileged |
| 2 | **debos** | Debian | YAML recipe | Runs the steps in a small VM; used by Collabora and Apertis |
| 3 | **pi-gen** | Raspberry Pi OS | Stage scripts | The tool that builds the official Raspberry Pi OS images; fork it to make your own |
| 4 | **rpi-image-gen** | Raspberry Pi OS | YAML config | Newer Raspberry Pi tool for custom, smaller Pi images |
| 5 | **Isar / ELBE** | Debian | BitBake layers / XML | See family A table: reproducible Debian products |
| 6 | **osbuild / image-builder** | Fedora, CentOS Stream, RHEL | Blueprint (TOML) | Also used by the CentOS Automotive SIG (`automotive-image-builder`) for in-vehicle images |
| 7 | **KIWI** | openSUSE / SLE | XML/YAML | SUSE's appliance builder |
| 8 | **Alpine mkimage / alpine-make-rootfs** | Alpine (musl + BusyBox) | Script | Very small images; popular for containers and tiny gateways |
| 9 | **Vendor SDK images** | Ubuntu / Debian | Vendor scripts | e.g. Radxa builds its Debian-based images for boards like the Dragon Q6A with its own SDK tooling |

**Pros:** fast (minutes), familiar `apt`, distro handles security updates.
**Cons:** bigger images, less control over compile options, you depend on the distro's lifecycle and CPU support.

---

## 5. Immutable / image-based OS (family C)

These care most about **how the device updates in the field**: the rootfs is read-only, the whole OS updates atomically (A/B or OSTree), and apps run as containers or snaps.

| # | OS | Built with | Update model | Notes |
|---|---|---|---|---|
| 1 | **Ubuntu Core** | Ubuntu snaps | Transactional snaps, auto rollback | Strict confinement; full-disk encryption with TPM/secure boot on supported HW |
| 2 | **Fedora IoT / bootc** | rpm-ostree / bootable containers | OS shipped *as an OCI container image* | `bootc` lets you build the OS with a Containerfile |
| 3 | **balenaOS** | **Yocto** inside | A/B host OS, Docker apps | Fleet management via balenaCloud or open-source openBalena |
| 4 | **Torizon OS** (Toradex) | **Yocto** inside | OSTree + Aktualizr (Uptane) | Uptane is the automotive OTA security framework |
| 5 | **NixOS** | Nix (functional package manager) | Generations, instant rollback | Fully declarative, strong reproducibility; cross-compiling to Arm works but is less mainstream |
| 6 | **Bottlerocket / Flatcar** | Own build (Bottlerocket uses Rust tooling; Flatcar Gentoo-based) | A/B partitions | Container hosts in the cloud, but good ideas for embedded |

Many products **combine** families: Yocto (A) builds the OS, and an update framework such as **SWUpdate, RAUC, Mender** or **OSTree** adds the A/B update model of family C.

---

## 6. Manual / from scratch (family D)

| Step | Tool | You learn |
|---|---|---|
| 1. Toolchain | **crosstool-NG** (or a prebuilt Arm GNU toolchain) | gcc, binutils, libc (glibc/musl), sysroot |
| 2. Bootloader | U-Boot (or the Pi firmware directly) | How the kernel is loaded, DTB, boot args |
| 3. Kernel | `make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- defconfig Image dtbs` | Kconfig, drivers, device tree |
| 4. Userspace | BusyBox (`make defconfig; make install`) | init, shell, core utilities |
| 5. Root filesystem | initramfs (`cpio`) or ext4 | `/init`, `/dev`, mounts |
| 6. Glue | Your own scripts | Everything a build system normally automates |

The repo's Buildroot lab already does a mini version of this: see `boot-time-lab/init` and `make_extras.sh` in [the Pi 4 build page](Build-Linux-Image-Raspberry-Pi-4.md). The full guided version is **Linux From Scratch** (linuxfromscratch.org).

---

## 7. Big comparison table

| Criterion | Manual (D) | Buildroot | Yocto | Isar / ELBE | Debian builders (debos, pi-gen) | Immutable OS (Ubuntu Core, balena, Torizon) |
|---|---|---|---|---|---|---|
| Builds from | Source | Source | Source | Debian binaries | Debian binaries | Mostly binaries |
| First build time | Hours of your time | 15–60 min | 2–6 h (then minutes with sstate) | 20–60 min | 5–30 min | Minutes (image is mostly ready) |
| Disk for build | Few GB | 10–20 GB | 100–200 GB | 20–40 GB | 5–20 GB | Small |
| Minimum image | ~2 MB | ~2–10 MB | ~10–50 MB | ~100 MB+ | ~300 MB+ | ~200 MB+ |
| Package manager on target | No | No | Optional (rpm/ipk/deb) | apt | apt | snaps / containers |
| Reproducible builds | You own it | Good | Very good (tested upstream) | Good | Depends on snapshot mirrors | Vendor-controlled |
| SBOM / CVE tooling | None | CycloneDX + vuln scan | SPDX + CVE/VEX + licence manifests | Debian metadata | Debian metadata | Vendor tools |
| Vendor BSP support | None | Some defconfigs | **Every major SoC vendor** | Debian kernel / custom | Vendor images | Selected boards |
| OTA updates | DIY | Add SWUpdate/RAUC | Layers for SWUpdate, RAUC, Mender, OSTree | Add SWUpdate/RAUC | apt or add tools | **Built in** |
| Learning curve | Very steep but very educational | Easy | Steep | Medium | Easy | Easy |
| Long-term support | You | 3-year LTS | 4-year LTS (+ CIP / vendor) | Debian LTS / CIP | Debian / Ubuntu LTS | Vendor subscription |

---

## 8. Where each one is used (embedded / automotive view)

| Domain | Typical choice | Example |
|---|---|---|
| Automotive infotainment / IVI | Yocto | **Automotive Grade Linux (AGL)** is Yocto-based |
| Automotive with a commercial distro | Yocto- or Ubuntu-based commercial distros; Red Hat In-Vehicle OS (osbuild) | Safety-oriented Linux distributions from automotive vendors |
| Telematics / gateway | Yocto or Debian (Isar) | SoC vendor BSP + SWUpdate/RAUC |
| SoC vendor BSPs | Yocto | NXP i.MX, TI Processor SDK, STM32MP OpenSTLinux, Renesas R-Car, **Qualcomm Linux (meta-qcom)** |
| Small sensors / single-purpose | Buildroot | Boot in < 2 s, few MB |
| Routers / Wi-Fi | OpenWrt | |
| Industrial with 10+ year support | Debian via Isar/ELBE + **CIP** (Civil Infrastructure Platform) kernel | Siemens, Toshiba, Hitachi products |
| Fleets of connected devices | balenaOS, Torizon, Ubuntu Core, Mender + Yocto | |
| Learning / research | Buildroot, then Yocto; LFS for depth | This repo's labs |

---

## 9. How to choose

```
Do you have a SoC vendor BSP that only ships as Yocto layers?
 ├─ yes ─► Yocto (add meta-security, an OTA layer, keep your own meta-<product>)
 └─ no
     ├─ Tiny, single-purpose, fast boot, small team? ─► Buildroot
     ├─ Want Debian packages + security updates?
     │     ├─ need reproducible layered builds ─► Isar (or ELBE)
     │     └─ quick prototype / gateway        ─► debos / pi-gen / mmdebstrap
     ├─ Many devices, OTA + containers is the main job? ─► balenaOS / Torizon / Ubuntu Core / bootc
     └─ Want to understand every byte? ─► by hand (crosstool-NG + kernel + BusyBox), then move to Buildroot
```

**For your boards:**

| Board | Easiest start | Product-style build |
|---|---|---|
| Raspberry Pi 4 | Raspberry Pi OS (pi-gen), Buildroot `raspberrypi4_64_defconfig` | Yocto + `meta-raspberrypi` |
| Radxa Dragon Q6A (QCS6490) | Radxa's Debian/Ubuntu image | Yocto with Qualcomm's public `meta-qcom` layers (check board support for the Q6A first) |
| STM32 B-U585I-IOT02A | — not Linux (Cortex-M33, no MMU); use Zephyr / FreeRTOS / TF-M | — |

---

## 10. Security checklist for any Linux build

| Check | Yocto | Buildroot | Debian-based |
|---|---|---|---|
| SBOM generated per image | SPDX in `tmp/deploy/spdx` | `make show-info` / CycloneDX tooling | `dpkg -l`, syft, Debian SBOM tools |
| CVE scan | cve-check / VEX | in-tree vulnerability scan, security.buildroot.org | debsecan, Debian security tracker |
| Licence manifest & source archive | `tmp/deploy/licenses`, `archiver` class | `make legal-info` | `apt source`, ELBE source CD |
| Reproducible build | `reproducible` defaults, test with `oe-selftest -r reproducible` | `BR2_REPRODUCIBLE` | snapshot.debian.org pinning |
| Secure boot chain | Signed U-Boot/FIT, `meta-security`, vendor signing classes | U-Boot FIT signing options | shim / vendor boot |
| Read-only rootfs + dm-verity | `read-only-rootfs` image feature, dm-verity classes | squashfs/erofs + veritysetup post-image script | `overlayroot`, custom |
| Hardening flags | `security_flags.inc` (on by default in poky) | `BR2_SSP_*`, `BR2_FORTIFY_SOURCE_*`, `BR2_RELRO_FULL` | Debian's default hardening |
| No debug in production | Remove `debug-tweaks` / empty root password, no `tools-debug` | No getty on serial without password | Remove dev packages |
| Signed OTA | SWUpdate / RAUC / Mender with signing keys | Same | Same, or apt with signed repo |

> ⚠ Keep signing keys **out of git** (the repo's `.gitignore` already blocks `*.key` and `*.pem`). In Yocto, point signing variables to a path outside the layer, for example in `local.conf` on the build machine only.

---

## 11. Suggested learning path

| Step | Do | Time |
|---|---|---|
| 1 | Cross-compile a kernel + BusyBox initramfs by hand for the Pi 4 | 1 weekend |
| 2 | Same image with Buildroot (this repo's [Pi 4 page](Build-Linux-Image-Raspberry-Pi-4.md)); measure boot time | 1 weekend |
| 3 | Yocto `core-image-minimal` for `raspberrypi4-64`; then create `meta-mylab` with one recipe (e.g. `bootmark`) | 1–2 weeks |
| 4 | Add `meta-security`, read-only rootfs, SBOM + CVE report; compare with Buildroot's | 1 week |
| 5 | Add RAUC or SWUpdate A/B updates with signed bundles | 1–2 weeks |
| 6 | Build a Debian image with debos or Isar and compare size, boot time, CVE count | 1 week |

---

## References

- Yocto Project 6.0 "Wrynose" announcement: https://www.yoctoproject.org/blog/2026/05/13/yocto-project-6-0-wrynose-is-here/
- Yocto Quick Build (6.0, `bitbake-setup`): https://docs.yoctoproject.org/6.0/brief-yoctoprojectqs/index.html
- Yocto 6.0 migration notes: https://docs.yoctoproject.org/6.0/migration-guides/release-6.0.html
- Yocto release support dates: https://endoflife.date/yocto
- meta-raspberrypi: https://git.yoctoproject.org/meta-raspberrypi
- Buildroot LTS policy: https://buildroot.org/lts.html · Buildroot manual: https://buildroot.org/docs.html
- PTXdist: https://www.ptxdist.org · OpenWrt: https://openwrt.org/docs/guide-developer/start
- Isar: https://github.com/ilbers/isar · ELBE: https://elbe-rfs.org · debos: https://github.com/go-debos/debos
- pi-gen: https://github.com/RPi-Distro/pi-gen · rpi-image-gen: https://github.com/raspberrypi/rpi-image-gen
- osbuild: https://osbuild.org · CentOS Automotive SIG: https://sigs.centos.org/automotive/
- Ubuntu Core: https://ubuntu.com/core · bootc: https://github.com/bootc-dev/bootc · balenaOS: https://www.balena.io/os · Torizon: https://www.torizon.io
- AGL: https://www.automotivelinux.org · CIP: https://www.cip-project.org
- crosstool-NG: https://crosstool-ng.github.io · Linux From Scratch: https://www.linuxfromscratch.org
