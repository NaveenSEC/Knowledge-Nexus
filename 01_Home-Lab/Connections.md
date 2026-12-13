# Home lab: connections and wiring (every cable)

[← Home Lab](README.md) · [Rack](Rack.md) · [Lab setup](01-Lab-Setup.md)

All the cables in the lab: network, power, serial debug, USB, CAN, HDMI, SWD/JTAG and logic-analyser probes. Every cable has a number (**C1–C20**) that matches the diagram, the table and the label you stick on the cable.

![Wiring diagram](Home_Lab_Wiring.png)

## Cable table

| # | Type | From (port) | To (port) | Cable | Length | Purpose |
|---|---|---|---|---|---|---|
| **C1** | Ethernet | Home router (LAN port) | Lab router (**WAN**) | Cat6 RJ45 | 1–2 m | Internet for updates only |
| **C2** | Ethernet | Lab router (LAN) | Switch port 1 | Cat6 | 15–30 cm | Lab network uplink |
| **C3** | Ethernet | Switch port 2 | Pi-1 RJ45 | Cat6 | 30 cm | QNX board, 10.10.0.11 |
| **C4** | Ethernet | Switch port 3 | Pi-2 RJ45 | Cat6 | 30 cm | Linux board, 10.10.0.12 |
| **C5** | Ethernet | Switch port 4 | Dragon Q6A RJ45 | Cat6 | 30 cm | 10.10.0.20 |
| **C6** | Ethernet | Switch port 5 (via front patch panel) | Laptop | Cat6 | 1–2 m | SSH, Wireshark, Momentics |
| **C7** | Power | USB-C PD station | Pi-1 USB-C | USB-C, rated 3 A | 30 cm | 5 V / 3 A |
| **C8** | Power | USB-C PD station | Pi-2 USB-C | USB-C, rated 3 A | 30 cm | 5 V / 3 A |
| **C9** | Power | Radxa adapter | Dragon Q6A power input | As supplied | — | Per Radxa's power spec |
| **C10** | Serial debug | Hub → USB-UART #1 | Pi-1 GPIO pins 8 / 10 / 6 | 3 Dupont jumpers | 20 cm | QNX / boot console, 115200 8N1 |
| **C11** | Serial debug | Hub → USB-UART #2 | Pi-2 GPIO pins 8 / 10 / 6 | 3 Dupont jumpers | 20 cm | Linux console |
| **C12** | Serial debug | Hub → USB-UART #3 | Q6A debug UART header | 3 Dupont jumpers | 20 cm | Boot log, "Secure Boot: On/Off" line |
| **C13** | USB | Hub | STM32 **ST-LINK** USB port | USB-A ↔ mini/micro-USB (board-dependent) | 50 cm | Power + SWD debug + virtual COM port |
| **C14** | USB | Hub | Logic analyser | USB | 50 cm | Capture UART / SPI / CAN-TTL |
| **C15** | USB | Hub | USB-CAN adapter | USB | 1 m | Laptop on the CAN bus |
| **C16** | USB | Laptop | Powered USB hub | USB-A / USB-C | 1 m | One cable from the laptop to all debug tools |
| **C17** | USB | Hub | Q6A USB port used for **EDL** flashing | USB (type per Radxa docs) | 50 cm | Firmware backup / flashing |
| **C18** | Video | Pi-1 **micro-HDMI 0** (next to USB-C) | Monitor | micro-HDMI → HDMI | 1 m | First QNX boot only (+ USB keyboard) |
| **C19** | Probes | Logic analyser CH0–CH3 + GND | Pi-2 UART + CAN-TTL test points | Grabber clips | 20 cm | Watch signals while debugging |
| **C20** | CAN bus | Pi-1 HAT → Pi-2 HAT (can0, can1) → STM32 transceiver → USB-CAN | — | Twisted pair + GND | ≤ 2 m total | 500 kbit/s, 120 Ω at both ends |

**Port count:** the switch uses 5 of 8 ports (C2–C6), leaving 3 free for a third Pi and spares. The USB hub uses all 7 ports (C10–C15, C17), so buy a powered 7-port hub, or a 10-port one to grow.

## Pin-level wiring

### USB-UART → Raspberry Pi 4 (C10, C11)

