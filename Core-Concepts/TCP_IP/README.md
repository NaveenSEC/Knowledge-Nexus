# TCP/IP and automotive networking

How data moves between systems, layer by layer, and where it is attacked and protected. It covers IT networking and the in-vehicle networks (CAN, automotive Ethernet, DoIP, SOME/IP).

![Network layers](Network_Layers_Automotive.png)

## OSI vs TCP/IP

| OSI layer | TCP/IP layer | Unit | IT examples | Automotive examples |
|---|---|---|---|---|
| 7 Application, 6 Presentation, 5 Session | Application | message | HTTP(S), DNS, SSH, MQTT, TLS | UDS, SOME/IP(-SD), DoIP, XCP |
| 4 Transport | Transport | segment / datagram | TCP, UDP | TCP/UDP 13400 (DoIP), 30490 (SOME/IP-SD), ISO-TP on CAN |
| 3 Network | Internet | packet | IPv4/IPv6, ICMP | IP inside the vehicle backbone |
| 2 Data link | Link | frame | Ethernet, ARP, VLAN, Wi-Fi | CAN, CAN FD, CAN XL, LIN, FlexRay, 802.1Q VLANs, TSN |
| 1 Physical | Link | bits | 1000BASE-T, radio | 100/1000BASE-T1, 10BASE-T1S, CAN transceivers |

## Key protocols in one minute each

- **TCP**: connection with a 3-way handshake (SYN, SYN-ACK, ACK), sequence numbers, retransmission, flow and congestion control. Port + IP identify the connection.
- **UDP**: no connection, no retransmission. Low latency (DNS, streaming, SOME/IP events).
- **ARP**: finds the MAC address for an IP on the local network. Unauthenticated, so it can be spoofed.
- **CAN**: broadcast bus; frames have an 11/29-bit **ID** that is also the priority (lower ID wins arbitration). No sender address, no encryption, no authentication: any node can send any ID. CAN FD carries up to 64 bytes, and CAN XL up to 2048 bytes.
- **ISO-TP (ISO 15765-2)**: splits long UDS messages into CAN frames (single / first / consecutive / flow-control frames).
- **UDS (ISO 14229)**: diagnostic services: 0x10 session, 0x27/0x29 security, 0x22/0x2E read/write data, 0x31 routines, 0x34–0x37 download, 0x11 reset.
- **DoIP (ISO 13400)**: UDS over TCP/IP between an external tester and the vehicle gateway (vehicle announcement on UDP, routing activation, diagnostic messages on TCP 13400).
- **SOME/IP**: service-oriented middleware (methods, events, fields) with **Service Discovery** over multicast; used by Adaptive AUTOSAR.
- **TSN / AVB**: time-synchronised Ethernet (gPTP, scheduled traffic) for cameras and control data.

## Attacks and defences by layer

| Layer | Attack | Defence |
|---|---|---|
| Application | Weak diagnostic auth (0x27 seed/key), command injection, malicious service offers (SOME/IP-SD spoofing) | UDS 0x29 with certificates, input validation, authenticated service discovery, IDS |
| Transport | SYN flood, port scanning, TCP session hijack | SYN cookies, firewall (default deny), TLS 1.3 |
| Network | IP spoofing, ICMP redirect, routing manipulation | Ingress filtering, IPsec, gateway with explicit routing rules |
| Data link | **ARP spoofing / MITM**, VLAN hopping, **CAN injection / replay**, bus-off attacks, flooding ID 0x000 | Static ARP / port security, **MACsec (802.1AE)**, **SecOC** on CAN, CAN IDS, gateway filtering per domain |
| Physical | Tapping, jamming, adding a rogue node (OBD, headlight connector) | Physical access control, connector protection, anomaly detection |

## Vehicle network architecture (zonal)

```
                     ┌──────────── Central compute / gateway (Linux/QNX, firewall, IDS) ────────────┐
 Telematics (LTE/5G) ┤   Ethernet backbone (1000BASE-T1, VLANs, MACsec, TSN)                         ├─ OBD / DoIP tester
                     └───────┬──────────────────────┬──────────────────────┬────────────────────────┘
                       Zone controller FL     Zone controller FR      Zone controller R
                       CAN FD / LIN / 10BASE-T1S to local sensors and actuators (SecOC on safety signals)
```

## Hands-on

- **[Home Lab guide 5](../../Development-Boards/Home-Lab/05-CAN-and-Automotive-Network.md)**: CAN sniff/replay/flood, the UDS ECU simulator, DoIP, SOME/IP and network attacks on your isolated lab subnet.
- [Crypto lab 04: SecOC](../../Cryptography/labs/04_cmac_secoc.py) and [lab 07: man-in-the-middle](../../Cryptography/labs/07_key_exchange.py).
- Wireshark has dissectors for DoIP, SOME/IP, UDS and SocketCAN captures.

## References

- RFC 9293 (TCP), RFC 768 (UDP), RFC 826 (ARP), RFC 8446 (TLS 1.3): https://www.rfc-editor.org/
- ISO 11898 (CAN), ISO 15765-2 (ISO-TP), ISO 14229 (UDS), ISO 13400 (DoIP): ISO standards (paid)
- SOME/IP and SOME/IP-SD protocol specifications: https://www.autosar.org/standards
- Linux SocketCAN: https://docs.kernel.org/networking/can.html
