# QCS6490 (Dragon Q6A) vs SA8775P and other Qualcomm chips

The QCS6490 is a mid-range IoT chip; the SA8775P is a high-end automotive chip. They differ most in AI performance (12 vs up to 100 TOPS), memory (16 vs 36 GB with ECC), and safety and real-time features. They share the same Qualcomm security tooling, so what you learn about secure boot on the Dragon Q6A carries over.

## Side by side

| | **QCS6490** (Dragon Q6A) | **SA8775P / QCS9100 / QCS9075** ("Lemans" family) | **SA8255P** |
|---|---|---|---|
| Market | IoT, edge AI (Dragonwing Q6) | Automotive ADAS/cockpit (SA8775P); industrial IoT (IQ-9 series = QCS9075 / QCS9100) | Automotive infotainment |
| CPU | 8× Kryo 670: 1× 2.7 GHz + 3× 2.4 GHz (A78) + 4× 1.9 GHz (A55) | 8× Kryo Gen 6, all high-performance cores, up to 2.36 GHz | Same Lemans hardware as SA8775P |
| AI (NPU) | Hexagon 770, up to **12 TOPS** | Two Hexagon tensor processors, up to **100 dense TOPS** (50 on QCS9075-AC) | Lemans family; check your SKU |
| GPU | Adreno 643 @ 812 MHz | Adreno 663 @ up to 800 MHz | Lemans family |
| Memory | Up to 16 GB LPDDR5 (2×16-bit) | Up to 36 GB LPDDR5 with inline ECC | Lemans family |
| Real-time / safety | None dedicated | MCU-like subsystem with 4 real-time cores; QCS9100 adds a safety island (SIL3 planned); 8× CAN-FD | Automotive safety features (check docs) |
| Temperature | Commercial/industrial (check SKU) | −40 °C to +115 °C (IQ-9) | Automotive grade |
| Who manages clocks/power | Linux | Linux (SA8775P, IQ-9) | **A firmware VM via SCMI**; Linux asks the firmware |
| Public security docs | Yes: Dragonwing secure boot, QFPROM fuses, debug policy | Yes for QCS9075 / QCS9100 (IoT); SA8775P automotive details under NDA | Under NDA |
| Longevity | Expected to July 2036 | IQ-9 supported until 2038 | Automotive programme |
| Typical cost to try | Board from ~US$60 | Development kits, far higher | Development kits via Qualcomm/partners |

## Security: what's the same, what differs

| Topic | Same on both | Differs |
|---|---|---|
| Secure boot | PBL in ROM, signed images, OEM root key hash in QFPROM fuses, anti-rollback, SecTools v2 signing; public Dragonwing guides cover QCS6490 and QCS9075/QCS9100 | Fuse addresses and lists differ per chip (separate tabs in Qualcomm's fuse tables); automotive chips add hypervisor and VM verification |
| Debug lock | Debug-disable fuses per domain; signed debug policy re-opens JTAG, RAM dumps and TEE logs for listed serial numbers | Lemans chips have more domains (safety island, real-time cores); SA8255P also has the firmware VM to consider |
| Root of trust | QFPROM + ROM; Qualcomm's design generation is not stated publicly for either chip | Check which secure-boot generation (v2 or TME-based v3) each uses in SecTools docs |
| Boot images | Qualcomm boot loaders before Linux | Automotive images add hypervisor, QNX/Android/Linux VMs and safety firmware |

**Why this matters for you:** the Dragon Q6A is a low-cost practice platform for Qualcomm secure boot, fuses and debug policy. The procedure in Qualcomm's public guide is the same for QCS6490 and the IQ-9 (Lemans) chips, and SA8775P/SA8255P share that silicon family. Only fuse maps and automotive-specific layers differ.

## Other Qualcomm IoT chips for scale

| Series | Example | AI | CPU | Use |
|---|---|---|---|---|
| IQ6 | IQ-615 | 1.1 TOPS | 8-core | HMIs, gateways |
| Q5 | QCS5430 | (lower than QCS6490) | Kryo 670 | Pin-compatible with QCS6490, lower tier |
| **Q6** | **QCS6490** | **12 TOPS** | **8-core Kryo 670** | **Edge AI, cameras, IoT** |
| IQ8 | IQ-8275 / IQ-8300 | 40 TOPS | 8-core | Machine vision, PLCs |
| IQ9 | IQ-9075 / IQ-9100 (= SA8775P family) | 100 TOPS | 8-core | Edge AI boxes, robotics |
| IQ10 | IQ-10800 | up to 700 TOPS (sparse) | up to 18 Oryon cores | Humanoid / mobile robots |

## Sources

- [Qualcomm QCS6490 product page](https://www.qualcomm.com/internet-of-things/products/q6-series/qcs6490) and [product brief](https://docs.qualcomm.com/doc/87-28733-1/87-28733-1_REV_F_QUALCOMM_QCS6490_QCM6490_Processors_Product_Brief.pdf)
- [Qualcomm IQ-9075 page](https://www.qualcomm.com/internet-of-things/products/iq9-series/iq-9075), [IQ9 Series product brief](https://docs.qualcomm.com/doc/87-83840-1/87-83840-1_REV_A_Qualcomm_IQ9_Series_Product_Brief.pdf), [IQ9 Series family table](https://www.qualcomm.com/internet-of-things/products/iq9-series)
- [CNX Software: IQ9, IQ8, IQ6 introduction](https://cnx-software.com/?p=138741)
- [SBC Wiki: Dragonwing IQ9 (codename Lemans, also known as SA8775P)](https://sbcwiki.pages.dev/docs/soc-manufacturers/qualcomm/dragonwing-iq9/)
- [LKML: SA8255P as a Lemans family SoC](https://lkml.iu.edu/2605.0/06892.html)
- [Qualcomm Dragonwing: Set the QFPROM fuses](https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses) and [Sign and flash the images](https://dragonwingdocs.qualcomm.com/System/Security/sign-and-flash-the-images)
- [Qualcomm IQ-10800](https://www.qualcomm.com/internet-of-things/products/iq10-series/iq-10800)
