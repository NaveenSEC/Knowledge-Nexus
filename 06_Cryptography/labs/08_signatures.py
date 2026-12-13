"""Lab 08 - ECDSA P-256, Ed25519, a UDS 0x29-style challenge, and the nonce-reuse attack.

The attack part uses a tiny pure-Python ECDSA so we can force the same nonce k twice
(the PlayStation 3 mistake). Run:  python 08_signatures.py
"""
import hashlib
import os
import secrets
from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.asymmetric import ec, ed25519
from lab_utils import banner

# NIST P-256 domain parameters
P = 0xFFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF
A = P - 3
N = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551
G = (0x6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296,
     0x4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5)


def add(p1, p2):
    if p1 is None:
        return p2
    if p2 is None:
        return p1
    if p1[0] == p2[0] and (p1[1] + p2[1]) % P == 0:
        return None
    if p1 == p2:
        lam = (3 * p1[0] * p1[0] + A) * pow(2 * p1[1], -1, P) % P
    else:
        lam = (p2[1] - p1[1]) * pow(p2[0] - p1[0], -1, P) % P
    x = (lam * lam - p1[0] - p2[0]) % P
    return x, (lam * (p1[0] - x) - p1[1]) % P


def mul(k, pt):
    out = None
    while k:
        if k & 1:
            out = add(out, pt)
        pt, k = add(pt, pt), k >> 1
    return out


def h(msg: bytes) -> int:
    return int.from_bytes(hashlib.sha256(msg).digest(), "big")


def sign_with_k(d: int, msg: bytes, k: int):
    r = mul(k, G)[0] % N
    s = pow(k, -1, N) * (h(msg) + r * d) % N
    return r, s


def main() -> dict:
    res = {}
    banner("Lab 08a: UDS 0x29-style challenge-response with ECDSA P-256")
    tester_key = ec.generate_private_key(ec.SECP256R1())     # the tester's private key (cert holds the public key)
    challenge = os.urandom(32)                                 # ECU sends a fresh random challenge
    proof = tester_key.sign(challenge, ec.ECDSA(hashes.SHA256()))
    tester_key.public_key().verify(proof, challenge, ec.ECDSA(hashes.SHA256()))   # ECU verifies with cert key
    res["uds_auth"] = True
    print(f"ECU challenge 32 bytes -> tester proof-of-ownership {len(proof)} bytes (DER) -> verified")
    try:
        tester_key.public_key().verify(proof, os.urandom(32), ec.ECDSA(hashes.SHA256()))
        res["replay_rejected"] = False
    except InvalidSignature:
        res["replay_rejected"] = True
    print(f"old proof replayed against a new challenge rejected: {res['replay_rejected']}")

    banner("Lab 08b: Ed25519")
    ek = ed25519.Ed25519PrivateKey.generate()
    sig = ek.sign(b"update.bin")
    res["ed25519_deterministic"] = sig == ek.sign(b"update.bin")
    print(f"64-byte signature, deterministic nonce (same msg -> same sig): {res['ed25519_deterministic']}")

    banner("Lab 08c: ECDSA nonce reuse leaks the private key")
    d = secrets.randbelow(N - 1) + 1                 # victim's private key
    k = secrets.randbelow(N - 1) + 1                 # BUG: the same k for two signatures
    m1, m2 = b"firmware v1.0", b"firmware v1.1"
    r1, s1 = sign_with_k(d, m1, k)
    r2, s2 = sign_with_k(d, m2, k)
    print(f"both signatures share r = {r1:#x}"[:60] + "…  <- the giveaway")
    k_rec = (h(m1) - h(m2)) * pow(s1 - s2, -1, N) % N
    d_rec = (s1 * k_rec - h(m1)) * pow(r1, -1, N) % N
    res["key_recovered"] = d_rec == d
    print(f"attacker recovered the private key from two public signatures: {res['key_recovered']}")
    print("Fix: RFC 6979 deterministic nonces, Ed25519, or a good TRNG (HSM).")
    return res


if __name__ == "__main__":
    main()
