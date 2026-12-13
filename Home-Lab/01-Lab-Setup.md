# 1 · Lab setup: rack, network, serial consoles, SSH

[← Home Lab](README.md) · Full wiring with every cable and pin: [Connections](Connections.md)

## 1. Assemble the rack (top to bottom)

1. **U1** keystone panel: Ethernet and USB passthroughs, so you can plug the laptop in at the front.
2. **U2** gigabit switch. **U3** lab router (WAN → home router, LAN → switch).
3. **U4–U5** Pi mount: Pi-1 and Pi-2 (Pi 4 Model B, each in a heatsink or fan case), each with a short Ethernet cable, its USB-UART adapter and a **5 V / 3 A USB-C** supply. Leave the third slot free.
4. **U6** Dragon Q6A on a shelf, heatsink fitted. **U7** STM32 Discovery, CAN transceiver, ST-LINK, logic analyser.
5. **U8** power: strip + multi-port USB-C PD charger. Label every cable at both ends (`PI1-PWR`, `PI1-UART`, ...).

## 2. Network plan

| Device | Hostname | IP | Access |
|---|---|---|---|
| Lab router | `labgw` | 10.10.0.1 | Web UI, SSH |
| Pi-1 (QNX) | `qnx-pi` | 10.10.0.11 | SSH (root/qnxuser per QSTI docs) |
| Pi-2 (Linux) | `lin-pi` | 10.10.0.12 | SSH key only |
| (spare: third Pi later) | `spare-pi` | 10.10.0.13 | reserved |
| Dragon Q6A | `q6a` | 10.10.0.20 | SSH |
| Laptop | `lab-laptop` | 10.10.0.100 | — |

On the lab router:
1. Set the LAN subnet to `10.10.0.0/24` and add **DHCP reservations** for the MAC addresses above.
2. Add a firewall rule: **block lab → home LAN** (allow lab → internet only for updates). Allow home → lab only from your laptop if needed.
3. Optional: a managed switch with **port mirroring** lets Pi-2 sniff all lab traffic.

Check from the laptop:
```powershell
ping 10.10.0.12
Test-NetConnection 192.168.1.1 -Port 80   # from a lab device this should FAIL (home router blocked)
```

## 3. Serial consoles

| Board | Pins | Settings |
|---|---|---|
| Raspberry Pi 4 | GPIO14 (TX, pin 8), GPIO15 (RX, pin 10), GND (pin 6) | 115200 8N1, 3.3 V adapter only. Add `enable_uart=1` to `/boot/firmware/config.txt` |
| Dragon Q6A | debug UART header (see Radxa pinout) | 115200 8N1 |
| STM32 Discovery | ST-LINK virtual COM port over USB | 115200 8N1 |

Connect adapter TX → board RX, RX → TX, GND → GND, and **do not connect 5 V**. On Windows use PuTTY or Windows Terminal + `plink -serial COM5 -sercfg 115200,8,n,1,N`. On a Pi enable the console with `sudo raspi-config` → Interface → Serial (login shell: yes).

## 4. SSH keys

```powershell
ssh-keygen -t ed25519 -C "lab-laptop"
type $env:USERPROFILE\.ssh\id_ed25519.pub | ssh pi@10.10.0.12 "mkdir -p ~/.ssh && cat >> ~/.ssh/authorized_keys"
```
Then add a `~/.ssh/config` entry per board (`Host lin-pi`, `HostName 10.10.0.12`, `User pi`), so `ssh lin-pi` just works.

## 5. Backups

| Board | Back up with |
|---|---|
| Pi (SD card) | Win32 Disk Imager "Read", or `dd` from Linux; compress with 7-Zip |
| Dragon Q6A | `edl-ng` read of the SPI NOR firmware + image of the boot drive |
| STM32 | STM32CubeProgrammer: read the whole flash to a `.hex` before experimenting |

## Done when

- [ ] Every board has a reserved IP and answers `ping` from the laptop
- [ ] Every board has a working serial console
- [ ] Lab devices **cannot** reach your home router or family devices
- [ ] You have a backup image for each board