| USB-UART pin | Raspberry Pi 4 header pin | Signal |
|---|---|---|
| **TX** | **Pin 10** (GPIO15) | Pi RXD |
| **RX** | **Pin 8** (GPIO14) | Pi TXD |
| **GND** | **Pin 6** | Ground |
| VCC | *not connected* | |

⚠ Use a **3.3 V** adapter (or set its jumper to 3.3 V), and **never connect its VCC/5 V** to the Pi. Raspberry Pi OS: add `enable_uart=1` to `/boot/firmware/config.txt`. Terminal: 115200 baud, 8 data bits, no parity, 1 stop bit, no flow control.

```
 Raspberry Pi 4 header (top-left corner, pin 1 = 3.3 V)
  pin 1  3V3   ● ●  pin 2  5V
  pin 3  GPIO2 ● ●  pin 4  5V
  pin 5  GPIO3 ● ●  pin 6  GND   ◄── USB-UART GND
  pin 7  GPIO4 ● ●  pin 8  TXD   ◄── USB-UART RX
  pin 9  GND   ● ●  pin 10 RXD   ◄── USB-UART TX
```

### USB-UART → Dragon Q6A (C12)

Same three wires (TX→RX, RX→TX, GND). Use the **debug UART header** shown in Radxa's Dragon Q6A hardware pinout, at 3.3 V and 115200 8N1. Check the pin order in Radxa's documentation before connecting.

### CAN HAT on the Pi 4 (part of C20)

A typical MCP2515 HAT plugs onto the 40-pin header and uses SPI0:

| Signal | Pi 4 pin | GPIO |
|---|---|---|
| MOSI | 19 | GPIO10 |
| MISO | 21 | GPIO9 |
| SCLK | 23 | GPIO11 |
| CS (CE0) | 24 | GPIO8 |
| CS (CE1, 2nd channel on 2-ch HATs) | 26 | GPIO7 |
| INT | often 22 | GPIO25 (2-ch HATs use a second INT pin) |

Oscillator frequency and INT pins **differ between HAT models**. Copy the `dtoverlay=` lines from your HAT's documentation ([guide 5](05-CAN-and-Automotive-Network.md)). The bus connects to the HAT's **H / L / GND** screw terminals.

### STM32 Discovery → CAN transceiver (part of C20)

| Transceiver module (e.g. SN65HVD230, 3.3 V) | STM32 Discovery |
|---|---|
| 3V3 | 3V3 pin |
| GND | GND pin |
| **CTX / TXD** | MCU **CAN_TX** pin |
| **CRX / RXD** | MCU **CAN_RX** pin |
| CANH / CANL | to the CAN bus twisted pair |

**Your board (B-U585I-IOT02A)** has an FDCAN controller but **no CAN transceiver**, so add one (3.3 V module). To find usable pins:
1. In the STM32U585 **datasheet**, look up the alternate-function table for `FDCAN1_TX` / `FDCAN1_RX`.
2. In the board user manual **UM2839** (connector tables for Arduino, STMod+ and Pmod), find which of those pins reach a connector and aren't already used by an on-board device.
3. Set them in STM32CubeMX (Pinout view → FDCAN1) and wire the transceiver's TXD/RXD to them.

Other kits: on the STM32F4-Discovery (STM32F407), CAN1 can use **PB9 (TX) / PB8 (RX)** or **PD1 (TX) / PD0 (RX)**.

### CAN bus wiring rules (C20)

1. One **twisted pair** for CANH / CANL, plus a **GND** wire between all nodes.
2. Wire a **line**, not a star: Pi-1 → Pi-2 can0 → Pi-2 can1 → STM32 → USB-CAN. Keep stubs under 30 cm.
3. Exactly **two 120 Ω terminators**, at the two physical ends of the line (HAT jumper, USB-CAN switch, or a resistor).
4. With everything **powered off**, measure CANH–CANL: **≈ 60 Ω** is correct. ≈ 120 Ω means one terminator is missing; ≈ 40 Ω means one too many.
5. All nodes at **500 kbit/s**.

### Debug interfaces (SWD / JTAG)

