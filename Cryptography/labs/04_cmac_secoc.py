"""Lab 04 - AES-CMAC and an AUTOSAR SecOC-style protected CAN message.

SecOC adds a truncated MAC and a freshness value (counter) to each PDU so a
receiver can detect forged and replayed frames. Here: 24-bit truncated CMAC +
8-bit truncated freshness, as in the common "24Bit-CMAC-8Bit-FV" profile.
Simplified for learning - not a conformant SecOC implementation.
Run:  python 04_cmac_secoc.py
"""
import os
from cryptography.hazmat.primitives.cmac import CMAC
from cryptography.hazmat.primitives.ciphers import algorithms
from lab_utils import banner

MAC_BITS, FV_BITS = 24, 8


def cmac(key: bytes, data: bytes) -> bytes:
    c = CMAC(algorithms.AES(key))
    c.update(data)
    return c.finalize()


class Sender:
    def __init__(self, key: bytes, data_id: int):
        self.key, self.data_id, self.fv = key, data_id, 0

    def send(self, payload: bytes) -> bytes:
        self.fv += 1
        full = self.data_id.to_bytes(2, "big") + payload + self.fv.to_bytes(8, "big")
        mac = cmac(self.key, full)[: MAC_BITS // 8]
        return payload + bytes([self.fv & 0xFF]) + mac         # secured PDU


class Receiver:
    def __init__(self, key: bytes, data_id: int):
        self.key, self.data_id, self.last_fv = key, data_id, 0

    def receive(self, pdu: bytes) -> tuple[bool, str]:
        payload, fv_lsb, mac = pdu[:-4], pdu[-4], pdu[-3:]
        # rebuild the full counter from its low 8 bits (must be newer than last accepted)
        cand = (self.last_fv & ~0xFF) | fv_lsb
        if cand <= self.last_fv:
            cand += 0x100
        full = self.data_id.to_bytes(2, "big") + payload + cand.to_bytes(8, "big")
        if cmac(self.key, full)[: MAC_BITS // 8] != mac:
            return False, "MAC mismatch (forged, tampered or replayed)"
        self.last_fv = cand
        return True, f"accepted, freshness={cand}"


def main() -> dict:
    banner("Lab 04: AES-CMAC and SecOC-style freshness")
    key = os.urandom(16)        # in a real ECU this key lives in the SHE/HSM key slot
    tx, rx = Sender(key, 0x0123), Receiver(key, 0x0123)

    f1 = tx.send(b"\x00\x2a")    # e.g. brake request
    f2 = tx.send(b"\x00\x2b")
    print(f"frame 1 on the bus: {f1.hex()}  (payload | FV-lsb | 24-bit MAC)")
    r = {"valid_1": rx.receive(f1)[0], "valid_2": rx.receive(f2)[0]}

    ok, why = rx.receive(f1)                          # attacker replays frame 1
    r["replay_rejected"] = not ok
    print(f"replay of frame 1 -> {why}")

    forged = bytearray(tx.send(b"\x00\x2c"))
    forged[1] ^= 0xFF                                 # change the data, keep the MAC
    ok, why = rx.receive(bytes(forged))
    r["tamper_rejected"] = not ok
    print(f"tampered payload  -> {why}")
    print(f"\nA 24-bit MAC means a blind forgery succeeds with probability 1/{2**MAC_BITS:,} per try;")
    print("SecOC accepts this because the bus is slow and failed MACs are counted and reported.")
    return r


if __name__ == "__main__":
    main()
