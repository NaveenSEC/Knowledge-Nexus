"""Lab 09 - Post-quantum: ML-KEM-768 (FIPS 203), ML-DSA-65 (FIPS 204), and a hybrid key exchange.

Uses the pure-Python reference packages kyber-py and dilithium-py: good for learning,
NOT constant-time, never for production. Run:  python 09_post_quantum.py
"""
import os
import time
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, ed25519, x25519
from cryptography.hazmat.primitives.kdf.hkdf import HKDF
from dilithium_py.ml_dsa import ML_DSA_65
from kyber_py.ml_kem import ML_KEM_768
from lab_utils import banner, hx


def raw(pub) -> bytes:
    return pub.public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)


def main() -> dict:
    r = {}
    banner("Lab 09a: ML-KEM-768 key encapsulation")
    t = time.perf_counter()
    ek, dk = ML_KEM_768.keygen()               # receiver
    key_s, ct = ML_KEM_768.encaps(ek)          # sender: random shared key + ciphertext
    key_r = ML_KEM_768.decaps(dk, ct)          # receiver recovers it
    r["mlkem"] = key_s == key_r
    print(f"encapsulation key {len(ek)} B, ciphertext {len(ct)} B, shared key {len(key_s)} B, "
          f"match={r['mlkem']} ({(time.perf_counter()-t)*1e3:.0f} ms in pure Python)")
    bad = bytearray(ct); bad[0] ^= 1
    r["mlkem_implicit_reject"] = ML_KEM_768.decaps(dk, bytes(bad)) != key_s
    print(f"tampered ciphertext gives an unrelated key (implicit rejection): {r['mlkem_implicit_reject']}")

    banner("Lab 09b: ML-DSA-65 signature")
    pk, sk = ML_DSA_65.keygen()
    sig = ML_DSA_65.sign(sk, b"ECU firmware v3.0")
    r["mldsa"] = ML_DSA_65.verify(pk, b"ECU firmware v3.0", sig)
    r["mldsa_rejects"] = not ML_DSA_65.verify(pk, b"ECU firmware v3.1", sig)
    print(f"public key {len(pk)} B, signature {len(sig)} B, valid={r['mldsa']}, altered rejected={r['mldsa_rejects']}")

    banner("Lab 09c: size comparison (what changes for CAN, certificates, boot ROM)")
    e = ed25519.Ed25519PrivateKey.generate()
    p = ec.generate_private_key(ec.SECP256R1())
    rows = [
        ("X25519 key exchange", len(raw(x25519.X25519PrivateKey.generate().public_key())), 32),
        ("ML-KEM-768", len(ek), len(ct)),
        ("Ed25519 signature", len(raw(e.public_key())), len(e.sign(b"x"))),
        ("ECDSA P-256 signature", 65, len(p.sign(b"x", ec.ECDSA(hashes.SHA256())))),
        ("ML-DSA-65 signature", len(pk), len(sig)),
    ]
    print(f"{'scheme':<24}{'public key':>12}{'ct / sig':>12}")
    for name, a, b in rows:
        print(f"{name:<24}{a:>10} B{b:>10} B")

    banner("Lab 09d: hybrid X25519 + ML-KEM-768 (the X25519MLKEM768 idea used in TLS)")
    a, b = x25519.X25519PrivateKey.generate(), x25519.X25519PrivateKey.generate()
    ss_classic = a.exchange(b.public_key())
    ss_pq, ct2 = ML_KEM_768.encaps(ek)
    transcript = raw(a.public_key()) + raw(b.public_key()) + ct2
    k1 = HKDF(hashes.SHA256(), 32, None, b"hybrid" + transcript).derive(ss_classic + ss_pq)
    k2 = HKDF(hashes.SHA256(), 32, None, b"hybrid" + transcript).derive(b.exchange(a.public_key()) + ML_KEM_768.decaps(dk, ct2))
    r["hybrid"] = k1 == k2
    print(f"both sides derive {hx(k1, 16)}: {r['hybrid']}")
    print("Secure if EITHER X25519 or ML-KEM holds: protection against 'harvest now, decrypt later'.")
    return r


if __name__ == "__main__":
    main()
