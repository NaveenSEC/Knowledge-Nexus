# QNX source code: what is open source and what is closed source

[← QNX](README.md) · Related: [QNX in 2026 (PDF)](QNX-Latest-2026.pdf) · [Command reference](QNX-Commands.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

**Short answer:** the QNX OS itself (kernel, process manager, C library, filesystems, core services, security tools) is **closed source**. You get source for **board support code** (under QNX's licence, not open source) and for the **open-source projects** QNX uses or ports.

## Legend

| Mark | Meaning |
|---|---|
| 🟢 **Open source** | Source is public under an open-source licence (GPL, BSD, MIT, Apache …). You may read, change and redistribute under that licence |
| 🟡 **Source available** | You get the source with a QNX product (e.g. a BSP) under QNX's licence. You can read and modify it for your product, but it is **not** open source |
| 🔴 **Closed source** | Binary only. No public source; source access only for qualified customers/partners under agreement with QNX |

## Classification table

| S.No | Component | Status | Where / licence | Notes |
|---|---|---|---|---|
| 1 | **`procnto`**: microkernel + process manager | 🔴 Closed | Binary in SDP 8.0 | The core of QNX OS 8.0. Neutrino 6.x source was published in 2007 and withdrawn after the RIM purchase |
| 2 | **C library** (`libc.so`) and other core QNX libraries | 🔴 Closed | Binary + headers in SDP | Headers in `$QNX_TARGET/usr/include` are what you can read |
| 3 | **Filesystems**: `fs-qnx6.so`, `fs-dos.so`, IFS server, `mount_ifs` | 🔴 Closed | Binary in SDP | |
| 4 | **Core services**: `slogger2`, PPS, `pipe`, `random`, SLM, PLMS | 🔴 Closed | Binary in SDP | |
| 5 | **Security tools**: `secpol*`, pathtrust, QNX Trusted Disk (QTD) | 🔴 Closed | Binary in SDP | Documented in the QNX OS System Security Guide |
| 6 | **Screen** graphics and windowing | 🔴 Closed | Binary in SDP / board support packages | A Screen Driver Development Kit (headers + static libs) came with 8.0.5 |
| 7 | **QNX OS for Safety, Hypervisor (for Safety), Alloy Kore, QNX Cabin** | 🔴 Closed | Commercial products | |
| 8 | **Build tools**: `mkifs`, `dumpifs`, `mkqfs`, `mkqnximage` | 🔴 Closed | Binary on the host | `mkifs` and `dumpifs`, for example, check for a valid QNX licence before running |
| 9 | **Momentics IDE** / QNX tooling | 🔴 Closed | Host install | The IDE is built on the open-source Eclipse platform; QNX's plug-ins are proprietary |
| 10 | **BSP startup code** (`startup-bcm2711-rpi4`, startup library) | 🟡 Source available | In the Pi 4 BSP: `$BSP_ROOT_DIR/src/hardware/startup/...` | You build it yourself in Route C of the [build page](Build-QNX-Image-Raspberry-Pi-4.md#route-c-build-the-boot-image-yourself-with-the-bsp) |
| 11 | **BSP drivers** (e.g. SD card, serial, SPI on the Pi 4) | 🟡 Source available for many; some binary-only | In the BSP; each BSP's release notes say "binary" or "binary and source" per driver | Check the "What's included" list of your BSP |
| 12 | **Network stack `io-sock`** | 🔴 QNX build closed; 🟢 based on open-source FreeBSD | FreeBSD code is BSD-licensed upstream | 8.0.5 moved its FreeBSD base from 13.5 to 14.3. I found no public QNX source of the io-sock port itself |
| 13 | **Command-line utilities** (`ls`, `time`, …) | 🟢 Toybox is open source upstream | Toybox (0BSD licence) | Several QNX 8.0 utilities are marked "POSIX, toybox" in the Utilities Reference |
| 14 | **Compiler toolchain**: GCC, binutils, GDB | 🟢 Open source (GPL) | Shipped in SDP; QNX's `qcc` driver around them is QNX's own | GPL source is obtainable for the GPL parts per the GPL |
| 15 | **Rust for QNX** | 🟢 Upstream targets open source; QNX-adapted `rustc` in SDP; 🔴/commercial qualified toolchain (Ferrocene) | Rust (MIT/Apache-2.0) has `aarch64-unknown-nto-qnx800` and `x86_64-pc-nto-qnx800` targets | Tier 3 upstream; Ferrocene 26.08 adds TÜV SÜD-qualified QNX 8.0 targets |
| 16 | **OpenSSL** (used by `mkifs`, `mount_ifs`, …) | 🟢 Open source | Apache-2.0 upstream | |
| 17 | **Mesa 3D GPU drivers for Raspberry Pi** | 🟢 Open source upstream (MIT) | Delivered as a QNX Screen board-support package | QNX's packaging/integration is QNX's |
| 18 | **Open-source ports** (bash, vim, mosquitto, SDL, OpenCV …) | 🟢 Open source | github.com/qnx-ports (build scripts in `build-files`); open-source dashboard | Under each project's original licence |
| 19 | **Custom Target Image (CTI) build system** for the Pi | 🟢 Public repo | gitlab.com/qnx/custom-target-image-builds/repo | Check its `LICENSE` file; it downloads closed QNX packages using your licence |
| 20 | **Sample apps and demos** | 🟢 Public repos | gitlab.com/qnx, github.com/Qnx | Licence per repository |
| 21 | **Old QNX Neutrino 6.x source** (2007–2010) | ⚠ Was "source available" (not open source), then withdrawn | Not offered any more | Copies circulate unofficially. **Don't use them**: old version, licence risk |

**How to learn both kinds step by step:** [Learn QNX internals](Learn-QNX-Internals.md).

## Rules of thumb

- **"Ships as source with a QNX product" is not "open source".** BSP code is 🟡: fine to study and change for your board, but you can't publish it as your own open-source project.
- **Need to look inside a 🔴 component?** Use the documentation (System Architecture guide, *Getting Started with QNX*), the headers, and observation on the live system (`pidin`, `tracelogger`, System Profiler). Read the licence before you reverse-engineer any QNX binary.
- **More source access** is a commercial or academic agreement with QNX/BlackBerry, through your university or employer.
- **In this repo:** link to QNX downloads, never copy QNX binaries, BSP source or SDP files into Git. Keep the same NDA discipline as for the Qualcomm and Renesas material.

## References

- QNX press release (2007), *QNX Publishes Neutrino Source Code*: https://www.qnx.com/news/pr_2471_1.html
- QNX community, *Updated QNX Source Access Policy FAQ* (2010): https://community.qnx.com/sf/wiki/do/viewPage/projects.community/wiki/UpdatedQNXSourceAccessPolicyFAQ
- The Register, QNX 8 non-commercial edition and source history (2024): https://www.theregister.com/2024/11/11/qnx_8_freeware/
- QNX open-source ports: https://github.com/qnx-ports · https://github.com/Qnx · porting guide: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/port_Existing_ports.html
- QNX SDP 8.0.5 release notes (io-sock FreeBSD base, Screen DDK): https://www.qnx.com/developers/docs/relnotes8.0/com.qnx.doc.release_notes/topic/8.0.5_prod_release_notes/8.0.5_rn.html
- QNX Pi 4 BSP User's Guide (startup source location, driver list): https://www.qnx.com/developers/docs/BSP8.0/
- Rust `nto-qnx` platform support: https://doc.rust-lang.org/stable/rustc/platform-support/nto-qnx.html
- QNX licensing options (QNX Everywhere): https://blackberry.qnx.com/en/products/qnx-everywhere/licensing
