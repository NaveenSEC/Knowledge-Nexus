# Cryptography labs (Python)

[← Cryptography](../README.md) · [C version](../C-Programs/) · [C++ version](../CPP-Programs/)

Ten short, runnable labs. Each one shows how an algorithm works, and most also show **how it breaks when it's misused**. Every attack runs only on data the lab creates itself.

| Lab | What you see | Theory page |
|---|---|---|
| [01_aes_modes.py](01_aes_modes.py) | The "ECB penguin" in text: ECB keeps the picture, CBC/CTR/GCM don't | [Modes](../docs/01-symmetric/modes-of-operation.md) |
| [02_aead_and_nonce_reuse.py](02_aead_and_nonce_reuse.py) | GCM rejects one flipped bit; reusing a nonce leaks the second message | [Modes](../docs/01-symmetric/modes-of-operation.md) |
| [03_cbc_padding_oracle.py](03_cbc_padding_oracle.py) | Decrypt CBC ciphertext with only a "padding OK?" oracle (~5,000 queries) | [Modes](../docs/01-symmetric/modes-of-operation.md) |
| [04_cmac_secoc.py](04_cmac_secoc.py) | AES-CMAC + freshness counter, SecOC-style: replay and tamper rejected | [Embedded & automotive](../docs/07-embedded-automotive.md) |
| [05_hash_hmac_kdf.py](05_hash_hmac_kdf.py) | Avalanche, **SHA-256 length-extension forgery**, HMAC, HKDF, scrypt cost | [Supporting primitives](../docs/04-supporting-primitives.md) |
| [06_rsa.py](06_rsa.py) | RSA from scratch, textbook-RSA malleability, then OAEP + PSS | [RSA](../docs/02-asymmetric/rsa.md) |
| [07_key_exchange.py](07_key_exchange.py) | DH, X25519, ECDH P-256, and a man-in-the-middle on unauthenticated DH | [DH](../docs/02-asymmetric/diffie-hellman.md), [ECC](../docs/02-asymmetric/ecc.md) |
| [08_signatures.py](08_signatures.py) | UDS 0x29-style ECDSA challenge, Ed25519, **ECDSA nonce reuse → private key recovered** | [ECC](../docs/02-asymmetric/ecc.md) |
| [09_post_quantum.py](09_post_quantum.py) | ML-KEM-768, ML-DSA-65, size comparison, hybrid X25519 + ML-KEM | [Post-quantum](../docs/03-post-quantum/overview.md) |
| [10_certificate_chain.py](10_certificate_chain.py) | Root → intermediate → leaf chain; device trusts only SHA-384(root), like a fused PK hash | [Embedded & automotive](../docs/07-embedded-automotive.md) |

## Run them (Windows, VS Code)

```powershell
cd D:\Workspace\Knowledge-Nexus\06_Cryptography\labs
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
python 01_aes_modes.py        # one lab
python run_all.py             # all labs
python -m pytest -q           # check: 10 passed
```

In VS Code, open a lab and press **F5** (or the ▶ button). Choose the `.venv` interpreter when asked.

## Notes

- `kyber-py` and `dilithium-py` (lab 09) are pure-Python reference implementations: great for learning, **not constant-time**, never for production. Production code uses liboqs, OpenSSL 3.5+, or the platform's own post-quantum APIs.
- Lab 03's oracle and lab 08's nonce-reuse ECDSA are written to be broken on purpose. The rest of the code uses the `cryptography` library in the recommended way.