| Target | Interface | How it is connected |
|---|---|---|
| STM32 Discovery | **SWD** through the on-board **ST-LINK** (C13) | Nothing extra: STM32CubeIDE / CubeProgrammer use the USB cable. The ST-LINK can also debug an external STM32 through its SWD header (SWDIO, SWCLK, GND, NRST, target 3V3 sense) |
| Raspberry Pi 4 (optional) | **JTAG** on GPIO (`enable_jtag_gpio=1`) | TMS pin 13 (GPIO27), TCK pin 22 (GPIO25), TDI pin 37 (GPIO26), TDO pin 18 (GPIO24), RTCK pin 16 (GPIO23), TRST pin 15 (GPIO22), GND, with a J-Link/FT2232H probe and OpenOCD. ⚠ GPIO25 is also a common CAN HAT INT pin, so don't use JTAG and that HAT at the same time |
| Dragon Q6A | Production-style debug is locked on fused devices; see [APDP debug policy](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md). For kernel debug Qualcomm documents EUD over USB | Use the UART console (C12) for day-to-day work |

### Logic analyser channels (C19)

| Channel | Probe on | Decoder |
|---|---|---|
| CH0 | Pi-2 pin 8 (TXD) | UART 115200 |
| CH1 | Pi-2 pin 10 (RXD) | UART 115200 |
| CH2 | STM32 CAN_TX (MCU side of the transceiver) | CAN, 500 kbit/s |
| CH3 | STM32 CAN_RX | CAN |
| CH4–CH6 | Pi SPI pins 23 / 19 / 21 (SCLK / MOSI / MISO) | SPI (watch the CAN HAT talking) |
| **GND** | A GND pin of the board you probe | — |

⚠ Probe only **3.3 V logic**. Do **not** clip a normal logic analyser onto CANH/CANL; measure on the MCU side of the transceiver.

## Power-on order

1. Power strip on → **router** and **switch** (wait about 1 minute for DHCP).
2. **USB hub** (powered), then plug **C16** into the laptop. Check that 3 COM ports appear in Device Manager.
3. Open the serial terminals (PuTTY) on all three COM ports **before** powering the boards, so you see the boot logs.
4. **Pi-2** (lab services), then **Pi-1**, then the **Dragon Q6A**.
5. **STM32** (powered by C13).

Power off in reverse order. Use `sudo poweroff` on the Pis before removing power, to avoid SD-card corruption.

## Check each cable

| Cable(s) | Check | Expected |
|---|---|---|
| C1, C2 | Laptop: `ping 10.10.0.1` | Replies |
| C3–C5 | `ping 10.10.0.11`, `.12`, `.20` | Replies |
| C6 | Laptop gets a 10.10.0.x address | `ipconfig` |
| C7, C8 | `vcgencmd get_throttled` on each Pi | `throttled=0x0` (no under-voltage) |
| C10–C12 | Reset a board while the terminal is open | Boot log appears |
| C13 | STM32CubeProgrammer → Connect (ST-LINK) | Device ID shown |
| C15, C20 | `candump can0` on Pi-2 while the laptop/STM32 sends a frame | Frame received, `ip -s link show can0` has no errors |
| C17 | Board in EDL mode, then on the laptop `edl-ng` (or Device Manager) | Qualcomm EDL device (9008) seen |
| C18 | QNX boot screen on the monitor | |
| C19 | Logic analyser software: UART decoder on CH0 | Readable text while Pi-2 boots |

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Garbage characters on a console | Wrong baud rate, or TX/RX swapped | 115200; swap the TX and RX wires |
| No console output at all | TX/RX swapped, missing GND, UART not enabled | Check pins 8/10/6; `enable_uart=1` |
| Pi reboots under load, lightning icon | Weak supply or thin USB-C cable | 5 V / 3 A supply, short cable rated for 3 A |
| CAN interface goes **bus-off** | No terminator, wrong bitrate, CANH/CANL swapped | Measure 60 Ω; same 500 kbit/s everywhere; swap H/L |
| `can0` doesn't exist | Wrong `dtoverlay` (oscillator/INT) or SPI off | Copy exact HAT settings; `dtparam=spi=on` |
| ST-LINK not found | Charge-only USB cable, driver | Use a data cable; install STM32CubeProgrammer drivers |
| Q6A not seen in EDL mode | Wrong USB port, EDL button not held during power-on | Follow Radxa's EDL steps exactly |

## Labels

Print small flag labels for both ends of every cable: `C10 · Pi-1 UART`, `C20 · CAN`, and so on. Use the same numbers in your notes and when asking for help.
