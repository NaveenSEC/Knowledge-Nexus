# Home lab rack: 10-inch, 8U

[← Home Lab](README.md)

One small rack holds the whole lab: network, two Raspberry Pi 4s, the Dragon Q6A, the STM32 Discovery and power. Everything can be reached from the front, cables run at the back, and there is room to grow.

![Home lab rack](Home_Lab_Rack.png)

## Why a 10-inch mini rack

| Option | Size | Good for | Drawback |
|---|---|---|---|
| **10-inch mini rack, 8U** (recommended, e.g. DeskPi RackMate T1) | about 40 × 28 × 20 cm (H × W × D) | Desk or shelf; fits this lab with one spare unit | Costs more than a shelf |
| 10-inch, 4U (e.g. RackMate T0) | about half the height | Very small desks | No room for a third Pi or a fan panel |
| 10-inch, 12U (e.g. RackMate T2) | taller | Growing to 4–6 boards, a NAS, a UPS | Needs floor or shelf space |
| 19-inch rack | full size | Many servers | Far too big for single-board computers |
| Pegboard + DIN rail (budget) | wall or desk | Lowest cost, same layout | Less tidy, boards exposed |

10-inch parts follow a common standard. Anything sold "for 10-inch racks" or "for DeskPi RackMate" lines up, and the community *Project Mini Rack* list collects compatible racks and parts.

## Layout, unit by unit (front view, top to bottom)

| Unit | Item | Front side | Back side | Notes |
|---|---|---|---|---|
| **U1** | Keystone patch panel | Ethernet + USB-A sockets for the laptop | Short patch to the switch, USB extension to Pi-2 | Plug in at the front without reaching inside |
| **U2** | 8-port gigabit switch on a 1U shelf | Port LEDs visible | All lab Ethernet cables | Managed switch adds VLANs + port mirroring |
| **U3** | Lab router / firewall (GL.iNet or OpenWrt) + USB-CAN adapter | Status LEDs | WAN → home router, LAN → switch | Keeps the lab on 10.10.0.0/24 |
| **U4–U5** | 2U Raspberry Pi mount | **Pi-1** (QNX) · **Pi-2** (Linux + tester) · free slot | Ethernet, USB-C power, CAN twisted pair | Each Pi 4: heatsink/fan case, CAN HAT, USB-UART |
| **U6** | 1U shelf: **Dragon Q6A** | Power button, debug UART | Ethernet, power | Heatsink fitted; give it the most airflow |
| **U7** | 1U shelf: **STM32 Discovery**, CAN transceiver, ST-LINK, logic analyser | USB for ST-LINK | CAN to the bus | Lowest heat, easy to rewire |
| **U8** | Power: 10-inch PDU / power strip + multi-port USB-C charger | Switch | Mains cable out the back | Heaviest item lowest |

## Shopping list

| # | Item | Qty | Notes |
|---|---|---|---|
| 1 | 10-inch 8U mini rack | 1 | DeskPi RackMate T1 or T1 Plus (deeper, 260 mm). Check depth for your router and switch |
| 2 | 2U Raspberry Pi 4 mount | 1 | Rack-specific Pi 4 bracket, or a 1U shelf + acrylic case |
| 3 | 1U vented shelves | 3 | For Q6A, STM32 + tools, switch/router |
| 4 | Keystone patch panel (1U) | 1 | With 2 × RJ45 and 2 × USB-A keystone couplers |
| 5 | Gigabit switch, 5–8 ports | 1 | Small enough for a 10-inch shelf |
| 6 | Travel router (OpenWrt) | 1 | Separate lab subnet + firewall |
| 7 | Raspberry Pi 4 cases with heatsink/fan | 2 | Pi 4s throttle when hot |
| 8 | CAN HAT for Pi 4 | 2 | At least one **2-channel** (can0 + can1) for Pi-2; check its oscillator/interrupt settings |
| 9 | CAN transceiver for STM32 (3.3 V, e.g. SN65HVD230) | 1 | |
| 10 | USB-CAN adapter for the laptop | 1 | CANable-type or PCAN-USB |
| 11 | USB-UART 3.3 V adapters | 3 | Pi-1, Pi-2, Q6A |
| 12 | Power: USB-C chargers / PD station | 1 | **5 V / 3 A per Pi 4**; Q6A per Radxa's power spec |
| 13 | 10-inch PDU or slim power strip | 1 | With switch |
| 14 | Short cables | — | Cat6 patch 15–30 cm, USB-C 30 cm, micro-HDMI to HDMI 1 m, twisted pair for CAN |
| 15 | 120 Ω resistors / terminated connectors | 2 | One at each end of the CAN bus |
| 16 | Velcro ties, cable labels | — | Label both ends of every cable |
| 17 | Optional: 10-inch fan panel | 1 | If the Pis or the Q6A run hot |

