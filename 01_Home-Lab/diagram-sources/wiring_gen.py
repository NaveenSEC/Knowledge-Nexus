# Wiring diagram: boxes + numbered, colour-coded cables, drawn as SVG.
W, H = 1500, 860
C = {"eth": "#2E6FD8", "pwr": "#8A8A8A", "uart": "#222222", "usb": "#7B4FC7", "can": "#E07B00", "hdmi": "#1F8A55", "swd": "#C0392B", "la": "#B8860B"}
boxes = {
 "home":   (30, 30, 200, 80, "#FFFFFF", "#C8C4BC", "Home router", ["internet, family Wi-Fi"]),
 "router": (260, 30, 210, 80, "#EEEDFB", "#5B4FC7", "Lab router / firewall", ["WAN ← home, LAN → switch", "10.10.0.1"]),
 "switch": (500, 30, 230, 80, "#EEEDFB", "#5B4FC7", "8-port gigabit switch", ["lab network 10.10.0.0/24"]),
 "laptop": (760, 30, 300, 80, "#E3F4EE", "#1F7A55", "Laptop (Windows)", ["PuTTY, Wireshark, VS, CubeIDE", "10.10.0.100"]),
 "hub":    (1110, 30, 350, 80, "#F2EFE9", "#C8C4BC", "Powered USB hub (7 ports)", ["3× USB-UART · ST-LINK · analyser", "USB-CAN · Q6A EDL"]),
 "pi1":    (330, 260, 260, 140, "#EEEDFB", "#5B4FC7", "Pi-1 · Raspberry Pi 4 (QNX)", ["RJ45 · USB-C 5 V/3 A · micro-HDMI 0", "UART: pins 8 (TX) / 10 (RX) / 6 (GND)", "CAN HAT on SPI0", "10.10.0.11"]),
 "pi2":    (640, 260, 260, 140, "#E3F4EE", "#1F7A55", "Pi-2 · Raspberry Pi 4 (Linux)", ["RJ45 · USB-C 5 V/3 A", "UART: pins 8 / 10 / 6", "2-ch CAN HAT: can0 + can1", "10.10.0.12"]),
 "q6a":    (950, 260, 260, 140, "#FBEAE7", "#B5523B", "Dragon Q6A (QCS6490)", ["RJ45 · power per Radxa spec", "debug UART header", "USB for EDL flashing + EDL button", "10.10.0.20"]),
 "la":     (1290, 260, 180, 120, "#FFF8E8", "#B8860B", "Logic analyser", ["8 ch, 3.3 V", "UART / SPI / CAN-TTL", "share GND"]),
 "stm":    (1260, 480, 210, 130, "#FBEAE7", "#B5523B", "STM32 Discovery", ["ST-LINK USB: power,", "SWD debug, virtual COM", "CAN_TX/RX → transceiver"]),
 "pd":     (30, 460, 210, 140, "#F2EFE9", "#8A8A8A", "Power", ["USB-C PD station / PSUs", "Pi 4: 5 V / 3 A each", "Q6A: Radxa adapter", "router, switch, hub: own PSUs"]),
 "monitor":(330, 650, 260, 70, "#FFFFFF", "#C8C4BC", "Monitor + USB keyboard", ["first QNX boot only"]),
 "usbcan": (640, 650, 260, 70, "#FFF1E0", "#E07B00", "USB-CAN adapter", ["CANable / PCAN-USB (laptop side)"]),
}
cables = [  # id, kind, points, label point
 ("C1", "eth", [(230, 70), (260, 70)], (245, 70)),
 ("C2", "eth", [(470, 70), (500, 70)], (485, 70)),
 ("C6", "eth", [(730, 70), (760, 70)], (745, 70)),
 ("C3", "eth", [(560, 110), (560, 150), (380, 150), (380, 260)], (380, 200)),
 ("C4", "eth", [(600, 110), (600, 165), (690, 165), (690, 260)], (690, 200)),
 ("C5", "eth", [(640, 110), (640, 180), (1000, 180), (1000, 260)], (1000, 200)),
 ("C16", "usb", [(1060, 70), (1110, 70)], (1085, 70)),
 ("C10", "uart", [(1140, 110), (1140, 205), (470, 205), (470, 260)], (470, 232)),
 ("C11", "uart", [(1170, 110), (1170, 220), (780, 220), (780, 260)], (780, 240)),
 ("C12", "uart", [(1200, 110), (1200, 235), (1090, 235), (1090, 260)], (1150, 235)),
 ("C14", "usb", [(1330, 110), (1330, 260)], (1330, 185)),
 ("C17", "usb", [(1210, 340), (1250, 340), (1250, 245), (1400, 245), (1400, 110)], (1250, 300)),
 ("C13", "usb", [(1460, 55), (1490, 55), (1490, 545), (1470, 545)], (1490, 420)),
 ("C15", "usb", [(1460, 90), (1480, 90), (1480, 685), (900, 685)], (1100, 685)),
 ("C7", "pwr", [(240, 480), (400, 480), (400, 400)], (310, 480)),
 ("C8", "pwr", [(240, 500), (710, 500), (710, 400)], (620, 500)),
 ("C9", "pwr", [(240, 520), (1020, 520), (1020, 400)], (930, 520)),
 ("C18", "hdmi", [(470, 400), (470, 650)], (470, 600)),
 ("C19", "la", [(1380, 380), (1380, 412), (870, 412), (870, 400)], (1120, 412)),
]
can_y = 432
svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Lato, Carlito, Arial, sans-serif">',
       f'<rect width="{W}" height="{H}" fill="#fff"/>']
