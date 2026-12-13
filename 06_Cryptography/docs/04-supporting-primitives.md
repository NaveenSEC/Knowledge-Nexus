# 🧩 Supporting Primitives: Hashes, MACs, KDFs

[🏠 Back to index](../README.md)  ·  **Status legend:** ✅ Recommended  ·  ⚠️ Legacy / use with care  ·  ❌ Broken / do not use

> 📈 **Flow diagrams** for every concept on this page, each with a *How it differs* hint: [Flow diagrams](08-flow-diagrams.md#d-hashes-macs-kdfs-rng)

---

Ciphers alone aren't enough; real systems also need these building blocks.

| Primitive | Purpose | Recommended | Avoid |
|---|---|---|---|
| **Hash function** | Fingerprint data (one-way, collision-resistant) | SHA-256, SHA-384, SHA-3, BLAKE2/BLAKE3 | MD5 ❌, SHA-1 ❌ |
| **MAC** | Prove integrity + authenticity with a shared key | HMAC-SHA256, Poly1305, GMAC | Home-made `hash(key‖msg)` |
| **KDF** | Derive keys from a shared secret | HKDF | Using a raw DH output as a key |
| **Password hashing** | Slow, memory-hard storage of passwords | Argon2id, scrypt, bcrypt | Plain SHA-256, MD5 |

## Hash functions

A hash maps any input to a fixed-size digest. It must be:

| Property | Meaning | Broken for |
|---|---|---|
| Pre-image resistance | Given `h`, you can't find `m` with `H(m) = h` | None of the SHA-2/SHA-3 family |
| Second pre-image resistance | Given `m₁`, you can't find another `m₂` with the same hash | None of the SHA-2/SHA-3 family |
| Collision resistance | You can't find any two messages with the same hash | **MD5** (seconds), **SHA-1** (SHAttered 2017, chosen-prefix 2020) |

| Family | Sizes | Structure | Notes |
|---|---|---|---|
| SHA-2 ✅ | 224/256/384/512 | Merkle–Damgård | Hardware-accelerated almost everywhere. **Length-extension attack** on `H(secret‖msg)` |
| SHA-3 / SHAKE ✅ | 224–512, XOF | Sponge (Keccak) | No length extension; used inside ML-KEM and ML-DSA |
| BLAKE2 / BLAKE3 ✅ | any | HAIFA / tree | Very fast in software |
| SHA-1 ❌, MD5 ❌ | 160 / 128 | Merkle–Damgård | Only for non-security checksums |

**Length extension in one line:** a SHA-256 digest *is* the internal state. Anyone who knows `SHA-256(secret‖msg)` and the length of the secret can compute `SHA-256(secret‖msg‖padding‖extra)` without the secret. [Lab 05](../labs/05_hash_hmac_kdf.py) forges such a tag. HMAC fixes this.

## MACs: integrity and authenticity with a shared key

| MAC | Built from | Tag size | Typical use |
|---|---|---|---|
| **HMAC-SHA256** ✅ | Hash | 32 B (can truncate to 16) | APIs, TLS 1.2 PRF, JWT HS256, firmware packages |
| **AES-CMAC** ✅ | Block cipher | 16 B (SecOC sends 24–64 bits) | **SHE** key update (M3/M5), **AUTOSAR SecOC**, NIST SP 800-38B |
| **GMAC / Poly1305** ✅ | GCM / ChaCha20 | 16 B | Inside AEAD modes; one-time key per message |
| KMAC ✅ | SHA-3 | any | Newer NIST designs |
| CBC-MAC ⚠️ | Block cipher | 16 B | Only safe for fixed-length messages; use CMAC |

Always compare tags in **constant time** (`hmac.compare_digest`, `CRYPTO_memcmp`); `memcmp` leaks how many leading bytes match.

## KDFs: turning one secret into keys

| KDF | Input | Use it for |
|---|---|---|
| **HKDF** (RFC 5869) ✅ | High-entropy secret (DH/ECDH output, master key) | TLS 1.3, Signal, session keys. Extract (salt) → expand (label) |
| **NIST SP 800-108** (CTR-HMAC/CMAC) ✅ | Key in an HSM | Automotive HSM and AUTOSAR key derivation |
| **SHE KDF** (Miyaguchi–Preneel AES) | 128-bit key + constant | SHE M1–M5 key update; see [SHE project](../../04_Hardware-Security-Module/SHE/) |
| **PBKDF2** ⚠️ | Password | Legacy and FIPS environments; needs a very high iteration count (≥ 600,000 for SHA-256) |
| **Argon2id / scrypt / bcrypt** ✅ | Password | Password storage; deliberately slow and memory-hard |

**Rule:** one secret, many keys, each with a different `info` label (`"enc"`, `"mac"`, `"secoc"`). Never use the same key for two purposes.

## Random number generation

| Source | Good for keys? |
|---|---|
| OS CSPRNG: `/dev/urandom`, `getrandom()`, `BCryptGenRandom`, Python `secrets` | ✅ |
| Hardware TRNG in an HSM / SHE / secure element (with health tests, SP 800-90B) | ✅ |
| `rand()`, `random`, `std::mt19937`, time-based seeds | ❌ predictable |

**Try it:** [lab 05](../labs/05_hash_hmac_kdf.py) (Python), and the [C](../C-Programs/) / [C++](../CPP-Programs/) projects (`hash`, `hmac`, `cmac`, `kdf`, `rng`).

---

⬅️ [🔀 Hybrid Post-Quantum Cryptography](03-post-quantum/hybrid.md)  ·  🏠 [Index](../README.md)  ·  [🌐 TLS 1.2 vs TLS 1.3](05-tls.md) ➡️
