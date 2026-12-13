"""Lab 03 - CBC padding oracle attack (on our own toy server).

The "server" only answers "padding OK / padding bad". That one bit is enough to
decrypt any CBC ciphertext without the key. This is why CBC without a MAC is broken
(POODLE, Lucky13, many embedded bootloaders). Run:  python 03_cbc_padding_oracle.py
"""
import os
from cryptography.hazmat.primitives import padding
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from lab_utils import banner, blocks

_KEY = os.urandom(16)   # the server's secret: the attack never reads it


def server_encrypt(pt: bytes) -> bytes:
    iv = os.urandom(16)
    p = padding.PKCS7(128).padder()
    enc = Cipher(algorithms.AES(_KEY), modes.CBC(iv)).encryptor()
    return iv + enc.update(p.update(pt) + p.finalize()) + enc.finalize()


QUERIES = 0


def oracle(data: bytes) -> bool:
    """Returns True if the padding is valid. That's the whole leak."""
    global QUERIES
    QUERIES += 1
    iv, ct = data[:16], data[16:]
    dec = Cipher(algorithms.AES(_KEY), modes.CBC(iv)).decryptor()
    pt = dec.update(ct) + dec.finalize()
    u = padding.PKCS7(128).unpadder()
    try:
        u.update(pt) + u.finalize()
        return True
    except ValueError:
        return False


def decrypt_block(prev: bytes, block: bytes) -> bytes:
    inter = bytearray(16)                   # D_k(block), found byte by byte
    for pos in range(15, -1, -1):
        pad = 16 - pos
        for guess in range(256):
            forged = bytearray(16)
            for j in range(pos + 1, 16):
                forged[j] = inter[j] ^ pad
            forged[pos] = guess
            if oracle(bytes(forged) + block):
                if pos == 15:               # rule out an accidental 0x02 0x02 ending
                    forged[14] ^= 0xFF
                    if not oracle(bytes(forged) + block):
                        continue
                inter[pos] = guess ^ pad
                break
    return bytes(i ^ p for i, p in zip(inter, prev))


def main() -> dict:
    banner("Lab 03: CBC padding oracle")
    secret = b"VIN=MAT123456789;key_slot=3;fw=2.4.1"
    data = server_encrypt(secret)
    print(f"Intercepted {len(data)} bytes (IV + {len(data)//16 - 1} blocks). Attacker has only the oracle.")
    bl = blocks(data)
    recovered = b"".join(decrypt_block(bl[i - 1], bl[i]) for i in range(1, len(bl)))
    recovered = recovered[:-recovered[-1]]
    print(f"Recovered: {recovered!r}  using {QUERIES} oracle queries")
    print("Fix: encrypt-then-MAC, or just use an AEAD (GCM / ChaCha20-Poly1305).")
    return {"recovered": recovered == secret, "queries": QUERIES}


if __name__ == "__main__":
    main()
