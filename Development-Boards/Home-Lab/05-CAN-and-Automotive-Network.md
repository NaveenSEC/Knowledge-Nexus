# 5 · CAN, UDS and automotive networking lab (two Pi 4s + Discovery + laptop)

[← Home Lab](README.md) · Theory: [TCP/IP & automotive networks](../../Core-Concepts/TCP_IP/), [Diagnostic Sessions (0x27/0x29)](../../Security-Architecture/Diagnostic-Sessions/), [AUTOSAR SecOC](../../Operating-System/AUTOSAR/)

## Part A: the CAN bus

### Wiring
```
 Pi-1 CAN HAT          Pi-2 2-channel CAN HAT     STM32 + transceiver     USB-CAN (laptop, optional)
   CANH ───────────────────── CANH (can0) ────────────── CANH ──────────────────── CANH
   CANL ───────────────────── CANL (can0) ────────────── CANL ──────────────────── CANL
   GND  ───────────────────── GND  ───────────────────── GND  ──────────────────── GND
 [120 Ω]                                                                          [120 Ω]
```
- Use twisted pair for CANH/CANL. Put **exactly two 120 Ω terminators**, at the two physical ends (most HATs have a jumper). Measure CANH–CANL with power off: about **60 Ω** is correct.
- Keep all nodes at the same bitrate (500 kbit/s here).

### Bring up SocketCAN on each Pi
1. Enable SPI and the MCP2515 overlay in `/boot/firmware/config.txt`. The **oscillator and interrupt values depend on your HAT**, so check its documentation. A common single-channel 12 MHz HAT looks like:
   ```
   dtparam=spi=on
   dtoverlay=mcp2515-can0,oscillator=12000000,interrupt=25,spimaxfrequency=2000000
   ```
2. Reboot, then:
   ```bash
   sudo apt install -y can-utils python3-venv
   sudo ip link set can0 up type can bitrate 500000 restart-ms 100
   ip -details -statistics link show can0     # state ERROR-ACTIVE = good
   ```
3. Test: `candump can0` on Pi-2, `cansend can0 123#DEADBEEF` on Pi-1 (Raspberry Pi OS card) or from the STM32. The frame must appear on Pi-2.

**With two Pis:** Pi-1 is QNX most of the time, so for CAN exercises either boot Pi-1 from a second Raspberry Pi OS card, or use the **2-channel HAT on Pi-2** with `can0` and `can1` wired to the same bus. Then one Pi plays ECU on `can0` and tester/attacker on `can1`.

No HAT yet? Practise with a virtual bus: `sudo modprobe vcan && sudo ip link add dev vcan0 type vcan && sudo ip link set vcan0 up`.

### Exercises

| # | Do | Learn |
|---|---|---|
| 1 | `cangen can1 -g 10 -I 100 -L 8` on Pi-2, `candump -t a can0` on Pi-2 (or STM32 → Pi-2) | Frame format, IDs, DLC, timestamps |
| 2 | `cansniffer -c can0` | Spot which bytes change: how signals are reverse-engineered |
| 3 | `candump -l can0` (record), then `canplayer -I candump-*.log` (replay) | **Replay attack**: CAN has no authentication |
| 4 | Send ID `0x000` in a tight loop from `can1` | **Bus-flooding DoS**: lowest ID always wins arbitration |
| 5 | Pull CANH off one node, then put it back; watch `ip -s link` error counters | Error states: active → passive → bus-off |
| 6 | Add a SecOC-style MAC + counter to your frames ([Crypto lab 04](../../Cryptography/labs/04_cmac_secoc.py)) and reject replays on the receiver | The **defence** for exercise 3 |
| 7 | Write a tiny IDS on Pi-2 in Python: alert when a known ID's period changes or an unknown ID appears | Detection instead of prevention |

## Part B: UDS diagnostics over CAN

[`can-lab/uds_lab.py`](can-lab/uds_lab.py) is a small **ECU simulator and tester** (ISO 14229 over ISO-TP, IDs 0x7E0/0x7E8). It supports sessions (0x10), reset (0x11), read/write DID (0x22/0x2E), tester present (0x3E) and a **deliberately weak** security access (0x27) with an attempt lockout.

```bash
cd Knowledge-Nexus/Development-Boards/Home-Lab/can-lab
python3 -m venv .venv && . .venv/bin/activate && pip install -r requirements.txt
python uds_lab.py selftest                 # no hardware: everything on a virtual bus
python uds_lab.py ecu    --channel can0    # Pi-2, terminal 1 (or the STM32 later)
python uds_lab.py tester --channel can1    # Pi-2, terminal 2: read VIN, unlock, write
python uds_lab.py attack --channel can1    # Pi-2, terminal 2: lockout, then the leaked-algorithm bypass
```

What you'll see, step by step:
```
TESTER 22 f1 90   -> 62 f1 90 4d 41 54 ...      read VIN in the default session
TESTER 2e 01 00 01 -> NRC 0x33 securityAccessDenied
TESTER 10 03      -> 50 03 ...                  extended session
TESTER 27 01      -> 67 01 <seed>               ECU sends a random seed
TESTER 27 02 <key>-> 67 02                      unlocked
attack: 3 wrong keys -> NRC 0x36, then 0x37 (time delay)  <- the defence
attack: ECU reset clears the counter, leaked algorithm -> 67 02  <- why 0x27 is weak
```

Things to try:
1. Watch the raw ISO-TP frames with `candump can0` while the tester runs: single frames vs first frame + flow control + consecutive frames for the 16-byte VIN.
2. Make the lockout survive an ECU reset (store the counter "in NVM"). Re-run `attack`.
3. Replace `weak_key` with an HMAC over the seed using a per-ECU key (see [lab 05](../../Cryptography/labs/05_hash_hmac_kdf.py)). What happens to the "leaked algorithm" attack?
4. Read [why 0x29 replaced 0x27](../../Security-Architecture/Diagnostic-Sessions/), then sketch a certificate-based unlock using [lab 08](../../Cryptography/labs/08_signatures.py) and [lab 10](../../Cryptography/labs/10_certificate_chain.py).

## Part C: automotive Ethernet on the lab switch

| Exercise | Tools | Notes |
|---|---|---|
| DoIP: UDS over TCP/13400 between the laptop (tester) and Pi-2 (ECU/gateway) | `python-doipclient`, a small DoIP server, Wireshark (DoIP dissector) | Same UDS bytes as Part B, different transport |
| SOME/IP service discovery | `vsomeip` examples on Pi-2 and the Q6A, Wireshark | See how services announce themselves on multicast |
| Network attacks (lab subnet only) | `nmap`, `arpspoof`/`ettercap`, `scapy` from Pi-2 against the Q6A (or a third Pi later) | Then defend: static ARP / switch port security, TLS for DoIP |
| Gateway / firewall | Pi-2 bridges CAN ↔ Ethernet and filters (only allow 0x7E0 from DoIP) | The central gateway concept |

## Results

| Check | Result |
|---|---|
| Frames sent on one Pi seen on the others | |
| Replay worked without SecOC, failed with it | |
| UDS tester unlocked the ECU; lockout triggered by wrong keys | |
| Lockout made persistent across reset | |
| IDS flagged an injected frame | |
