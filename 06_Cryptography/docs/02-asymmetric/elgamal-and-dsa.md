# ElGamal and DSA

[🏠 Back to index](../../README.md)  ·  **Status legend:** ✅ Recommended  ·  ⚠️ Legacy / use with care  ·  ❌ Broken / do not use

> 📈 **Flow diagrams** for every concept on this page, each with a *How it differs* hint: [Flow diagrams](../08-flow-diagrams.md#elgamal)

---

## ⚠️ ElGamal (1985)

Encryption based on the discrete log problem, essentially DH turned into encryption.

- Public key `h = gˣ`, private key `x`.
- **Encrypt** `m`: pick random `k`, output `(c₁, c₂) = (gᵏ, m · hᵏ)`.
- **Decrypt:** `m = c₂ / c₁ˣ`.

It is **randomized** (the same message encrypts differently each time) but ciphertexts are twice the size of the message. Used in older GnuPG keys; now mostly of academic and historical interest. Its signature form inspired DSA.

## ➕ Added: DSA (Digital Signature Algorithm) ⚠️

The US federal signature standard from 1991, based on discrete logs. Like ECDSA, it is fragile with respect to nonce reuse. **FIPS 186-5 (2023) no longer approves DSA for generating new signatures**; use ECDSA or EdDSA instead.

### How DSA works (and why it looks like ECDSA)

| | DSA | ECDSA |
|---|---|---|
| Group | Integers mod a large prime `p` (subgroup of order `q`) | Points on an elliptic curve (order `n`) |
| Public key | `y = gˣ mod p` | `Q = d × G` |
| Signature | `r = (gᵏ mod p) mod q`, `s = k⁻¹(H(m) + x·r) mod q` | `r = (k×G).x mod n`, `s = k⁻¹(H(m) + d·r) mod n` |
| Key size for 128-bit security | `p` = 3072 bits | 256 bits |
| Status | ⚠️ Verify old signatures only (FIPS 186-5) | ✅ Approved |

Both share the same weakness: **the nonce `k` must be secret, unique and unbiased**. A repeated `k` reveals the private key with simple algebra; see [ECC](ecc.md#ecdsa-step-by-step) and [lab 08](../../labs/08_signatures.py).

### Where you still see them

- **ElGamal:** old OpenPGP keys; homomorphic voting schemes (ElGamal is multiplicatively homomorphic).
- **DSA:** legacy SSH `ssh-dss` keys (disabled by default since OpenSSH 7.0) and old code-signing certificates.

---

⬅️ [Elliptic Curve Cryptography (ECC)](ecc.md)  ·  🏠 [Index](../../README.md)  ·  [⚛️ Post-Quantum Cryptography: Overview](../03-post-quantum/overview.md) ➡️
