# Elliptic Curve Cryptography (ECC)

[🏠 Back to index](../../README.md)  ·  **Status legend:** ✅ Recommended  ·  ⚠️ Legacy / use with care  ·  ❌ Broken / do not use

> 📈 **Flow diagrams** for every concept on this page, each with a *How it differs* hint: [Flow diagrams](../08-flow-diagrams.md#ecdh-x25519)

---

Same ideas as DH and DSA, but performed on points of an elliptic curve `y² = x³ + ax + b` over a finite field.

- **Point addition:** draw a line through two points; where it meets the curve again, reflect across the x-axis.
- **Scalar multiplication:** `Q = k × G` means adding the base point G to itself k times (done quickly with double-and-add).
- **Hard problem (ECDLP):** given `G` and `Q`, find `k`. The best attacks are much weaker relative to key size than for factoring, so **keys can be far smaller**.

| Security level | RSA / DH key | ECC key |
|---|---|---|
| 112-bit | 2048 | 224 |
| 128-bit | 3072 | 256 |
| 192-bit | 7680 | 384 |
| 256-bit | 15360 | 512 |

*(per NIST SP 800-57)*

**ECC variants:**

- **ECDH:** Diffie-Hellman on a curve. Each side computes `(own secret) × (other's public point)`. **X25519** (on Curve25519) is the modern favourite: fast, constant-time, hard to misuse.
- **ECDSA:** the elliptic-curve Digital Signature Algorithm. Each signature needs a random nonce `k`; **reusing or leaking `k` reveals the private key** (this is how the PlayStation 3 signing key was extracted in 2010).
- ➕ **EdDSA / Ed25519:** a modern signature scheme on Edwards curves with **deterministic nonces**, eliminating the ECDSA nonce failure. Fast, compact (64-byte signatures, 32-byte keys). Used by SSH, Signal, Tor, and many others.

## Curves you will meet

| Curve | Size | Where it's used | Notes |
|---|---|---|---|
| **P-256** (secp256r1) ✅ | 256-bit | TLS, automotive PKI, UDS 0x29 certificates, V2X (IEEE 1609.2), FIDO, many HSMs | NIST curve; the most common in hardware |
| **P-384** (secp384r1) ✅ | 384-bit | CNSA suite, Qualcomm secure boot v3, long-lived roots | Higher security level |
| **brainpoolP256r1** ✅ | 256-bit | European automotive and government PKI | Verifiably random parameters |
| **Curve25519 / X25519** ✅ | 255-bit | TLS 1.3, SSH, WireGuard, Signal | Fast, constant-time, hard to misuse |
| **Ed25519** ✅ | 255-bit | SSH keys, software signing, Tor | Deterministic signatures |
| secp256k1 | 256-bit | Bitcoin, Ethereum | Fine, but rarely used outside blockchains |

## ECDSA step by step

1. Hash the message: `z = SHA-256(m)`.
2. Pick a secret nonce `k` (random, or derived deterministically by RFC 6979).
3. `r = (k × G).x mod n`.
4. `s = k⁻¹ (z + r·d) mod n`. The signature is `(r, s)`: 64 bytes for P-256 as raw `r‖s`, about 70–72 bytes in DER.
5. Verify: `u₁ = z·s⁻¹`, `u₂ = r·s⁻¹`, and check `(u₁·G + u₂·Q).x == r`.

**Why a reused `k` is fatal:** two signatures with the same `k` share the same `r`. From `s₁ − s₂ = k⁻¹(z₁ − z₂)`, the attacker gets `k`, and then `d = (s₁·k − z₁)/r`. [Lab 08](../../labs/08_signatures.py) does exactly this. Even a few biased bits of `k` are enough for lattice attacks (Minerva, TPM-Fail).

## Common mistakes

| Mistake | Consequence | Fix |
|---|---|---|
| Reused or biased ECDSA nonce | Private key recovered | RFC 6979 or Ed25519; TRNG in an HSM |
| Not checking that a received point is on the curve | Invalid-curve attack leaks the private key | Validate public keys (the libraries do this) |
| Using the raw ECDH output as a key | Biased key, no context binding | Run it through HKDF with a label |
| Unauthenticated ECDH | Man in the middle ([lab 07](../../labs/07_key_exchange.py)) | Sign the exchange (certificates) |
| Timing leaks in scalar multiplication | Key recovered from timing or power | Constant-time code; hardware with side-channel protection |

**Try it:** [lab 07](../../labs/07_key_exchange.py) (ECDH, X25519, MITM), [lab 08](../../labs/08_signatures.py) (ECDSA, Ed25519, nonce reuse), and [`ecc.c`](../../C-Programs/src/ecc.c) / [`ecc.cpp`](../../CPP-Programs/src/ecc.cpp) for the Windows CNG versions.

---

⬅️ [Diffie-Hellman (DH, 1976)](diffie-hellman.md)  ·  🏠 [Index](../../README.md)  ·  [ElGamal and DSA](elgamal-and-dsa.md) ➡️
