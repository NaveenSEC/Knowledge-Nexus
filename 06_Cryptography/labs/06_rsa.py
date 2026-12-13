"""Lab 06 - RSA from scratch, why textbook RSA is unsafe, and real RSA (OAEP / PSS).

Run:  python 06_rsa.py
"""
import secrets
from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.asymmetric import padding, rsa
from lab_utils import banner, hx


def is_probable_prime(n: int, rounds: int = 40) -> bool:
    if n < 4:
        return n in (2, 3)
    if n % 2 == 0:
        return False
    d, s = n - 1, 0
    while d % 2 == 0:
        d, s = d // 2, s + 1
    for _ in range(rounds):
        x = pow(secrets.randbelow(n - 3) + 2, d, n)
        if x in (1, n - 1):
            continue
        for _ in range(s - 1):
            x = pow(x, 2, n)
            if x == n - 1:
                break
        else:
            return False
    return True


def random_prime(bits: int) -> int:
    while True:
        p = secrets.randbits(bits) | (1 << bits - 1) | 1
        if is_probable_prime(p):
            return p


def toy_keygen(bits: int = 512):
    e = 65537
    while True:
        p, q = random_prime(bits // 2), random_prime(bits // 2)
        phi = (p - 1) * (q - 1)
        if p != q and phi % e:
            return (p * q, e), pow(e, -1, phi)


def main() -> dict:
    r = {}
    banner("Lab 06a: RSA by hand (512-bit toy - never use this size)")
    (n, e), d = toy_keygen()
    m = int.from_bytes(b"pay 100", "big")
    c = pow(m, e, n)
    r["roundtrip"] = pow(c, d, n) == m
    print(f"n = {hx(n.to_bytes(64, 'big'), 16)} ({n.bit_length()} bits), e = {e}")
    print(f"decrypt(encrypt(m)) == m: {r['roundtrip']}")

    banner("Lab 06b: textbook RSA is malleable")
    # attacker multiplies the ciphertext by 2^e -> plaintext is multiplied by 2, without the key
    c2 = (c * pow(2, e, n)) % n
    m2 = pow(c2, d, n)
    r["malleable"] = m2 == 2 * m
    print(f"original plaintext x2 after attacker edit: {r['malleable']}")
    # deterministic: same message -> same ciphertext, so guesses can be checked
    r["deterministic"] = pow(m, e, n) == c
    print("same plaintext always gives the same ciphertext: an attacker can test guesses like 'yes'/'no'.")

    banner("Lab 06c: real RSA-3072 with OAEP (encrypt) and PSS (sign)")
    key = rsa.generate_private_key(public_exponent=65537, key_size=3072)
    pub = key.public_key()
    oaep = padding.OAEP(mgf=padding.MGF1(hashes.SHA256()), algorithm=hashes.SHA256(), label=None)
    c1, c2 = pub.encrypt(b"pay 100", oaep), pub.encrypt(b"pay 100", oaep)
    r["oaep_randomised"] = c1 != c2 and key.decrypt(c1, oaep) == b"pay 100"
    print(f"OAEP: two encryptions of the same message differ: {c1 != c2}")
    pss = padding.PSS(mgf=padding.MGF1(hashes.SHA256()), salt_length=padding.PSS.MAX_LENGTH)
    sig = key.sign(b"firmware v2.4.1", pss, hashes.SHA256())
    pub.verify(sig, b"firmware v2.4.1", pss, hashes.SHA256())
    try:
        pub.verify(sig, b"firmware v2.4.2", pss, hashes.SHA256())
        r["pss_rejects"] = False
    except InvalidSignature:
        r["pss_rejects"] = True
    print(f"PSS signature: {len(sig)} bytes; altered message rejected: {r['pss_rejects']}")
    return r


if __name__ == "__main__":
    main()
