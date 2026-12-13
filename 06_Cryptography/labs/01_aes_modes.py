"""Lab 01 - AES block cipher modes: why ECB leaks patterns.

Encrypts a small "image" (rows of repeating pixels) with ECB, CBC, CTR and GCM
and counts how many ciphertext blocks repeat. Run:  python 01_aes_modes.py
"""
import os
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from lab_utils import banner, blocks

KEY = os.urandom(32)

# A 16x8 "image": each row is one 16-byte block, background vs logo pixels.
IMAGE = [
    "................",
    "......####......",
    "....########....",
    "...##########...",
    "...##########...",
    "....########....",
    "......####......",
    "................",
]
PLAINTEXT = "".join(IMAGE).encode()


def encrypt(mode_name: str) -> bytes:
    if mode_name == "ECB":
        enc = Cipher(algorithms.AES(KEY), modes.ECB()).encryptor()
    elif mode_name == "CBC":
        enc = Cipher(algorithms.AES(KEY), modes.CBC(os.urandom(16))).encryptor()
    elif mode_name == "CTR":
        enc = Cipher(algorithms.AES(KEY), modes.CTR(os.urandom(16))).encryptor()
    elif mode_name == "GCM":
        return AESGCM(KEY).encrypt(os.urandom(12), PLAINTEXT, None)[:-16]  # drop tag for the picture
    return enc.update(PLAINTEXT) + enc.finalize()


def picture(ct: bytes) -> list[str]:
    """Give every distinct ciphertext block a letter, so repeats are visible."""
    names: dict[bytes, str] = {}
    rows = []
    for blk in blocks(ct):
        names.setdefault(blk, "ABCDEFGHIJKLMNOP"[len(names) % 16])
        rows.append(names[blk] * 16)
    return rows


def main() -> dict:
    banner("Lab 01: AES modes - the ECB penguin, in text")
    print("Plaintext image:")
    print("\n".join("   " + r for r in IMAGE))
    result = {}
    for m in ["ECB", "CBC", "CTR", "GCM"]:
        ct = encrypt(m)
        distinct = len(set(blocks(ct)))
        result[m] = distinct
        print(f"\n{m}: {distinct} distinct blocks out of {len(blocks(ct))}")
        print("\n".join("   " + r for r in picture(ct)))
    print("\nECB maps equal plaintext blocks to equal ciphertext blocks, so the shape survives.")
    print("CBC/CTR/GCM use an IV or nonce, so every block looks random. Use GCM (or ChaCha20-Poly1305).")
    return result


if __name__ == "__main__":
    main()
