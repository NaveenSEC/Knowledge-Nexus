<!--
═══════════════════════════════════════════════════════════════════════════
  HOW TO EDIT THIS README
  • Fill in the tables marked  <!-- EDIT -->  — they're the parts that change.
  • "Lab Configuration" + "Device Inventory" + "Progress Tracker" + "Findings
    Log" are your living sections: update them as you work.
  • The methodology below is reusable for ANY device — you rarely need to
    change it. Just swap the device name / IP / firmware where noted.
  • Keep the Disclaimer and Legal sections intact.
═══════════════════════════════════════════════════════════════════════════
-->

<div align="center">

# 🛡️ Ethical Hacking Lab

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

### Embedded & IoT Vulnerability Research — from Unboxing to CVE

*A hands-on, lawful methodology for finding, validating, and responsibly disclosing
vulnerabilities in consumer IoT devices.*

![Status](https://img.shields.io/badge/status-active-success)
![Scope](https://img.shields.io/badge/scope-own--devices--only-blue)
![Disclosure](https://img.shields.io/badge/disclosure-coordinated-orange)
![Legal](https://img.shields.io/badge/jurisdiction-India-lightgrey)

</div>

---

> ## ⚖️ Disclaimer — Read First
>
> This repository documents **authorized security research** performed **only on hardware the
> researcher owns**, on an **isolated private network**, using **accounts the researcher controls**.
>
> - **Nothing here authorizes attacking systems, devices, networks, or accounts you do not own.**
> - India has **no "good-faith researcher" exemption** — unauthorized access is unlawful regardless
>   of intent (see [Legal Boundaries](#-legal-boundaries-india)).
> - All findings are handled through **coordinated disclosure** with the vendor before any public
>   release.
> - This is educational material, **not legal advice**.

---

## 🔧 Lab Configuration

<!-- EDIT: update these as your setup changes. -->

| Field | Value |
| --- | --- |
| Researcher | `<your name / handle>` |
| Contact (for disclosure) | `<email / PGP fingerprint>` |
| Analysis OS | `Kali Linux` <!-- or Debian, etc. --> |
| Isolated network subnet | `192.168.0.0/24` <!-- your lab LAN --> |
| Lab start date | `YYYY-MM-DD` |

---

## 📑 Table of Contents

1. [Device Inventory](#-device-inventory)
2. [Progress Tracker](#-progress-tracker)
3. [Findings Log](#-findings-log)
4. [Guardrails](#-guardrails)
5. [Lab Setup](#-lab-setup)
6. [Shopping List](#-shopping-list)
7. [Methodology](#-methodology)
8. [Step 1 — Firmware Analysis](#step-1--firmware-analysis-non-destructive)
9. [Step 2 — Network & Web Testing](#step-2--network--web-testing)
10. [Step 3 — UART Root Shell](#step-3--uart-root-shell-hardware)
11. [Vulnerability Classes](#-vulnerability-classes-to-hunt)
12. [Disclosure & CVE Process](#-responsible-disclosure--cve-process)
13. [Legal Boundaries (India)](#-legal-boundaries-india)
14. [References](#-references)

---

## 📦 Device Inventory

<!-- EDIT: add one row per device you acquire. Status: Planned / Ordered / In Testing / Reported / Closed. -->

| # | Device | HW Rev | Firmware | Purchase link | Status |
| --- | --- | --- | --- | --- | --- |
| 1 | TP-Link Archer AX10 | `v?` | `<version>` | [B07YP3T5H7](https://www.amazon.in/dp/B07YP3T5H7) | Planned |
| 2 | `<next device>` | | | | |

---

## ✅ Progress Tracker

<!-- EDIT: tick boxes as you go. Copy this block per device if you like. -->

**Device #1 — TP-Link Archer AX10**

- [ ] Purchased (×2 — one sealed reference)
- [ ] Bench tools acquired
- [ ] Isolated network set up
- [ ] Hardware revision recorded
- [ ] Firmware downloaded (matching rev)
- [ ] Firmware static analysis (`binwalk`, `cve-bin-tool`, grep for secrets)
- [ ] Network scan (`nmap`)
- [ ] Web/API testing (Burp)
- [ ] UART root shell obtained
- [ ] Vulnerability validated with PoC
- [ ] Reported to vendor
- [ ] CVE requested / assigned
- [ ] Published

---

## 🐞 Findings Log

<!-- EDIT: append a row whenever you confirm something. Keep PoC details in a private/separate file until disclosed. -->

| ID | Device | Class (CWE) | Severity | Status | Date | CVE |
| --- | --- | --- | --- | --- | --- | --- |
| F-001 | `<device>` | `<e.g. CWE-78>` | `<Low/Med/High/Crit>` | `<Found/Reported/Fixed>` | `YYYY-MM-DD` | `<CVE-ID or —>` |

> Status values: **Found → Reported → Acknowledged → Fixed → Published**

---

## 🚧 Guardrails

| Rule | Why |
| --- | --- |
| Own the hardware | Research only on units you bought yourself |
| Isolate the network | A dedicated router/VLAN so the device can't reach anything important |
| Your accounts only | Never enumerate or guess device IDs that could reach a stranger's device |
| No cloud attacks | The vendor's servers and other users' data are strictly out of scope |
| Coordinated disclosure | Report to the vendor first; publish only after a fix or the agreed window |
| Keep records | Log firmware versions, dates, and reproduction steps for every finding |

---

## 🧰 Lab Setup

```
┌─────────────────┐        ┌──────────────────┐        ┌─────────────────┐
│  Analysis PC    │        │  Isolated Router │        │  Target Device  │
│  (Kali/Debian)  │◄──────►│  (dedicated LAN) │◄──────►│   <your device> │
│  binwalk/Ghidra │        │   NO uplink to   │        │                 │
│  Burp / nmap    │        │   home network   │        └─────────────────┘
└────────┬────────┘        └──────────────────┘
         │ USB-UART
         ▼
   [ serial console → root shell ]
```

- **Analysis machine:** a Linux VM (Kali or plain Debian) with the software toolkit below.
- **Isolation:** a separate travel router or a VLAN so the target is sandboxed from your real network.
- **Bench:** USB-UART adapter, multimeter, logic analyzer, soldering kit (see shopping list).

---

## 🛒 Shopping List

> ⚠️ Prices approximate (INR). Also check **Robu.in** and **Flipkart** — often cheaper than Amazon.in.

### Hardware bench — Essential

<!-- EDIT: tick the Have? column as you acquire items. -->

| Have? | Item | ~Price | Purpose | Link |
| --- | --- | --- | --- | --- |
| ☐ | USB-to-UART adapter (CP2102, **3.3V**) | ₹150–300 | Serial console bridge | [Search](https://www.amazon.in/s?k=CP2102+USB+to+UART+module) |
| ☐ | FT232RL adapter (alternative) | ₹200–350 | Serial console bridge | [Search](https://www.amazon.in/s?k=FT232RL+USB+to+TTL+3.3V) |
| ☐ | Female-to-female jumper wires | ₹100 | Pad → adapter wiring | [Search](https://www.amazon.in/s?k=female+to+female+jumper+wires+dupont) |
| ☐ | Digital multimeter | ₹400–800 | Identify GND / TX / RX | [Search](https://www.amazon.in/s?k=digital+multimeter) |
| ☐ | 40-pin male header strip | ₹80 | Solder pins to UART pads | [Search](https://www.amazon.in/s?k=40+pin+male+header+strip+2.54mm) |
| ☐ | Soldering iron kit (+ solder + flux) | ₹600–1,000 | Attach headers | [Search](https://www.amazon.in/s?k=soldering+iron+kit+with+solder+flux) |

### Hardware bench — Helpful

| Have? | Item | ~Price | Purpose | Link |
| --- | --- | --- | --- | --- |
| ☐ | USB logic analyzer (8-channel) | ₹500–800 | Confirm TX pad & baud rate | [Search](https://www.amazon.in/s?k=8+channel+usb+logic+analyzer) |
| ☐ | Helping hands / PCB holder | ₹300 | Steady the board while soldering | [Search](https://www.amazon.in/s?k=helping+hands+soldering+pcb+holder) |

**Bench total:** ~₹2,500–3,500. No JTAG or flash programmer needed for UART.

### Software (all free / open-source)

| Tool | Use |
| --- | --- |
| `binwalk` + `firmware-mod-kit` | Extract & rebuild firmware images |
| Ghidra | Disassembly / decompilation |
| `qemu` + `FirmAE` / `firmadyne` | Emulate firmware for dynamic testing |
| `cve-bin-tool` | Map bundled libraries to known CVEs |
| Wireshark + `tcpdump` | Traffic capture |
| `nmap` | Service discovery |
| Burp Suite (Community) / `mitmproxy` | Intercept HTTP(S) & app traffic |

---

## 🔬 Methodology

> **Reusable for any device.** Where you see `<DEVICE_IP>` or `<firmware.bin>`, substitute your
> target's values. You rarely need to change the steps themselves.

```
Phase 1          Phase 2          Phase 3          Phase 4          Phase 5
Target    ──►    Lab      ──►     Recon &   ──►    Validate  ──►    Disclose
Selection        Setup            Analysis         (PoC)            & CVE
```

**Work non-destructively first.** Firmware and network testing need no screwdriver and find most
beginner-reachable bugs. Only open the case for UART once the software surface is exhausted —
opening voids the warranty and soldering is hard to undo. **Keep one unit sealed** as a reference.

> **⚠️ Hardware revision matters.** Many devices ship in multiple HW revisions with different
> chipsets. Read the exact version from the device sticker, then download the **matching** firmware.

---

### Step 1 — Firmware Analysis (non-destructive)

No hardware required. This often yields a finding on day one.

```bash
# 1. Download the firmware matching your exact hardware revision from the vendor site.

# 2. Extract the filesystem
binwalk -e <firmware.bin>

# 3. Scan bundled components against known CVEs
cve-bin-tool _<firmware.bin>.extracted/

# 4. Hunt for secrets in the extracted root filesystem
cd _<firmware.bin>.extracted/
grep -rniE "password|passwd|secret|api[_-]?key|BEGIN (RSA|EC) PRIVATE KEY" . 2>/dev/null
grep -rniE "telnet|debug|backdoor" ./etc 2>/dev/null

# 5. Note outdated binaries (old BusyBox/OpenSSL often carry public CVEs)
find . -name busybox -exec file {} \;
```

**Looking for:** hardcoded credentials, private keys, outdated libraries with published CVEs, debug
services left enabled, config files exposing logic you can later attack over the network.

---

### Step 2 — Network & Web Testing

The target is now on your isolated LAN.

```bash
# Map open services   (replace <DEVICE_IP> with your target, e.g. 192.168.0.1)
nmap -sV -p- -T4 <DEVICE_IP>

# Watch its traffic (optional, another terminal)
sudo tcpdump -i eth0 host <DEVICE_IP> -w capture.pcap
```

Point your browser at the admin UI through **Burp Suite** and exercise every input:

| Endpoint type | Bug class to probe |
| --- | --- |
| Diagnostics (ping, traceroute) | **Command injection** (CWE-78) |
| Login / session handling | **Auth bypass** (CWE-287) |
| File / config import-export | **Path traversal** (CWE-22) |
| Firmware upload | **Missing signature check** (CWE-347) |

**Tip:** diagnostic pages (ping an IP, run a traceroute) are where router command injection
classically hides — input often reaches a shell call unsanitized.

---

### Step 3 — UART Root Shell (hardware)

Only after the software pass. Gives you a root console on your own device.

**Find the header:** a row of **4 pads** on the PCB — **VCC, GND, TX, RX**.

| Pin | How to spot it | Connect? |
| --- | --- | --- |
| **GND** | Continuity beep to the metal shield/chassis | ✅ Yes |
| **VCC** | Steady ~3.3 V | ❌ **No — leave disconnected** |
| **TX** | Voltage flickers during boot (sending data) | ✅ Yes |
| **RX** | Sits steady near 3.3 V | ✅ Yes |

**Wire it up (cross TX/RX):**

```
   USB-UART adapter            Target board
   ────────────────            ────────────
        GND  ───────────────────  GND
        RX   ───────────────────  TX
        TX   ───────────────────  RX
        VCC  ──────  (leave unconnected)
```

**Open the console:**

```bash
sudo screen /dev/ttyUSB0 115200     # try 57600 or 38400 if you see garbage
```

Power on and watch the boot log → a root `#` prompt, a login, or a disabled console (interrupt the
bootloader by spamming a key in the first 1–2 s of boot).

**Confirm root:**

```bash
id
cat /proc/version
```

> **🔒 Safety:** connect **GND first**, **never** connect VCC, and **never flash firmware** until you
> fully understand it — a bad flash is the one thing that truly bricks the device.

---

## 🐞 Vulnerability Classes to Hunt

Ordered by hit-rate and ease for a beginner:

1. **Hardcoded / default credentials** *(CWE-798)*
2. **Command injection** *(CWE-78)*
3. **Authentication bypass** *(CWE-287)*
4. **Insecure firmware update** *(CWE-347)*
5. **Path traversal** *(CWE-22)*
6. **Exposed debug services** — telnet / open UART shell in production
7. **Outdated third-party components** — old BusyBox / OpenSSL
8. **Weak crypto / predictable secrets** — keys derived from MAC or serial

**Start with 1, 7, and 2** — least reverse-engineering, highest hit rate.

---

## 📣 Responsible Disclosure & CVE Process

A CVE is the *end* of a process — you document a flaw and request an identifier. You never "create a
CVE by exploiting" anything.

```
Confirm bug ──► Find the CNA ──► Report to vendor ──► Agree 90-day window
                                                           │
   NVD listing ◄── CVE published ◄── Vendor fixes / window lapses
```

1. **Confirm** it's a real, in-scope vulnerability in a specific product + firmware version.
2. **Find the CNA** — [CNA list](https://www.cve.org/PartnerInformation/ListofPartners). If the
   vendor is a CNA, they assign the ID.
3. **Else** request via the [MITRE CVE form](https://cveform.mitre.org/);
   [CERT/CC VINCE](https://kb.cert.org/vince/) can mediate an unresponsive vendor.
4. **Disclose** to the vendor with a 90-day window.
5. **CVE reserved, then published** once fixed or the window lapses.
6. **Propagates to NVD** (nvd.nist.gov) with CVSS + CPE.

### 📧 Vendor report template

<!-- EDIT: fill the bracketed fields per finding. -->

```markdown
Subject: Security vulnerability report — [Product] [Model] (firmware [version])

Hello [Vendor] Security Team,

I am a security researcher reporting a vulnerability found in good-faith testing on a
device I own. I am disclosing privately and will coordinate public disclosure with you.

Affected product: [Product name and model]
Firmware version:  [exact version]

Summary:
[One or two sentences: the flaw and its impact.]

Steps to reproduce:
1. [step]
2. [step]
3. [observed result]

Impact:
[What an attacker achieves — e.g. remote code execution as root on the local network.]

Suggested remediation:
[e.g. validate/escape input, add signature checks.]

Disclosure timeline:
I propose coordinated disclosure with a 90-day window from today ([date]). I will not
publish before we agree a date, and I would like to request a CVE ID for this issue.

Best regards,
[Your name] / [Contact]
```

---

## ⚖️ Legal Boundaries (India)

**Not legal advice.** India has **no good-faith security-researcher exemption** — staying lawful
depends entirely on testing only devices and accounts you own.

| Law | Covers | Penalty |
| --- | --- | --- |
| **IT Act s.43** | Unauthorized access (even without malicious intent) | Civil, **uncapped** compensation |
| **IT Act s.66** | The above done dishonestly / fraudulently | Up to **3 years** and/or ₹5 lakh |
| **IT Act s.66E** | Capturing / transmitting a private area without consent | Up to **3 years** and/or ₹2 lakh |
| **BNS s.77** (ex-IPC 354C) | Voyeurism — a woman in a private act | **1–3 yrs** (first), **3–7 yrs** (repeat) |

Plus civil liability under the right to privacy (*K.S. Puttaswamy v. Union of India*).

**If a stranger's device is ever accidentally reached:** disconnect immediately, **record / save /
share nothing**, do not reproduce it, and note what happened for your own records.

---

## 📚 References

- [CVE Program — Report / Request a CVE ID](https://www.cve.org/ResourcesSupport/ReportRequest)
- [MITRE CVE Request Form](https://cveform.mitre.org/)
- [CERT/CC VINCE Coordination](https://kb.cert.org/vince/)
- [National Vulnerability Database (NVD)](https://nvd.nist.gov/)
- [OWASP Firmware Security Testing Methodology (FSTM)](https://github.com/scriptingxss/owasp-fstm)
- [Tenable — TP-Link Archer command injection (TRA-2023-11)](https://ar.tenable.com/security/research/tra-2023-11)
- [ISE — SOHOpelessly Broken 2.0](https://ise.io/casestudies/sohopelessly-broken-2-0)

---

<div align="center">

**Research responsibly. Own your targets. Disclose in good faith.**

<!-- Last updated: YYYY-MM-DD -->

</div>