# CAN bus
svg.append(f'<line x1="300" y1="{can_y}" x2="1400" y2="{can_y}" stroke="{C["can"]}" stroke-width="6"/>')
svg.append(f'<line x1="300" y1="{can_y+10}" x2="1400" y2="{can_y+10}" stroke="{C["can"]}" stroke-width="3" stroke-dasharray="10 6"/>')
for x in (300, 1400):
    svg.append(f'<rect x="{x-24}" y="{can_y-8}" width="48" height="26" rx="4" fill="#fff" stroke="{C["can"]}" stroke-width="2"/><text x="{x}" y="{can_y+10}" font-size="12" text-anchor="middle" fill="{C["can"]}">120 Ω</text>')
for x0, y0 in [(530, 400), (760, 400), (840, 400), (1300, 480), (770, 650)]:
    y1 = can_y if y0 < can_y else can_y + 10
    svg.append(f'<line x1="{x0}" y1="{y0}" x2="{x0}" y2="{y1}" stroke="{C["can"]}" stroke-width="4"/>')
svg.append(f'<rect x="900" y="{can_y+16}" width="360" height="22" rx="4" fill="#fff"/><text x="905" y="{can_y+32}" font-size="13.5" font-weight="700" fill="{C["can"]}">C20 CAN bus: CAN_H (solid) · CAN_L (dashed) · GND</text>')
# cables
for cid, kind, pts, lp in cables:
    d = " ".join(f"{'M' if i == 0 else 'L'}{p[0]:.0f},{p[1]:.0f}" for i, p in enumerate(pts))
    dash = ' stroke-dasharray="8 6"' if kind == "pwr" else (' stroke-dasharray="3 4"' if kind == "la" else "")
    svg.append(f'<path d="{d}" fill="none" stroke="{C[kind]}" stroke-width="3.5"{dash}/>')
    mx, my = lp
    svg.append(f'<rect x="{mx-19}" y="{my-11}" width="38" height="20" rx="10" fill="{C[kind]}"/><text x="{mx}" y="{my+4}" font-size="12" fill="#fff" text-anchor="middle" font-weight="700">{cid}</text>')
# boxes on top (drawn after cables)
for n, (x, y, w, h, fill, stroke, title, lines) in boxes.items():
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{fill}" stroke="{stroke}" stroke-width="2"/>')
    svg.append(f'<text x="{x+w/2}" y="{y+24}" font-size="16" font-weight="700" text-anchor="middle" fill="#222">{title}</text>')
    for i, l in enumerate(lines):
        svg.append(f'<text x="{x+w/2}" y="{y+46+i*20}" font-size="13" text-anchor="middle" fill="#444">{l}</text>')
# legend
lx, ly = 30, 770
items = [("eth", "Ethernet (Cat6)", ""), ("pwr", "Power", "8 6"), ("uart", "Serial debug (USB-UART 3.3 V)", ""), ("usb", "USB", ""),
         ("can", "CAN bus", ""), ("hdmi", "micro-HDMI", ""), ("la", "Logic analyser probes", "3 4")]
x = lx
for k, label, dash in items:
    da = f' stroke-dasharray="{dash}"' if dash else ""
    svg.append(f'<line x1="{x}" y1="{ly}" x2="{x+36}" y2="{ly}" stroke="{C[k]}" stroke-width="4"{da}/><text x="{x+44}" y="{ly+5}" font-size="13.5" fill="#333">{label}</text>')
    x += 46 + len(label) * 7.2 + 24
svg.append(f'<text x="{lx}" y="{ly+40}" font-size="13.5" fill="#555">Cable numbers C1–C20 match the cable table in 01_Home-Lab/Connections.md · all serial and logic levels are 3.3 V · every debug lead also needs GND</text>')
svg.append('</svg>')
open("wiring.svg", "w").write("\n".join(svg))
html = f'<html><head><meta charset="utf-8"><link rel="stylesheet" href="../style.css"></head><body style="width:{W}px;padding:0"><h1 style="margin:22px 0 4px">Home lab: connection and wiring diagram</h1><div class="sub" style="margin-bottom:6px">Every cable, numbered: network, power, serial debug, USB, CAN, HDMI and logic-analyser probes</div>{open("wiring.svg").read()}</body></html>'
open("wiring.html", "w").write(html)
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(device_scale_factor=2, viewport={"width": W + 40, "height": 300})
    pg.goto("file:///home/claude/diagrams/wiring/wiring.html"); pg.screenshot(path="wiring.png", full_page=True); b.close()
print("ok")
