"""uds_lab.py - a tiny UDS (ISO 14229) ECU simulator and tester over ISO-TP (ISO 15765-2).

For LEARNING on your own lab bus only.

  On Pi-2 (ECU):     python uds_lab.py ecu    --channel can0
  On Pi-2 (tester):  python uds_lab.py tester --channel can1   (2-channel HAT, same bus)
  Attack demo:       python uds_lab.py attack --channel can1    (brute-forces the weak 0x27 key)
  No hardware:       python uds_lab.py selftest                 (ECU + tester on a virtual bus)

ECU supports: 0x10 session control, 0x11 ECU reset, 0x22 read DID, 0x2E write DID (needs unlock),
              0x27 security access (deliberately WEAK seed/key + attempt lockout), 0x3E tester present.
Addressing:   tester -> ECU 0x7E0, ECU -> tester 0x7E8 (11-bit, like OBD/UDS on many cars).
"""
import argparse
import os
import threading
import time

import can
import isotp

REQ_ID, RESP_ID = 0x7E0, 0x7E8
NRC = {0x11: "serviceNotSupported", 0x12: "subFunctionNotSupported", 0x13: "incorrectMessageLength",
       0x22: "conditionsNotCorrect", 0x24: "requestSequenceError", 0x31: "requestOutOfRange",
       0x33: "securityAccessDenied", 0x35: "invalidKey", 0x36: "exceededNumberOfAttempts",
       0x37: "requiredTimeDelayNotExpired", 0x7F: "serviceNotSupportedInActiveSession"}
SECRET = 0x5A3C                              # the "OEM secret" of this ECU: weak on purpose


def weak_key(seed: int) -> int:
    """The kind of seed->key algorithm that gets reverse-engineered from a tester tool."""
    return (seed ^ SECRET) & 0xFFFF


def make_stack(bus, rx, tx):
    addr = isotp.Address(isotp.AddressingMode.Normal_11bits, rxid=rx, txid=tx)
    return isotp.NotifierBasedCanStack(bus, can.Notifier(bus, []), address=addr,
                                       params={"tx_padding": 0x00, "blocking_send": True})


class Ecu:
    def __init__(self):
        self.session = 0x01                  # default session
        self.unlocked = False
        self.seed = None
        self.failed = 0
        self.locked_until = 0.0
        self.dids = {0xF190: b"MAT1234567890VIN", 0xF18C: b"SN-0042", 0x0100: b"\x00"}

    def neg(self, sid, code):
        return bytes([0x7F, sid, code])

    def handle(self, req: bytes) -> bytes:
        sid = req[0]
        if sid == 0x10:                                           # DiagnosticSessionControl
            if len(req) != 2: return self.neg(sid, 0x13)
            if req[1] not in (0x01, 0x02, 0x03): return self.neg(sid, 0x12)
            self.session, self.unlocked = req[1], False           # session change re-locks
            return bytes([0x50, req[1], 0x00, 0x32, 0x01, 0xF4])  # P2=50 ms, P2*=5000 ms
        if sid == 0x3E:
            return bytes([0x7E, 0x00])
        if sid == 0x11:
            self.__init__()
            return bytes([0x51, req[1] if len(req) > 1 else 0x01])
        if sid == 0x22:                                           # ReadDataByIdentifier
            if len(req) != 3: return self.neg(sid, 0x13)
            did = int.from_bytes(req[1:3], "big")
            if did not in self.dids: return self.neg(sid, 0x31)
            return bytes([0x62]) + req[1:3] + self.dids[did]
        if sid == 0x27:                                           # SecurityAccess
            if self.session != 0x03: return self.neg(sid, 0x7F)
            if time.monotonic() < self.locked_until: return self.neg(sid, 0x37)
            if len(req) >= 2 and req[1] == 0x01:                  # requestSeed
                self.seed = int.from_bytes(os.urandom(2), "big")
                return bytes([0x67, 0x01]) + self.seed.to_bytes(2, "big")
            if len(req) == 4 and req[1] == 0x02:                  # sendKey
                if self.seed is None: return self.neg(sid, 0x24)
                ok = int.from_bytes(req[2:4], "big") == weak_key(self.seed)
                self.seed = None
                if ok:
                    self.unlocked, self.failed = True, 0
                    return bytes([0x67, 0x02])
                self.failed += 1
                if self.failed >= 3:                              # defence: lockout + delay
                    self.locked_until, self.failed = time.monotonic() + 10, 0
                    return self.neg(sid, 0x36)
                return self.neg(sid, 0x35)
            return self.neg(sid, 0x12)
        if sid == 0x2E:                                           # WriteDataByIdentifier
            if not self.unlocked: return self.neg(sid, 0x33)
            did = int.from_bytes(req[1:3], "big")
            self.dids[did] = bytes(req[3:])
            return bytes([0x6E]) + req[1:3]
        return self.neg(sid, 0x11)


