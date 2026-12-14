# 🔐 Cryptography Algorithms: A Visual Guide

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

> How the major symmetric, asymmetric and post-quantum algorithms work, how they differ, and why the strong ones are strong.

**Status legend:** ✅ Recommended  ·  ⚠️ Legacy / use with care  ·  ❌ Broken / do not use

---

## 📑 Contents

| # | Topic | What's inside |
|---|---|---|
| 1 | **Symmetric** | [Block ciphers](docs/01-symmetric/block-ciphers.md) (AES, DES, 3DES, Blowfish, Twofish, IDEA, Serpent, Camellia…) · [Modes of operation](docs/01-symmetric/modes-of-operation.md) (ECB, CBC, CTR, GCM, CCM, XTS…) · [Stream ciphers](docs/01-symmetric/stream-ciphers.md) (RC4, Salsa20, ChaCha20) |
| 2 | **Asymmetric** | [Overview](docs/02-asymmetric/overview.md) · [RSA](docs/02-asymmetric/rsa.md) · [Diffie-Hellman](docs/02-asymmetric/diffie-hellman.md) · [ECC: ECDH, ECDSA, Ed25519](docs/02-asymmetric/ecc.md) · [ElGamal & DSA](docs/02-asymmetric/elgamal-and-dsa.md) |
| 3 | **Post-quantum** | [Overview & LWE](docs/03-post-quantum/overview.md) · [Key encapsulation & ML-KEM](docs/03-post-quantum/ml-kem.md) · [PQ signatures: ML-DSA, SLH-DSA](docs/03-post-quantum/pq-signatures.md) · [Hybrid PQ](docs/03-post-quantum/hybrid.md) |
| 4 | **Supporting primitives** | [Hashes, MACs, KDFs, password hashing](docs/04-supporting-primitives.md) |
| 5 | **TLS** | [TLS 1.2 vs TLS 1.3 handshakes](docs/05-tls.md) |
| 6 | **Comparisons** | [Master comparison tables & what to use today](docs/06-comparisons.md) |
| 7 | **Embedded & automotive** | [Where each algorithm is used: secure boot, SHE, SecOC, UDS 0x29, V2X, OTA; side channels; key lifecycle](docs/07-embedded-automotive.md) |
| 8 | **Flow diagrams** | [Flow diagram + *How it differs* hint for every concept](docs/08-flow-diagrams.md): Feistel/AES, all modes incl. **GCM encrypt/decrypt**, CCM, GCM-SIV, XTS, ChaCha20-Poly1305, SHA-2/3, HMAC, CMAC, HKDF, Argon2, RNG chain, RSA-OAEP/PSS, DH/ECDH, ECDSA/EdDSA, ML-KEM/ML-DSA/SLH-DSA, cert chain, secure boot, SecOC, SHE M1–M5 |
| 9 | **Chinese SM algorithms** | [SM2, SM3, SM4 (+ SM9, ZUC)](docs/09-chinese-sm-algorithms.md): what each does, how they differ from each other and from ECDSA / SHA-256 / AES, SM2 signature math, TLS 1.3 SM suites, tested OpenSSL lab |

## 🛠️ Hands-on code

| Folder | Language | What it is | How to run |
|---|---|---|---|
| [`labs/`](labs/) | Python | 10 labs: AES modes, GCM nonce reuse, CBC padding oracle, CMAC/SecOC, length extension, RSA, ECDH + MITM, ECDSA nonce reuse, ML-KEM / ML-DSA, certificate chains | `pip install -r requirements.txt` then `python run_all.py` |
| [`C-Programs/`](C-Programs/) | C11 | Visual Studio solution, **one file per API category**: RNG, hash, HMAC, AES (ECB/CBC/GCM), CMAC, KDF, RSA, ECC. Windows CNG, no extra libraries | Open `CryptoC.sln` → Build → Ctrl+F5 |
| [`CPP-Programs/`](CPP-Programs/) | C++17 | Same categories with RAII wrappers and exceptions | Open `CryptoCpp.sln` → Build → Ctrl+F5 |

Every C/C++ check uses an official test vector (FIPS 180-4, FIPS-197, RFC 4231, RFC 4493, RFC 5869) or a must-fail case (tampered data rejected).

---

## 🗺️ The Big Picture

```mermaid
flowchart LR
    C["🔐 Cryptography"] --> S["Symmetric<br/>(one shared key)"]
    C --> A["Asymmetric<br/>(public + private key)"]
    C --> H["Hashes, MACs, KDFs<br/>(integrity & key derivation)"]

    S --> B["Block ciphers"]
    S --> ST["Stream ciphers"]
    B --> B1["AES ✅ · Twofish · Serpent · Camellia<br/>DES ❌ · 3DES ⚠️ · Blowfish ⚠️ · IDEA ⚠️"]
    B --> M["Modes: ECB ❌ · CBC ⚠️ · CTR · GCM ✅<br/>CCM · CFB · OFB · XTS"]
    ST --> ST1["ChaCha20 ✅ · Salsa20 · RC4 ❌"]

    A --> F["Factoring: RSA"]
    A --> D["Discrete log: DH · DSA · ElGamal"]
    A --> E["Elliptic curves: ECDH · ECDSA · X25519 · Ed25519"]
    A --> PQ["Post-quantum: ML-KEM · ML-DSA · SLH-DSA · FN-DSA · HQC"]

    H --> H1["SHA-2 · SHA-3 · BLAKE2/3<br/>HMAC · Poly1305 · HKDF · Argon2"]
```

| | Symmetric | Asymmetric |
|---|---|---|
| **Keys** | One shared secret key | Key pair: public + private |
| **Speed** | ⚡ Very fast (often hardware-accelerated) | 🐢 100–1000× slower |
| **Main problem solved** | Bulk data confidentiality | Key distribution, digital signatures |
| **Main weakness** | How do both sides get the key securely? | Too slow for bulk data |
| **Typical key size for ~128-bit security** | 128 bits | RSA 3072 bits / ECC 256 bits |
| **Examples** | AES, ChaCha20 | RSA, ECDH, Ed25519, ML-KEM |

> 💡 **In practice they are combined (hybrid encryption):** asymmetric crypto agrees on a key, symmetric crypto encrypts the data. That is exactly what TLS, SSH, Signal and PGP do.

---

## ✏️ Editing this guide

- Each topic lives in its own file under [`docs/`](docs/), so edit only the file you need. Quick personal notes: [README_QUICK.md](README_QUICK.md).
- Diagrams are written in [Mermaid](https://mermaid.js.org/). Paste a diagram block into [mermaid.live](https://mermaid.live) to edit it visually, then paste it back.
- On github.com, press <kbd>.</kbd> in the repo to open a VS Code editor in the browser. Locally, VS Code with the *Markdown Preview Mermaid Support* extension shows a live preview.
- Adding an algorithm? Add a section to the matching file (or a new file) and a link in the table above.

*Contributions and corrections welcome. Open an issue or pull request.*