Prices change often and differ by country, so compare on Amazon.in / Robu.in / local electronics stores before buying.

## Assembly steps

1. **Build the frame** flat-packed rack; fit the rubber feet; decide which side the cables leave (usually back-left).
2. **Mount bottom-up:** U8 power first (heaviest), then U7 and U6 shelves, then the Pi mount, then switch and router, and the patch panel last.
3. **Prepare the Pis outside the rack:** flash SD cards (QNX and Raspberry Pi OS), fit cases, CAN HATs and USB-UART leads, and test each Pi on the desk.
4. **Network:** patch panel → switch; router LAN → switch; router WAN → home router. Pi-1, Pi-2 and the Q6A → switch.
5. **CAN bus:** run one twisted pair along the back: Pi-1 → Pi-2 (`can0` and `can1`) → STM32 → USB-CAN. Fit **120 Ω at both physical ends**, then measure about **60 Ω** between CANH and CANL with power off.
6. **Serial:** USB-UART leads to a USB hub reachable from the front (or to Pi-2, so you can reach consoles over SSH).
7. **Power on in order:** switch and router → Pi-2 (lab services) → Pi-1 → Q6A → STM32. Check each board answers `ping` ([Lab setup](01-Lab-Setup.md)).
8. **Label and photograph** the finished rack and keep the photo in this folder for reference.

## Cabling and colours

| Cable | Colour (suggested) | From → to |
|---|---|---|
| Uplink to home router | Red | Router WAN → home router |
| Lab Ethernet | Blue | Switch → Pi-1, Pi-2, Q6A, router LAN, patch panel |
| CAN bus | Twisted orange/white | Pi-1 → Pi-2 → STM32 → USB-CAN |
| Serial consoles | Black | USB-UART → hub |
| Power | White | PD charger → each board |

## Power and heat

| Device | Supply to provide | Note |
|---|---|---|
| Raspberry Pi 4 (×2) | 5 V / 3 A USB-C each | Under-voltage shows as a lightning icon or `vcgencmd get_throttled` ≠ `0x0` |
| Dragon Q6A | As specified by Radxa for the board | Use the recommended adapter |
| STM32 Discovery | USB from the ST-LINK port | |
| Switch, router | Their own adapters | Put adapters on the PDU |

Check temperatures under load: `vcgencmd measure_temp` on the Pis (keep it below about 70 °C), and `cat /sys/class/thermal/thermal_zone*/temp` on the Q6A. If they run hot, leave a 1U gap above the Pis or add the fan panel.

## Budget version (same layout, no rack)

A pegboard or wooden board with a **DIN rail**: switch and router on DIN-rail clips, the two Pi 4s in a stacked acrylic case, the Q6A and STM32 on stand-offs, a power strip screwed to the bottom, and cables in adhesive clips. Use the same IPs, labels and power order.

## Growing later

| Add | Where | Gives you |
|---|---|---|
| Third Pi (Pi 3B/3B+) | Free slot in U4–U5 | A physical OP-TEE board |
| Third Pi (Pi 4) | Free slot in U4–U5 | A separate attacker box, so Pi-2 stays the "victim" |
| Small UPS / power bank | Below U8 or next to the rack | No corrupted SD cards on power cuts |
| PoE switch + PoE HATs | U2 | One cable per Pi for data and power |
| Move to a 12U rack | — | Room for a NAS, KVM and more boards |
