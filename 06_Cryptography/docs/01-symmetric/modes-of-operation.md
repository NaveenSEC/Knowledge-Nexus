# 🔗 Modes of Operation

[🏠 Back to index](../../README.md)  ·  **Status legend:** ✅ Recommended  ·  ⚠️ Legacy / use with care  ·  ❌ Broken / do not use

> 📈 **Flow diagrams** for every concept on this page, each with a *How it differs* hint: [Flow diagrams](../08-flow-diagrams.md#b-modes-of-operation)

---

A block cipher alone only encrypts one block. A **mode** defines how to encrypt messages longer than a block and how blocks are chained.

## ❌ ECB (Electronic Codebook)

Each block is encrypted independently: `Cᵢ = E(K, Pᵢ)`.

```mermaid
flowchart LR
    P1["P1"] --> E1["E(K)"] --> C1["C1"]
    P2["P2"] --> E2["E(K)"] --> C2["C2"]
    P3["P3"] --> E3["E(K)"] --> C3["C3"]
```

**Problem:** identical plaintext blocks produce identical ciphertext blocks, so patterns leak. The famous "ECB penguin" image, encrypted in ECB, is still clearly recognizable. **Never use for real data.**

## ⚠️ CBC (Cipher Block Chaining)

Each plaintext block is XORed with the previous ciphertext block before encryption: `Cᵢ = E(K, Pᵢ ⊕ Cᵢ₋₁)`, with `C₀ = IV`.

```mermaid
flowchart LR
    IV["IV (random)"] --> X1(("⊕"))
    P1["P1"] --> X1 --> E1["E(K)"] --> C1["C1"]
    C1 --> X2(("⊕"))
    P2["P2"] --> X2 --> E2["E(K)"] --> C2["C2"]
    C2 --> X3(("⊕"))
    P3["P3"] --> X3 --> E3["E(K)"] --> C3["C3"]
```

- ✅ Hides patterns, if the IV is **random and unpredictable**.
- ❌ Encryption is sequential (cannot be parallelized); needs padding.
- ❌ No integrity, so it is vulnerable to **padding oracle attacks** (POODLE, Lucky13) unless combined carefully with a MAC. This is why TLS 1.3 removed it.

## CTR (Counter Mode)

Turns a block cipher into a stream cipher: encrypt a counter to produce a keystream, then XOR with plaintext. `Cᵢ = Pᵢ ⊕ E(K, Nonce ‖ i)`.

```mermaid
flowchart LR
    N1["Nonce‖1"] --> E1["E(K)"] --> X1(("⊕")) --> C1["C1"]
    P1["P1"] --> X1
    N2["Nonce‖2"] --> E2["E(K)"] --> X2(("⊕")) --> C2["C2"]
    P2["P2"] --> X2
```

- ✅ Fully parallel, random access, no padding.
- ❌ **Nonce reuse is catastrophic:** two messages under the same key and nonce give `C1 ⊕ C2 = P1 ⊕ P2`.
- ❌ No integrity on its own.

## ✅ GCM (Galois/Counter Mode), an AEAD mode

**GCM = CTR mode for encryption + GHASH for authentication.** It is an *AEAD* (Authenticated Encryption with Associated Data) mode: it provides confidentiality **and** integrity, and can also authenticate unencrypted headers (the "associated data").

**Encrypt** (96-bit nonce):

```mermaid
flowchart TB
    K["Key K"]:::secret
    IV["IV / nonce (96 bit)<br/>NEVER repeat per key"]
    K --> EH("E(K, 0¹²⁸)") --> H["Hash key H"]
    IV --> J0["J0 = IV ‖ 0…01"]
    J0 --> INC("inc32: J0+1, J0+2, …")
    INC --> ECTR("E(K, counter i)") --> KS["Keystream blocks"]
    P["Plaintext P1 … Pn"] --> XP(("⊕"))
    KS --> XP --> C["Ciphertext C1 … Cn"]:::out
    AAD["AAD: associated data<br/>(header, IDs: sent in clear)"] --> GH
    C --> GH("GHASH with H:<br/>AAD ‖ pad ‖ C ‖ pad ‖ len(AAD) ‖ len(C)<br/>multiply-and-add in GF(2¹²⁸)")
    H --> GH
    GH --> S["S"]
    J0 --> EJ0("E(K, J0)") --> XT(("⊕"))
    S --> XT --> T["Tag T (128 bit, may be truncated)"]:::out
    classDef secret fill:#f8d7da,stroke:#c00
    classDef out fill:#d4edda,stroke:#2a7
```

**Decrypt:** check the tag *before* releasing any plaintext.

```mermaid
flowchart TB
    RX["Received: IV, AAD, C, T"] --> GH("Recompute GHASH over AAD and C,<br/>then T' = E(K, J0) ⊕ S")
    GH --> CMP{"T' == T ?<br/>(constant-time compare)"}
    CMP -- "no" --> REJ["Reject: return error,<br/>release NO plaintext"]
    CMP -- "yes" --> DEC("CTR decrypt: P = C ⊕ E(K, J0+i)") --> OUT["Plaintext P"]
    style REJ fill:#f8d7da,stroke:#c00
    style OUT fill:#d4edda,stroke:#2a7
```

- ✅ Fast (parallel, hardware-accelerated with AES-NI + CLMUL), tamper-evident.
- ⚠️ Uses a 96-bit nonce that must **never** repeat per key; reuse breaks both confidentiality and authentication. AES-GCM-SIV is a nonce-misuse-resistant alternative.
- 💡 **How GCM differs** from CTR, CCM, ChaCha20-Poly1305 and GCM-SIV, plus flows for CCM, GCM-SIV, CFB, OFB and XTS: see [Flow diagrams → GCM](../08-flow-diagrams.md#gcm-encrypt).

## ➕ Added: other modes

| Mode | Type | Notes |
|---|---|---|
| **CCM** | AEAD | CTR + CBC-MAC. Common in IoT, Bluetooth LE, Wi-Fi WPA2; allowed in TLS 1.3 |
| **CFB** (Cipher Feedback) | Stream-like | Self-synchronizing; legacy |
| **OFB** (Output Feedback) | Stream-like | Keystream independent of plaintext; legacy |
| **XTS** | Disk encryption | Used by BitLocker, FileVault, LUKS; designed for sector-based storage, no integrity |
| **GCM-SIV** | AEAD | Nonce-misuse resistant: reusing a nonce only reveals whether messages were identical |

## Modes compared

| Mode | Confidentiality | Integrity | Parallel encrypt | Needs padding | Verdict |
|---|---|---|---|---|---|
| ECB | ❌ (leaks patterns) | ❌ | ✅ | ✅ | ❌ Never |
| CBC | ✅ | ❌ | ❌ | ✅ | ⚠️ Legacy |
| CTR | ✅ | ❌ | ✅ | ❌ | Needs a MAC |
| GCM | ✅ | ✅ | ✅ | ❌ | ✅ Default |
| CCM | ✅ | ✅ | ❌ | ❌ | ✅ Constrained devices |


**Try it:** [lab 01](../../labs/01_aes_modes.py) (ECB pattern leak), [lab 02](../../labs/02_aead_and_nonce_reuse.py) (GCM tamper detection, nonce reuse), [lab 03](../../labs/03_cbc_padding_oracle.py) (CBC padding oracle), and `symmetric.c` / `symmetric.cpp` in the [C](../../C-Programs/) and [C++](../../CPP-Programs/) projects.

---

⬅️ [🔑 Symmetric Cryptography: Block Ciphers](block-ciphers.md)  ·  🏠 [Index](../../README.md)  ·  [🌊 Stream Ciphers](stream-ciphers.md) ➡️
