# Case study: the Danfoss refrigeration controller attacks (October 2026)

[← New Trends](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** This case study was put together from **publicly available reports** (Claroty Team82 research, CERT-FR, BleepingComputer, AP/BBC/France 24 coverage as reported by trade press, SOCRadar, Midnight Blue disclosure coverage, vendor and agency advisories) **with the help of Claude (Anthropic's AI assistant)**, checked on 13 Dec 2026. **The exact intrusion method has not been officially confirmed**; this page marks what is ✅ confirmed, 📰 reported, and ❓ possible. Store counts differ between outlets.

## 1. What happened in one paragraph

Overnight from **Sunday 11 to Monday 12 October 2026**, attackers remotely took over the **refrigeration management controllers** of hundreds of French supermarkets and forced fridges and freezers into **continuous defrost**. Cases warmed up to about **50 °C** over roughly six hours, so large amounts of food had to be thrown away; some reports also mention fires. The affected controllers were mainly **internet-exposed Danfoss AK-SM system managers**, many of them **old or unpatched models**; Copeland and Dixell controllers were also reported. Nobody has claimed the attack, and the investigation is ongoing.

## 2. How a supermarket refrigeration system is built

```mermaid
flowchart TB
    subgraph REMOTE["Outside the store"]
        direction LR
        SVC["Refrigeration service company<br/>(remote monitoring, alarms)"]
        HQ["Retail HQ / energy dashboard"]
        ATT["Attacker on the internet"]
    end
    subgraph STORE["Supermarket"]
        direction TB
        RA["Remote access path<br/>(public IP, port forward,<br/>or 3G/4G modem)"]
        SM["System manager / supervisor<br/>Danfoss AK-SM 800 / 800A, AK-SC 355<br/>web UI, setpoints, defrost schedules,<br/>alarms, logs"]
        subgraph FIELD["Field level (local bus)"]
            direction LR
            CC["Case / cold-room controllers"]
            RACK["Compressor rack controller"]
            DEF["Defrost heaters"]
            SEN["Temperature sensors"]
        end
        RA --> SM
        SM -- "local fieldbus" --> CC
        SM --> RACK
        CC --> DEF
        SEN --> CC
    end
    SVC --> RA
    HQ --> RA
    ATT -. "same path if exposed" .-> RA
    style ATT fill:#f8d7da,stroke:#c00
    style SM fill:#fff3cd,stroke:#b80
```

The **system manager** is the brain: one web interface controls every case, cold room and compressor in the store. If the internet can reach it, so can attackers: whoever controls it controls the whole store's cold chain.

## 3. The attack flow

```mermaid
flowchart LR
    A["1. Recon<br/>Internet scan finds controllers<br/>by web-UI title (Shodan, Censys)<br/>✅ thousands exposed"] --> B
    B{"2. Get in<br/>(not officially confirmed)"}
    B -- "📰 default user 'admin' +<br/>password = current date" --> C
    B -- "❓ 'code-of-the-day' auth bypass<br/>CVE-2025-41450 (fixed 2025)" --> C
    B -- "❓ stolen / reused contractor<br/>credentials" --> C
    C["3. Admin access to the<br/>system manager web UI"] --> D["4. Change control settings<br/>force defrost on all cases,<br/>raise setpoints, possibly mute alarms"]
    D --> E["5. Physical effect<br/>defrost heaters run for hours,<br/>cases reach ~50 °C"]
    E --> F["6. Impact<br/>food spoiled and destroyed,<br/>stores disconnected, reported fires,<br/>food-safety and business loss"]
    style B fill:#fff3cd,stroke:#b80
    style F fill:#f8d7da,stroke:#c00
```

| Step | What is known |
|---|---|
| **1. Recon** | ✅ Claroty found **2,765** exposed Danfoss controllers on Censys in August 2026 by their web-interface title. 📰 On 12 Oct, Predicta Lab counted **2,752** exposed Danfoss systems (1,590 in France), and Shodan tracked over 4,500 Danfoss devices |
| **2. Get in** | 📰 Researcher Kevin Beaumont reported exposed units using username **"admin" with a password automatically set to the current date**. ✅ Known vulns on older firmware: **CVE-2025-41450** "code-of-the-day" auth bypass, **CVE-2025-41451** command injection (authenticated) and **CVE-2025-41452** Nginx config injection, fixed in **R4.3.1 (August 2025)**. ❓ Officially, the entry method remains unconfirmed |
| **3–4. Take control** | ✅ Controllers were forced into **defrost**; the attack touched store-wide settings through the supervisor rather than each case individually |
| **5. Physical effect** | ✅ Fridges and freezers heated up to about **50 °C**, for about six hours |
| **6. Impact** | ✅ Hundreds of stores affected (reports range from ~250 to 700); 📰 Les Mousquetaires ~300 stores, Carrefour 80, Coopérative U ~100; Intermarché disconnected about 100 more shops from the internet as a precaution |

## 4. Timeline

```mermaid
timeline
    title Danfoss refrigeration controller attacks
    Aug 2025 : Danfoss ships R4.3.1 fixing three AK-SM 800A flaws
    Aug 2026 : Claroty Team82 publishes the flaws (Danfoss and Copeland), 2,765 controllers exposed
    11-12 Oct 2026 : Overnight forced-defrost attack on hundreds of French supermarkets
    12 Oct 2026 : CERT-FR alert CERTFR-2026-ALE-012 on compromised refrigeration controllers
    Oct-Nov 2026 : Tampering with exposed controllers reported across Europe
    5 Nov 2026 : CISA, FBI and three other US agencies issue a joint warning
    Nov 2026 : Danfoss advisory CVE-2026-129713 (AK-SM 8xxA up to 5.4.0, CVSS 9.3, pre-auth code execution)
    11-13 Nov 2026 : Midnight Blue publishes six more pre-auth flaws, confirmed by Belgian CCB, BSI rates it orange
    16 Nov 2026 : No fix date yet for the six new flaws
```

## 5. The later vulnerability findings (why patching alone isn't enough)

| Finding | Type | Lesson |
|---|---|---|
| **Claroty, Aug 2026** (CVE-2025-41450/41451/41452) | Hidden **date-derived "code-of-the-day"** login, shell command injection via the SMTP password field, Nginx config upload | A **backdoor-style service password** is a vulnerability, however clever it looks |
| **Danfoss, Nov 2026** (CVE-2026-129713) | Pre-authentication code execution in AK-SM 8xxA ≤ 5.4.0 with web-server privileges | Even current firmware had a critical flaw |
| **Midnight Blue, Nov 2026** (six flaws, no CVE/fix date by 16 Nov) | **Stack buffer overflows before login**; five in `sm_app` running **as root**, a CGI handler copying request data with **`strcpy`**; same bugs in old and recent firmware | Basic memory-safety mistakes, no privilege separation: exactly what [secure coding guidelines](../10_Coding-Rules/Secure-Coding-Guidelines.md) forbid |

Belgian CCB and Ireland's NCSC note that **patching, changing default passwords and enabling Strict mode won't protect a controller by themselves** while it stays reachable from the internet.

## 6. Defence in depth: where the attack could have been stopped

```mermaid
flowchart LR
    L1["Not exposed to the internet<br/>(VPN / private APN only)"] --> L2["Strong unique credentials,<br/>MFA, no default / date passwords"]
    L2 --> L3["Current firmware,<br/>EOL hardware replaced"]
    L3 --> L4["Secure code: no strcpy,<br/>no root web server"]
    L4 --> L5["Process limits in the device:<br/>max defrost time, max temperature,<br/>local safety cut-out"]
    L5 --> L6["Monitoring and alarms<br/>that can't be muted remotely,<br/>independent temperature logger"]
    L6 --> L7["Incident plan: isolate,<br/>verify physically, restore known-good config"]
```

| Layer | Would it have stopped / limited the attack? |
|---|---|
| **No direct internet exposure** | ✅ Stops opportunistic mass attacks completely |
| **Unique strong credentials** | ✅ Stops the reported "admin + date" entry |
| **Patched / supported firmware** | ✅ Stops known CVEs; ⚠ not new zero-days |
| **Secure coding + least privilege** | ✅ Prevents pre-auth RCE and root compromise |
| **Hard process limits** (defrost time-out, max temperature, local thermostat cut-out) | ✅ Limits the **physical** damage even if the controller is compromised |
| **Independent monitoring** (separate logger, alarm on a different path) | ✅ Detects the attack early, before food spoils |
| **Response plan** | ✅ Limits spread (as Intermarché did by disconnecting stores) |

## 7. Key takeaways

1. **Internet exposure is the root cause.** Thousands of building and industrial controllers were directly reachable from the internet, and scanners list them by web-page title.
2. **Default and predictable passwords are as bad as no password.** A password derived from the date can be guessed by anyone who knows the scheme.
3. **"Fixed a year ago" isn't fixed in the field.** The fix shipped in August 2025; many affected units still ran old firmware or were **end-of-life** hardware in October 2026.
4. **Cyber → physical.** Changing one setting (defrost) in software turned into heat, spoiled food, a food-safety risk and reported fires. OT attacks don't need malware to cause damage.
5. **One supervisor controls everything.** A single management device per store was enough to affect every case in that store; hundreds of stores were hit in one night.
6. **Old code quality problems persist.** `strcpy` and a root web server in 2026 firmware show that basic secure-coding and privilege separation were missing.
7. **Supply chain and service access matter.** Remote access exists for service contractors; their access paths and credentials are part of the attack surface.
8. **Attribution is slow; defence can't wait.** Weeks later, the attacker and the exact method were still unknown, but the protective steps were already clear.

## 8. Lessons learnt, and how they apply to automotive and embedded products

| Lesson from the refrigeration attack | Same mistake in a car or embedded product | What to do instead |
|---|---|---|
| Management web UI exposed to the internet | Diagnostic or debug service reachable over cellular / Wi-Fi (the Jeep 2015 case) | No inbound services from the internet; backend-initiated connections only, mutual TLS |
| Default `admin` + date-based password | UDS **0x27 seed/key** with a predictable algorithm; shared workshop passwords | **UDS 0x29** certificate authentication, unique per-ECU keys in the HSM |
| Hidden "code-of-the-day" service login | Hard-coded backdoor or "engineering mode" code | No hidden accounts; documented, authenticated, logged service access |
| Fix existed, but devices never updated | ECUs without OTA, or OTA not rolled out | Signed OTA with fleet tracking (UN R156, [OTA page](../17_Automotive-IVI-Unit/02-OTA.md)) and an end-of-support policy |
| `strcpy` pre-auth overflow in a root process | Parsers in IVI or telematics running with high privileges | [Secure coding](../10_Coding-Rules/Secure-Coding-Guidelines.md), fuzzing, least privilege (QNX secpol, SELinux), memory-safe languages |
| Software alone could heat the cases for hours | Software alone can command an actuator without limits | **Safety limits enforced locally** (safety MCU plausibility checks, time-outs), as in the [IVI unit design](../17_Automotive-IVI-Unit/01-Architecture.md#16-protecting-the-soc--mcu-link-spi-ethernet-ipc-gpio) |
| Alarms depend on the same compromised device | IDS events only stored in the compromised ECU | Independent monitoring path (IdsM → VSOC), tamper-resistant logs |
| Many identical exposed devices → one night, hundreds of stores | Fleet-wide vulnerability in one ECU type | Diversity of keys, rate-limited backend commands, fleet anomaly detection |

## 9. Checklist for operators of such controllers

Based on the public advisories (CERT-FR, CCB, BSI, CISA joint warning, vendor guidance):

| # | Action |
|---|---|
| 1 | Find every controller with an internet-facing interface, **including those behind cellular modems** |
| 2 | Move remote access behind a **VPN, private APN or internal network**; no direct exposure |
| 3 | Change default and shared passwords; remove unused accounts; enable the vendor's Strict mode |
| 4 | Update firmware; plan **replacement of end-of-life** models |
| 5 | Compare setpoints, defrost timing, alarms and accounts against a **known-good baseline** |
| 6 | After a suspected compromise: rotate **all** credentials, test the connected equipment; a reset alone may not restore trust |
| 7 | Keep temperature monitoring running through a **secured alternative** before cutting off a service company |
| 8 | Don't reset or reflash a possibly compromised controller in a panic; follow the site's continuity process and verify physical operation |

## References

- Claroty Team82, "Freeze the Controller, Defrost the Food": https://claroty.com/team82/research/freeze-the-controller-defrost-the-food-uncovering-vulnerabilities-in-danfoss-refrigeration-controllers
- BleepingComputer, "Cyberattack shuts down refrigerators at French supermarkets" (12 Oct 2026): https://www.bleepingcomputer.com/news/security/cyberattack-shuts-down-refrigerators-at-french-supermarkets/
- OCCRP, "Hackers Turn French Supermarket Refrigerators Into Furnaces": https://www.occrp.org/en/news/hackers-turn-french-supermarket-refrigerators-into-furnaces
- SOCRadar, French supermarket cyberattack analysis: https://socradar.io/blog/french-supermarket-cyberattack-ot/ · Midnight Blue findings summary: https://socradar.io/blog/danfoss-ak-sm800a-flaw-takeover/
- The Hacker News, six unpatched Danfoss flaws: https://thehackernews.com/2026/11/six-unpatched-danfoss-refrigeration.html
- The Register on the Midnight Blue findings: https://www.theregister.com/a/5310197
- hard2bit (CERT-FR alert CERTFR-2026-ALE-012): https://hard2bit.com/blog/french-supermarket-cyberattack-refrigeration-danfoss/
- Danfoss AK-SM 8xxA advisory coverage (CVE-2026-129713): https://gbhackers.com/critical-danfoss-refrigeration-controller-vulnerability/