def run_ecu(bus, stop=None):
    stack, ecu = make_stack(bus, REQ_ID, RESP_ID), Ecu()
    stack.start()
    print("ECU listening on 0x7E0, answering on 0x7E8")
    try:
        while not (stop and stop.is_set()):
            req = stack.recv(block=True, timeout=0.2)
            if req:
                resp = ecu.handle(req)
                print(f"  ECU  <- {req.hex(' ')}   -> {resp.hex(' ')}")
                stack.send(resp)
    finally:
        stack.stop()


class Tester:
    def __init__(self, bus):
        self.stack = make_stack(bus, RESP_ID, REQ_ID)
        self.stack.start()

    def request(self, data: bytes) -> bytes:
        self.stack.send(data)
        resp = self.stack.recv(block=True, timeout=2.0)
        if resp is None:
            raise TimeoutError("no response")
        text = f"NRC 0x{resp[2]:02X} {NRC.get(resp[2], '')}" if resp[0] == 0x7F else resp.hex(" ")
        print(f"  TESTER {data.hex(' '):<14} -> {text}")
        return resp

    def unlock(self, key_fn=weak_key) -> bool:
        seed = self.request(b"\x27\x01")
        if seed[0] != 0x67: return False
        key = key_fn(int.from_bytes(seed[2:4], "big"))
        return self.request(b"\x27\x02" + key.to_bytes(2, "big"))[0] == 0x67

    def close(self):
        self.stack.stop()


def run_tester(bus) -> dict:
    t, r = Tester(bus), {}
    print("1) default session: read VIN, try a protected write")
    r["vin"] = t.request(b"\x22\xF1\x90")[3:]
    r["write_denied"] = t.request(b"\x2E\x01\x00\x01")[2] == 0x33
    print("2) extended session + security access")
    t.request(b"\x10\x03")
    r["unlocked"] = t.unlock()
    r["write_ok"] = t.request(b"\x2E\x01\x00\x01")[0] == 0x6E
    t.close()
    return r


def run_attack(bus) -> dict:
    """Wrong keys trigger the lockout; then show why a leaked algorithm breaks 0x27 for every car."""
    t, r = Tester(bus), {}
    t.request(b"\x10\x03")
    print("attacker guesses keys without the algorithm:")
    codes = []
    for guess in (0x0000, 0x1111, 0x2222, 0x3333):
        t.request(b"\x27\x01")
        codes.append(t.request(b"\x27\x02" + guess.to_bytes(2, "big"))[2])
    r["lockout"] = 0x36 in codes and codes[-1] == 0x37
    print("after the delay, the attacker uses the algorithm leaked from a tester tool:")
    t.request(b"\x11\x01")                       # (in the lab we reset instead of waiting 10 s)
    t.request(b"\x10\x03")
    r["leaked_algorithm_unlocks"] = t.unlock(weak_key)
    print("lesson: 0x27 security = secrecy of one shared algorithm. 0x29 uses per-tester certificates instead.")
    t.close()
    return r


def open_bus(args):
    if args.cmd == "selftest":
        return can.Bus(interface="virtual", channel="uds_selftest", receive_own_messages=False)
    return can.Bus(interface=args.interface, channel=args.channel, bitrate=args.bitrate)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("cmd", choices=["ecu", "tester", "attack", "selftest"])
    p.add_argument("--interface", default="socketcan")
    p.add_argument("--channel", default="can0")
    p.add_argument("--bitrate", type=int, default=500000)
    args = p.parse_args()
    if args.cmd == "ecu":
        run_ecu(open_bus(args)); return
    if args.cmd in ("tester", "attack"):
        bus = open_bus(args)
        print((run_tester if args.cmd == "tester" else run_attack)(bus)); return
    # selftest: ECU in a thread, tester and attacker in the main thread, all on one virtual bus
    ecu_bus = can.Bus(interface="virtual", channel="uds_selftest")
    stop = threading.Event()
    th = threading.Thread(target=run_ecu, args=(ecu_bus, stop), daemon=True)
    th.start()
    time.sleep(0.2)
    r1 = run_tester(can.Bus(interface="virtual", channel="uds_selftest"))
    r2 = run_attack(can.Bus(interface="virtual", channel="uds_selftest"))
    stop.set()
    th.join()
    ok = r1["vin"] == b"MAT1234567890VIN" and r1["write_denied"] and r1["unlocked"] and r1["write_ok"] \
        and r2["lockout"] and r2["leaked_algorithm_unlocks"]
    print("SELFTEST", "PASSED" if ok else f"FAILED {r1} {r2}")
    raise SystemExit(0 if ok else 1)


if __name__ == "__main__":
    main()
