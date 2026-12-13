"""Lab 07 - Diffie-Hellman, X25519, ECDH P-256, and the man-in-the-middle.

Run:  python 07_key_exchange.py
"""
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, x25519
from cryptography.hazmat.primitives.kdf.hkdf import HKDF
from lab_utils import banner, hx
import secrets


def kdf(secret: bytes) -> bytes:
    return HKDF(hashes.SHA256(), 32, salt=None, info=b"lab07 session").derive(secret)


def main() -> dict:
    r = {}
    banner("Lab 07a: classic DH with small numbers")
    p, g = 0xFFFFFFFFFFFFFFC5, 5            # 64-bit prime: toy only (real: 3072-bit groups, RFC 3526/7919)
    a, b = secrets.randbelow(p - 2) + 1, secrets.randbelow(p - 2) + 1
    A, B = pow(g, a, p), pow(g, b, p)
    r["dh"] = pow(B, a, p) == pow(A, b, p)
    print(f"Alice sends A={A:#x}, Bob sends B={B:#x}; both compute the same secret: {r['dh']}")

    banner("Lab 07b: X25519 (modern default)")
    ak, bk = x25519.X25519PrivateKey.generate(), x25519.X25519PrivateKey.generate()
    s1, s2 = ak.exchange(bk.public_key()), bk.exchange(ak.public_key())
    r["x25519"] = s1 == s2
    raw = ak.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
    print(f"public key {len(raw)} bytes, shared secret {hx(s1, 16)} -> session key {hx(kdf(s1), 16)}")

    banner("Lab 07c: ECDH on P-256 (used in automotive PKI, V2X, UDS 0x29 sessions)")
    ap, bp = ec.generate_private_key(ec.SECP256R1()), ec.generate_private_key(ec.SECP256R1())
    r["p256"] = ap.exchange(ec.ECDH(), bp.public_key()) == bp.exchange(ec.ECDH(), ap.public_key())
    print(f"P-256 shared secret matches: {r['p256']}")

    banner("Lab 07d: unauthenticated DH -> man in the middle")
    mallory_a, mallory_b = x25519.X25519PrivateKey.generate(), x25519.X25519PrivateKey.generate()
    # Mallory swaps the public keys in transit
    alice_key = kdf(ak.exchange(mallory_a.public_key()))
    bob_key = kdf(bk.exchange(mallory_b.public_key()))
    m_with_alice = kdf(mallory_a.exchange(ak.public_key()))
    m_with_bob = kdf(mallory_b.exchange(bk.public_key()))
    r["mitm"] = alice_key == m_with_alice and bob_key == m_with_bob and alice_key != bob_key
    print(f"Alice and Bob think they share a key, but each shares it with Mallory: {r['mitm']}")
    print("Fix: authenticate the exchange - sign the public keys (TLS certificates, UDS 0x29 certificates).")
    return r


if __name__ == "__main__":
    main()
