"""Lab 02 - AES-GCM: tamper detection, and what nonce reuse breaks.

1. GCM rejects a single flipped bit (authentication tag).
2. Reusing a nonce with CTR/GCM: C1 xor C2 = P1 xor P2, so knowing one message reveals the other.
Run:  python 02_aead_and_nonce_reuse.py
"""
import os
from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from lab_utils import banner, hx, xor


def main() -> dict:
    banner("Lab 02: AEAD (AES-GCM) and nonce reuse")
    key = AESGCM.generate_key(bit_length=256)
    gcm = AESGCM(key)
    nonce = os.urandom(12)
    aad = b"CAN-ID=0x123"            # authenticated but not encrypted (header)
    msg = b"brake_pressure=042"
    ct = gcm.encrypt(nonce, msg, aad)
    print(f"ciphertext+tag: {hx(ct)}  ({len(ct)} bytes = {len(msg)} data + 16 tag)")
    assert gcm.decrypt(nonce, ct, aad) == msg

    tampered = bytearray(ct)
    tampered[0] ^= 0x01
    try:
        gcm.decrypt(nonce, bytes(tampered), aad)
        tamper_detected = False
    except InvalidTag:
        tamper_detected = True
    print(f"1 bit flipped  -> rejected: {tamper_detected}")
    try:
        gcm.decrypt(nonce, ct, b"CAN-ID=0x124")
        aad_detected = False
    except InvalidTag:
        aad_detected = True
    print(f"header changed -> rejected: {aad_detected}")

    banner("Nonce reuse (the classic mistake)")
    p1 = b"unlock_doors=false;speed=030"
    p2 = b"SECRET-PIN=4242;owner=naveen"
    c1 = gcm.encrypt(nonce, p1, None)[:-16]
    c2 = gcm.encrypt(nonce, p2, None)[:-16]   # same key, SAME nonce
    leaked = xor(xor(c1, c2), p1)              # attacker knows p1 (e.g. a fixed status message)
    print(f"attacker knows p1 and sees c1, c2 -> recovers p2: {leaked!r}")
    print("GCM also loses integrity under nonce reuse (the GHASH key can be recovered).")
    print("Rule: never repeat a nonce under one key. Use a counter, or AES-GCM-SIV / XChaCha20.")
    return {"tamper_detected": tamper_detected, "aad_detected": aad_detected, "recovered": leaked == p2}


if __name__ == "__main__":
    main()
