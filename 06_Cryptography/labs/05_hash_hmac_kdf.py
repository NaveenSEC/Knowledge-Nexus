"""Lab 05 - Hashes, HMAC, HKDF and password hashing.

- Avalanche: one changed bit flips about half of the SHA-256 output.
- Length extension: why hash(secret || msg) is NOT a MAC (shown with the
  textbook SHA-256 padding), and why HMAC is.
- HKDF: one shared secret -> several independent keys.
- scrypt: deliberately slow password hashing.
Run:  python 05_hash_hmac_kdf.py
"""
import hashlib
import hmac
import os
import struct
import time
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.kdf.hkdf import HKDF
from lab_utils import banner, hx


def bit_diff(a: bytes, b: bytes) -> int:
    return sum(bin(x ^ y).count("1") for x, y in zip(a, b))


# --- minimal SHA-256 so we can continue from a known state (length extension) ---
K = [int(x, 16) for x in (
    "428a2f98 71374491 b5c0fbcf e9b5dba5 3956c25b 59f111f1 923f82a4 ab1c5ed5 d807aa98 12835b01 243185be 550c7dc3 "
    "72be5d74 80deb1fe 9bdc06a7 c19bf174 e49b69c1 efbe4786 0fc19dc6 240ca1cc 2de92c6f 4a7484aa 5cb0a9dc 76f988da "
    "983e5152 a831c66d b00327c8 bf597fc7 c6e00bf3 d5a79147 06ca6351 14292967 27b70a85 2e1b2138 4d2c6dfc 53380d13 "
    "650a7354 766a0abb 81c2c92e 92722c85 a2bfe8a1 a81a664b c24b8b70 c76c51a3 d192e819 d6990624 f40e3585 106aa070 "
    "19a4c116 1e376c08 2748774c 34b0bcb5 391c0cb3 4ed8aa4a 5b9cca4f 682e6ff3 748f82ee 78a5636f 84c87814 8cc70208 "
    "90befffa a4506ceb bef9a3f7 c67178f2").split()]


def _rotr(x, n):
    return ((x >> n) | (x << (32 - n))) & 0xFFFFFFFF


def _compress(state, block):
    w = list(struct.unpack(">16I", block))
    for i in range(16, 64):
        s0 = _rotr(w[i-15], 7) ^ _rotr(w[i-15], 18) ^ (w[i-15] >> 3)
        s1 = _rotr(w[i-2], 17) ^ _rotr(w[i-2], 19) ^ (w[i-2] >> 10)
        w.append((w[i-16] + s0 + w[i-7] + s1) & 0xFFFFFFFF)
    a, b, c, d, e, f, g, h = state
    for i in range(64):
        t1 = (h + (_rotr(e, 6) ^ _rotr(e, 11) ^ _rotr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i]) & 0xFFFFFFFF
        t2 = ((_rotr(a, 2) ^ _rotr(a, 13) ^ _rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c))) & 0xFFFFFFFF
        a, b, c, d, e, f, g, h = (t1 + t2) & 0xFFFFFFFF, a, b, c, (d + t1) & 0xFFFFFFFF, e, f, g
    return [(x + y) & 0xFFFFFFFF for x, y in zip(state, [a, b, c, d, e, f, g, h])]


def md_pad(length: int) -> bytes:
    return b"\x80" + b"\x00" * ((55 - length) % 64) + struct.pack(">Q", length * 8)


def extend(digest: bytes, orig_len: int, extra: bytes) -> bytes:
    """Continue SHA-256 from a published digest, without knowing the secret."""
    state = list(struct.unpack(">8I", digest))
    total = orig_len + len(md_pad(orig_len)) + len(extra)
    data = extra + md_pad(total)
    for i in range(0, len(data), 64):
        state = _compress(state, data[i:i + 64])
    return struct.pack(">8I", *state)


def main() -> dict:
    r = {}
    banner("Lab 05a: avalanche effect")
    a, b = hashlib.sha256(b"speed=100").digest(), hashlib.sha256(b"speed=101").digest()
    r["avalanche_bits"] = bit_diff(a, b)
    print(f"SHA-256('speed=100') = {hx(a)}\nSHA-256('speed=101') = {hx(b)}")
    print(f"{r['avalanche_bits']} of 256 bits differ (ideal ~128)")

    banner("Lab 05b: length extension - hash(secret||msg) is not a MAC")
    secret = os.urandom(16)
    msg = b"cmd=read_dtc"
    tag = hashlib.sha256(secret + msg).digest()             # naive "MAC" published with msg
    extra = b";cmd=erase_flash"
    forged_msg = msg + md_pad(len(secret) + len(msg)) + extra   # attacker only needs len(secret)
    forged_tag = extend(tag, len(secret) + len(msg), extra)
    r["length_extension"] = hashlib.sha256(secret + forged_msg).digest() == forged_tag
    print(f"attacker forged a valid tag for a message ending in {extra!r}: {r['length_extension']}")
    good = hmac.new(secret, msg, hashlib.sha256).digest()
    r["hmac_ok"] = hmac.compare_digest(good, hmac.new(secret, msg, hashlib.sha256).digest())
    print("HMAC-SHA256 (or SHA-3 / KMAC) is not vulnerable. Compare tags with hmac.compare_digest.")

    banner("Lab 05c: HKDF - one secret, many keys")
    shared = os.urandom(32)                                  # e.g. an ECDH result
    keys = {}
    for label in (b"enc key", b"mac key", b"secoc key"):
        keys[label] = HKDF(hashes.SHA256(), 16, salt=b"session-42", info=label).derive(shared)
        print(f"{label.decode():<10} {keys[label].hex()}")
    r["hkdf_distinct"] = len(set(keys.values())) == 3

    banner("Lab 05d: password hashing is slow on purpose")
    t = time.perf_counter(); hashlib.sha256(b"P@ssw0rd").digest(); fast = time.perf_counter() - t
    t = time.perf_counter(); hashlib.scrypt(b"P@ssw0rd", salt=os.urandom(16), n=2**14, r=8, p=1); slow = time.perf_counter() - t
    print(f"SHA-256: {fast*1e6:.1f} us   scrypt(n=2^14): {slow*1e3:.1f} ms  -> ~{slow/fast:,.0f}x more work per guess")
    r["scrypt_slower"] = slow > fast
    return r


if __name__ == "__main__":
    main()
