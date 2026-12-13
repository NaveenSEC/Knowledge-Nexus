# 📈 Flow Diagrams for Every Concept

[🏠 Back to index](../README.md)  ·  [📊 Comparisons](06-comparisons.md)

> [!WARNING]
> **Heads-up: how this content was made.** These diagrams were drawn from **publicly available specifications** (NIST FIPS/SP, RFCs, the AUTOSAR SecOC and SHE public specifications) **with the help of Claude (Anthropic's AI assistant)**. They are simplified for learning: padding details, length encodings and error paths are shortened. For an implementation, follow the original standard.

Each section has **one flow diagram** and a green **💡 How it differs** box that says what makes it different from its closest neighbours. A summary table of all differences is at the [end of the page](#how-they-all-differ-one-table).

**How to read the diagrams:** `["box"]` = data, `("rounded")` = operation, `(("⊕"))` = XOR, `K` = secret key, `‖` = concatenation. Green = output you send or keep, red = must stay secret.

| Group | Concepts |
|---|---|
| [A. Block ciphers](#a-block-ciphers) | [Feistel (DES)](#feistel-network-des), [SPN (AES)](#spn-aes), [3DES](#3des-ede) |
| [B. Modes of operation](#b-modes-of-operation) | [ECB](#ecb), [CBC](#cbc), [CFB](#cfb), [OFB](#ofb), [CTR](#ctr), [**GCM encrypt**](#gcm-encrypt), [**GCM decrypt**](#gcm-decrypt), [CCM](#ccm), [GCM-SIV](#gcm-siv), [XTS](#xts) |
| [C. Stream ciphers](#c-stream-ciphers) | [RC4](#rc4), [ChaCha20](#chacha20), [ChaCha20-Poly1305](#chacha20-poly1305) |
| [D. Hashes, MACs, KDFs, RNG](#d-hashes-macs-kdfs-rng) | [SHA-2](#sha-2-merkle-damgard), [SHA-3](#sha-3-sponge), [HMAC](#hmac), [CMAC](#cmac), [HKDF](#hkdf), [Password hashing](#password-hashing-pbkdf2-and-argon2), [RNG chain](#random-number-generation-chain) |
| [E. Asymmetric](#e-asymmetric) | [RSA keys](#rsa-key-generation), [RSA-OAEP](#rsa-oaep-encryption), [RSA-PSS](#rsa-pss-signature), [DH](#diffie-hellman), [ECDH / X25519](#ecdh-x25519), [ECDSA](#ecdsa), [EdDSA](#eddsa-ed25519), [ElGamal](#elgamal), [DSA](#dsa) |
| [F. Post-quantum](#f-post-quantum) | [KEM](#kem-generic), [ML-KEM](#ml-kem), [ML-DSA](#ml-dsa), [SLH-DSA](#slh-dsa), [Hybrid](#hybrid-key-exchange) |
| [G. Protocols and automotive](#g-protocols-and-automotive) | [Certificate chain](#certificate-chain-validation), [Secure boot](#secure-boot-chain), [SecOC](#autosar-secoc), [SHE key update](#she-key-update-m1-m5), [TLS 1.3](#tls-13) |
| [H. Choosing](#h-which-one-should-i-use) | [Decision flow](#h-which-one-should-i-use) |

---

## A. Block ciphers

### Feistel network (DES)

Each round splits the block into halves `L` and `R`; only one half is changed per round. DES uses 16 rounds on a 64-bit block with a 56-bit key.

```mermaid
flowchart TB
    IN["64-bit block"] --> IP("Initial permutation") --> SPLIT("Split")
    SPLIT --> L0["L0 (32 bit)"]
    SPLIT --> R0["R0 (32 bit)"]
    K1["Round key K1<br/>(48 bit, from key schedule)"] --> F1
    R0 --> F1("F function:<br/>expand → ⊕ key → S-boxes → permute")
    F1 --> X1(("⊕"))
    L0 --> X1
    X1 --> R1["R1 = L0 ⊕ F(R0, K1)"]
    R0 --> L1["L1 = R0"]
    L1 --> MORE("… 16 rounds …")
    R1 --> MORE
    MORE --> FP("Final permutation") --> OUT["64-bit ciphertext"]
```

> [!TIP]
> **💡 How it differs:** in a **Feistel** cipher the round function `F` never has to be inverted: decryption is the *same* circuit with the round keys in reverse order. In an **SPN** (AES) every layer must be invertible and decryption uses inverse S-boxes. DES fails today because of its **56-bit key** and **64-bit block**, not because Feistel is weak (Twofish and Camellia are Feistel and strong).

### SPN (AES)

AES is a **substitution–permutation network** on a 4×4 byte state: 10 / 12 / 14 rounds for 128 / 192 / 256-bit keys.

```mermaid
flowchart TB
    P["Plaintext (16 bytes)<br/>→ 4×4 state"] --> ARK0("AddRoundKey (⊕ K0)")
    KEY["Key (128/192/256 bit)"] --> KS("Key expansion") --> RK["Round keys K0 … Kn"]
    RK -.-> ARK0
    ARK0 --> R1
    subgraph R1["Rounds 1 … n-1 (9 / 11 / 13)"]
        direction TB
        SB("SubBytes<br/>S-box per byte: non-linear") --> SR("ShiftRows<br/>rotate rows") --> MC("MixColumns<br/>mix 4 bytes per column") --> ARK("AddRoundKey (⊕ Ki)")
    end
    R1 --> LAST
    subgraph LAST["Final round"]
        direction TB
        SB2("SubBytes") --> SR2("ShiftRows") --> ARK2("AddRoundKey (⊕ Kn)<br/>no MixColumns")
    end
    RK -.-> R1
    RK -.-> LAST
    LAST --> C["Ciphertext (16 bytes)"]
```

> [!TIP]
> **💡 How it differs:** AES changes the **whole block every round** (Feistel changes half). SubBytes gives non-linearity, ShiftRows + MixColumns give diffusion: after **2 rounds every output byte depends on every input byte**. Hardware (AES-NI, Arm Crypto Extensions, HSMs) runs one round per instruction and avoids table-lookup timing leaks.

### 3DES (EDE)

```mermaid
flowchart LR
    P["P (64 bit)"] --> E1("DES Encrypt K1") --> D2("DES Decrypt K2") --> E3("DES Encrypt K3") --> C["C"]
```

> [!TIP]
> **💡 How it differs:** three DES calls to fix the short key, giving about **112-bit** strength. With K1 = K2 = K3 it falls back to single DES (backward compatibility). It still has a **64-bit block** (Sweet32 birthday attack after ~32 GB) and is 3× slower than DES. NIST disallowed it for encryption after 2023. Use AES.

---

## B. Modes of operation

### ECB

```mermaid
flowchart LR
    P1["P1"] --> E1("E(K)") --> C1["C1"]
    P2["P2"] --> E2("E(K)") --> C2["C2"]
    P3["P1 again"] --> E3("E(K)") --> C3["C1 again ⚠"]
    style C3 fill:#f8d7da,stroke:#c00
```

> [!TIP]
> **💡 How it differs:** the only mode with **no IV and no chaining**: same input block → same output block, so patterns leak. Every other mode adds an IV/nonce or a counter to break this.

### CBC

```mermaid
flowchart LR
    subgraph ENC["Encrypt (sequential)"]
        direction LR
        IV["IV (random, unpredictable)"] --> X1(("⊕"))
        P1["P1"] --> X1 --> E1("E(K)") --> C1["C1"]
        C1 --> X2(("⊕"))
        P2["P2"] --> X2 --> E2("E(K)") --> C2["C2"]
    end
    subgraph DEC["Decrypt (parallel)"]
        direction LR
        C1d["C1"] --> D1("D(K)") --> Y1(("⊕")) --> P1d["P1"]
        IVd["IV"] --> Y1
        C2d["C2"] --> D2("D(K)") --> Y2(("⊕")) --> P2d["P2"]
        C1d --> Y2
    end
```

> [!TIP]
> **💡 How it differs from ECB:** each block is mixed with the previous ciphertext, so equal blocks encrypt differently. **From CTR:** CBC needs padding, can't encrypt in parallel, and uses the block cipher's *decrypt* direction. A flipped bit in `C1` flips the same bit in `P2`, and padding errors on decrypt create the **padding oracle** ([lab 03](../labs/03_cbc_padding_oracle.py)).

### CFB

```mermaid
flowchart LR
    IV["IV"] --> E1("E(K)") --> X1(("⊕")) --> C1["C1"]
    P1["P1"] --> X1
    C1 --> E2("E(K)") --> X2(("⊕")) --> C2["C2"]
    P2["P2"] --> X2
```

> [!TIP]
> **💡 How it differs:** like CBC, but the cipher **encrypts the previous ciphertext** and the result is XORed with the plaintext, so it works as a self-synchronising stream cipher (no padding, only `E` is needed). **From OFB:** the feedback is the *ciphertext*, so the keystream depends on the data.

### OFB

```mermaid
flowchart LR
    IV["IV"] --> E1("E(K)") --> O1["O1"] --> X1(("⊕")) --> C1["C1"]
    P1["P1"] --> X1
    O1 --> E2("E(K)") --> O2["O2"] --> X2(("⊕")) --> C2["C2"]
    P2["P2"] --> X2
```

> [!TIP]
> **💡 How it differs:** the keystream `O1, O2, …` is fed back **before** XOR, so it is independent of the plaintext and can be precomputed. **From CTR:** OFB's keystream is sequential; CTR can jump to any block. Both are destroyed by IV/nonce reuse.

### CTR

```mermaid
flowchart LR
    N1["Nonce ‖ counter 1"] --> E1("E(K)") --> X1(("⊕")) --> C1["C1"]
    P1["P1"] --> X1
    N2["Nonce ‖ counter 2"] --> E2("E(K)") --> X2(("⊕")) --> C2["C2"]
    P2["P2"] --> X2
    N3["Nonce ‖ counter n"] --> E3("E(K)") --> X3(("⊕")) --> C3["Cn"]
    P3["Pn"] --> X3
```

> [!TIP]
> **💡 How it differs:** turns a block cipher into a **stream cipher**: every block is independent (parallel, random access, no padding). It has **no integrity**: flipping a ciphertext bit flips the same plaintext bit. GCM = CTR + GHASH tag; CCM = CTR + CBC-MAC tag.

### GCM encrypt

AES-GCM (NIST SP 800-38D) with the usual **96-bit nonce (IV)**.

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

Send `IV ‖ AAD ‖ C ‖ T`.

### GCM decrypt

```mermaid
flowchart TB
    RX["Received: IV, AAD, C, T"] --> GH("Recompute GHASH over AAD and C,<br/>then T' = E(K, J0) ⊕ S")
    GH --> CMP{"T' == T ?<br/>(constant-time compare)"}
    CMP -- "no" --> REJ["Reject: return error,<br/>release NO plaintext"]
    CMP -- "yes" --> DEC("CTR decrypt: P = C ⊕ E(K, J0+i)") --> OUT["Plaintext P"]
    style REJ fill:#f8d7da,stroke:#c00
    style OUT fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How GCM differs:**
> **From CTR:** same encryption, plus a **tag** that covers the ciphertext *and* the unencrypted AAD, so any change is detected.
> **From CCM:** GCM is one pass, fully parallel and hardware-accelerated (AES-NI + carry-less multiply); CCM needs two AES passes (CBC-MAC + CTR).
> **From ChaCha20-Poly1305:** same idea (CTR-like stream + polynomial MAC), but built on AES, so fastest where AES hardware exists.
> **From GCM-SIV:** GCM breaks badly on **nonce reuse**: it reveals `P1 ⊕ P2` *and* the hash key `H`, letting an attacker forge tags. GCM-SIV only reveals whether two messages were equal.
> See it happen: [lab 02](../labs/02_aead_and_nonce_reuse.py).

### CCM

```mermaid
flowchart TB
    N["Nonce"] --> B0["B0 = flags ‖ nonce ‖ length"]
    B0 --> MAC("CBC-MAC with K over<br/>B0 ‖ AAD ‖ P")
    AAD["AAD"] --> MAC
    P["Plaintext P"] --> MAC
    MAC --> T["T"]
    N --> CTR("CTR with K:<br/>A0, A1, A2 … from nonce")
    CTR -- "A1 … An" --> XP(("⊕"))
    P --> XP --> C["Ciphertext C"]
    CTR -- "E(K, A0)" --> XT(("⊕"))
    T --> XT --> U["Encrypted tag U"]
    style C fill:#d4edda,stroke:#2a7
    style U fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs from GCM:** **MAC-then-encrypt** with two AES passes, using only the AES *encrypt* block (no GF(2¹²⁸) multiplier), so it fits small hardware: **Bluetooth LE, Zigbee, Wi-Fi WPA2, IEEE 802.15.4**. Slower and not parallel for the MAC; must know the message length in advance.

### GCM-SIV

```mermaid
flowchart TB
    MK["Master key"] --> KD("Derive per-nonce keys<br/>from master key + nonce")
    N["Nonce"] --> KD
    KD --> KA["Auth key"]
    KD --> KE["Encryption key"]
    AAD["AAD"] --> PV("POLYVAL over AAD ‖ P ‖ lengths")
    P["Plaintext P"] --> PV
    KA --> PV
    PV --> XN(("⊕ nonce")) --> ET("E(KE, …) with top bit cleared") --> T["Tag T (synthetic IV)"]
    T --> CTR("CTR with KE, initial counter = T") --> XP(("⊕"))
    KE --> ET
    P --> XP --> C["Ciphertext C"]
    style T fill:#d4edda,stroke:#2a7
    style C fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs from GCM:** the tag is computed **first from the plaintext** and then used as the IV ("synthetic IV"), so reusing a nonce only shows that two messages were identical; it doesn't leak keys or keystream. The price: **two passes** (can't stream the output before reading all input).

### XTS

```mermaid
flowchart LR
    SEC["Sector number i"] --> ET("E(K2, i)") --> TW("× αʲ for block j<br/>in GF(2¹²⁸)") --> T["Tweak T"]
    P["Plaintext block j"] --> X1(("⊕"))
    T --> X1 --> E("E(K1)") --> X2(("⊕"))
    T --> X2 --> C["Ciphertext block j"]
```

> [!TIP]
> **💡 How it differs:** made for **disk sectors**: ciphertext is exactly the same size as plaintext (no IV or tag stored), and each block is "tweaked" by its position so moving data between sectors is detected as garbage. **No integrity:** an attacker can roll a sector back to an old value. Used by BitLocker, FileVault, LUKS and many automotive eMMC/UFS controllers.

---

## C. Stream ciphers

### RC4

```mermaid
flowchart LR
    K["Key (5–256 bytes)"] --> KSA("KSA: shuffle S[0..255]<br/>using the key")
    KSA --> S["Permutation S"]
    S --> PRGA("PRGA: i++, j += S[i],<br/>swap S[i], S[j],<br/>out = S[S[i] + S[j]]")
    PRGA --> KS["Keystream byte"] --> X(("⊕"))
    P["Plaintext byte"] --> X --> C["Ciphertext byte"]
```

> [!TIP]
> **💡 How it differs:** a byte-oriented shuffle with **no nonce input**: protocols glued the IV to the key (WEP), and the first keystream bytes are biased, which leaked the key. ChaCha20 takes a separate nonce and counter and has no known biases. ❌ Don't use.

### ChaCha20

```mermaid
flowchart TB
    subgraph ST["Initial state: 16 words of 32 bit"]
        direction LR
        C4["4 constants<br/>'expand 32-byte k'"]
        K8["8 key words<br/>(256-bit key)"]
        CT["1 block counter"]
        N3["3 nonce words<br/>(96-bit nonce)"]
    end
    ST --> R("20 rounds = 10 × (column round + diagonal round)<br/>quarter-round: a+=b; d^=a; d<<<=16;<br/>c+=d; b^=c; b<<<=12; a+=b; d^=a; d<<<=8; c+=d; b^=c; b<<<=7")
    R --> ADD("Add the initial state (word-wise +)")
    ST --> ADD
    ADD --> KS["64-byte keystream block"] --> X(("⊕"))
    P["64 bytes of plaintext"] --> X --> C["Ciphertext"]
    CT -. "counter + 1 for the next block" .-> CT
```

> [!TIP]
> **💡 How it differs from AES-CTR:** only **Add, Rotate, XOR (ARX)** on 32-bit words: no S-box tables, so it is **constant-time in plain software** and fast on CPUs without AES hardware (many MCUs, older phones). Same usage rules as CTR: unique nonce per key, no integrity alone.

### ChaCha20-Poly1305

```mermaid
flowchart TB
    K["Key K"] --> B0("ChaCha20 block, counter = 0") --> PK["One-time Poly1305 key<br/>(first 32 bytes)"]
    N["Nonce"] --> B0
    K --> ENC("ChaCha20, counter = 1, 2, …") --> XP(("⊕"))
    N --> ENC
    P["Plaintext"] --> XP --> C["Ciphertext"]
    AAD["AAD"] --> POLY("Poly1305 over<br/>AAD ‖ pad ‖ C ‖ pad ‖ len(AAD) ‖ len(C)")
    C --> POLY
    PK --> POLY --> T["Tag (16 bytes)"]
    style C fill:#d4edda,stroke:#2a7
    style T fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs from AES-GCM:** same AEAD shape (encrypt + polynomial MAC over AAD and ciphertext), but the MAC key is a **fresh one-time key per message** taken from keystream block 0, and everything is ARX. Choose it when there is no AES hardware; choose GCM when there is. XChaCha20-Poly1305 extends the nonce to 192 bits so random nonces are safe.

---

## D. Hashes, MACs, KDFs, RNG

### SHA-2 (Merkle-Damgard)

```mermaid
flowchart LR
    M["Message"] --> PAD("Pad: 1, zeros, 64/128-bit length") --> BL["Blocks M1 … Mn<br/>(512 bit for SHA-256)"]
    IV["Fixed IV H0"] --> F1("Compression f<br/>64 rounds")
    BL -- "M1" --> F1 --> H1["H1"] --> F2("f") --> H2["…"] --> FN("f") --> D["Digest = Hn"]
    BL -- "M2" --> F2
    BL -- "Mn" --> FN
```

> [!TIP]
> **💡 How it differs from SHA-3:** the **digest is the full internal state**, so anyone can continue hashing from it: the **length-extension attack** on `SHA-256(secret ‖ msg)` ([lab 05](../labs/05_hash_hmac_kdf.py)). HMAC fixes this. SHA-384 and SHA-512/256 truncate the state and resist it.

### SHA-3 (sponge)

```mermaid
flowchart LR
    M["Message blocks"] --> ABS
    subgraph ABS["Absorb"]
        direction LR
        S0["State 1600 bit<br/>= rate r ‖ capacity c"] --> XR(("⊕ block<br/>into rate")) --> KF("Keccak-f[1600]<br/>24 rounds") --> XR
    end
    ABS --> SQ
    subgraph SQ["Squeeze"]
        direction LR
        OUT("Output r bits") --> KF2("Keccak-f") --> OUT
    end
    SQ --> D["Digest / any length (SHAKE)"]
```

> [!TIP]
> **💡 How it differs from SHA-2:** the **capacity `c` is never output**, so there is no length extension and `KMAC = SHA-3(key ‖ msg)` is safe. SHAKE128/256 are **XOFs** (any output length), used inside ML-KEM and ML-DSA. Different design family, so a break of SHA-2 wouldn't carry over.

### HMAC

```mermaid
flowchart LR
    K["Key K (padded to block size)"] --> KI(("⊕ ipad 0x36")) --> IN["K ⊕ ipad"]
    K --> KO(("⊕ opad 0x5c")) --> OUTK["K ⊕ opad"]
    IN --> H1("H( K⊕ipad ‖ message )")
    M["Message"] --> H1 --> I["Inner hash"]
    OUTK --> H2("H( K⊕opad ‖ inner hash )")
    I --> H2 --> T["HMAC tag"]
    style T fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs:** HMAC is built from a **hash**; the second (outer) hash blocks length extension. **CMAC** does the same job with a **block cipher** (AES), which is why HSM/SHE/SecOC use CMAC: the chip already has AES. **GMAC/Poly1305** are one-time polynomial MACs used inside AEAD modes, not stand-alone with a long-term key.

### CMAC

```mermaid
flowchart TB
    K["Key K"] --> L("L = E(K, 0¹²⁸)") --> SK("Shift left 1 bit (⊕ Rb if MSB was 1)") --> K1["Subkey K1"]
    K1 --> SK2("Shift again") --> K2["Subkey K2"]
    M["Message M1 … Mn"] --> LASTQ{"Last block<br/>complete?"}
    LASTQ -- "yes" --> L1("Mn ⊕ K1")
    LASTQ -- "no" --> L2("pad 10…0, then ⊕ K2")
    M --> CBC("CBC with K, IV = 0<br/>over M1 … Mn-1")
    CBC --> XL(("⊕"))
    L1 --> XL
    L2 --> XL
    XL --> EF("E(K)") --> T["Tag (128 bit)<br/>SecOC sends a truncated part"]
    style T fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs from CBC-MAC:** plain CBC-MAC is forgeable for variable-length messages; CMAC fixes that by XORing **subkey K1 or K2** into the last block. **From HMAC:** one AES call per 16 bytes, small hardware, the MAC used by **SHE (M3/M5)** and **AUTOSAR SecOC**.

### HKDF

```mermaid
flowchart LR
    IKM["Input key material<br/>(ECDH secret, master key)"] --> EX("Extract:<br/>PRK = HMAC(salt, IKM)")
    SALT["Salt (optional, random)"] --> EX
    EX --> PRK["PRK (uniform key)"]
    PRK --> T1("T1 = HMAC(PRK, info ‖ 0x01)")
    INFO["info label, e.g. 'enc', 'mac'"] --> T1
    T1 --> T2("T2 = HMAC(PRK, T1 ‖ info ‖ 0x02)")
    T1 --> OKM["Output keys = T1 ‖ T2 ‖ …"]
    T2 --> OKM
```

> [!TIP]
> **💡 How it differs:** HKDF is for **high-entropy** input (DH/ECDH output, master keys): two cheap steps, *extract* then *expand* with a label per key. **Password hashing** (below) is for **low-entropy** input and must be slow. **SP 800-108 KDFs** (counter mode with CMAC/HMAC) are the HSM/AUTOSAR equivalent of HKDF's expand step.

### Password hashing (PBKDF2 and Argon2)

```mermaid
flowchart TB
    PW["Password"] --> U1("U1 = HMAC(password, salt ‖ i)")
    SALT["Random salt (stored)"] --> U1
    U1 --> U2("U2 = HMAC(password, U1)") --> UC("… repeat c times (≥ 600 000)") --> XOR("T = U1 ⊕ U2 ⊕ … ⊕ Uc") --> DK["PBKDF2 key / stored hash"]
    PW --> A2("Argon2id: fill m MiB of memory blocks,<br/>t passes of data-dependent mixing")
    SALT --> A2 --> AH["Argon2id hash"]
    style AH fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs:** both are **deliberately slow**. PBKDF2 is only CPU-hard, so GPUs/ASICs crack it cheaply; **Argon2id** is also **memory-hard**, which makes parallel cracking expensive. Never use a fast hash (SHA-256, HKDF) for passwords.

### Random number generation chain

```mermaid
flowchart LR
    NS["Noise source<br/>(ring oscillators, jitter)"] --> RAW["Raw bits"] --> HT("Health tests<br/>repetition count,<br/>adaptive proportion<br/>(SP 800-90B)")
    HT -- "fail" --> ALARM["Stop output, raise error"]
    HT -- "pass" --> COND("Conditioning<br/>(hash / CBC-MAC)") --> SEED["Full-entropy seed"]
    SEED --> DRBG("DRBG: CTR_DRBG / HMAC_DRBG<br/>(SP 800-90A), reseed regularly") --> OUT["Random bytes for keys,<br/>nonces, IVs, challenges"]
    style ALARM fill:#f8d7da,stroke:#c00
    style OUT fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs:** a **TRNG** (left half) produces real entropy but slowly and must be health-tested; a **DRBG** (right half) is fast and deterministic, safe only when seeded from the TRNG. SP 800-90C defines how to connect them. `rand()` / Mersenne Twister have neither, so outputs are predictable.

---

## E. Asymmetric

The basic "encrypt with public, sign with private" picture is on the [asymmetric overview](02-asymmetric/overview.md).

### RSA key generation

```mermaid
flowchart LR
    RNG["Random"] --> PQ("Pick two large primes p, q<br/>(1536 bit each for RSA-3072)")
    PQ --> N("n = p × q")
    PQ --> LAM("λ(n) = lcm(p−1, q−1)")
    E["e = 65537"] --> D("d = e⁻¹ mod λ(n)")
    LAM --> D
    N --> PUB["Public key (n, e)"]
    E --> PUB
    D --> PRIV["Private key d<br/>(+ p, q for CRT speed-up)"]
    style PRIV fill:#f8d7da,stroke:#c00
    style PUB fill:#d4edda,stroke:#2a7
```

### RSA-OAEP encryption

```mermaid
flowchart TB
    M["Message M (short, e.g. an AES key)"] --> DB("DB = Hash(label) ‖ 00…00 ‖ 01 ‖ M")
    SEED["Random seed"] --> MGF1("maskedDB = DB ⊕ MGF(seed)")
    DB --> MGF1
    MGF1 --> MGF2("maskedSeed = seed ⊕ MGF(maskedDB)")
    SEED --> MGF2
    MGF2 --> EM("EM = 00 ‖ maskedSeed ‖ maskedDB")
    MGF1 --> EM
    EM --> ENC("c = EM^e mod n") --> C["Ciphertext"]
    C --> DEC("Receiver: EM = c^d mod n,<br/>unmask, check format in constant time") --> M2["M, or one generic error"]
```

> [!TIP]
> **💡 How it differs:** OAEP adds **randomness and redundancy** so textbook RSA's malleability (`c × 2^e` decrypts to `2M`) and Bleichenbacher padding oracles of PKCS#1 v1.5 don't work. Unlike a **KEM** (ML-KEM, ECDH), the sender chooses the message, so a padding scheme is needed at all.

### RSA-PSS signature

```mermaid
flowchart TB
    M["Message"] --> MH("mHash = Hash(M)")
    SALT["Random salt"] --> MP("M' = 0x00×8 ‖ mHash ‖ salt") 
    MH --> MP --> H("H = Hash(M')")
    SALT --> DB("DB = 00…00 ‖ 01 ‖ salt")
    H --> MASK("maskedDB = DB ⊕ MGF(H)")
    DB --> MASK
    MASK --> EM("EM = maskedDB ‖ H ‖ 0xbc")
    H --> EM
    EM --> SIG("s = EM^d mod n") --> S["Signature s"]
    S --> V("Verifier: EM = s^e mod n,<br/>recover salt, recompute H, compare") --> OK["valid / invalid"]
```

> [!TIP]
> **💡 How it differs:** the **private** exponent signs, the **public** one verifies (the reverse of encryption). PSS is randomized with a provable security proof; PKCS#1 v1.5 signatures are deterministic and still common in certificates, but new designs should use PSS, ECDSA/EdDSA or ML-DSA.

### Diffie-Hellman

```mermaid
sequenceDiagram
    participant A as Alice
    participant B as Bob
    Note over A,B: Public: prime p, generator g (e.g. RFC 7919 ffdhe3072)
    A->>A: secret a, A = g^a mod p
    B->>B: secret b, B = g^b mod p
    A->>B: A
    B->>A: B
    A->>A: s = B^a mod p
    B->>B: s = A^b mod p
    Note over A,B: Same s, then KDF (HKDF) → session keys.<br/>Authenticate A and B (signatures/certs) or a MITM can sit in the middle
```

### ECDH (X25519)

```mermaid
sequenceDiagram
    participant A as Alice
    participant B as Bob
    Note over A,B: Public: curve and base point G (Curve25519 / P-256)
    A->>A: random scalar a, A = a·G (32 bytes)
    B->>B: random scalar b, B = b·G
    A->>B: A
    B->>A: B
    A->>A: S = a·B
    B->>B: S = b·A
    Note over A,B: shared = HKDF(S, transcript) → AES-GCM keys.<br/>Fresh a, b per session = forward secrecy (ECDHE)
```

> [!TIP]
> **💡 How DH and ECDH differ:** same idea, different group. Finite-field DH needs ~3072-bit numbers for 128-bit security; ECDH needs **256-bit** points, so keys and maths are ~10× smaller, which matters on ECUs and HSMs. **From RSA key transport:** neither side picks the key, and ephemeral keys give **forward secrecy**. **From ML-KEM:** both are broken by Shor's algorithm; use hybrid X25519 + ML-KEM.

### ECDSA

```mermaid
flowchart TB
    subgraph SIGN["Sign with private key d"]
        direction TB
        M["Message"] --> E("e = Hash(M)")
        K("k = random or RFC 6979 deterministic<br/>⚠ unique and secret") --> R("R = k·G,  r = R.x mod n")
        E --> S("s = k⁻¹ (e + r·d) mod n")
        R --> S
        S --> SIG["Signature (r, s)"]
    end
    subgraph VERIFY["Verify with public key Q = d·G"]
        direction TB
        W("w = s⁻¹ mod n,  u1 = e·w,  u2 = r·w") --> X("X = u1·G + u2·Q") --> CHK{"X.x mod n == r ?"}
    end
    SIG --> W
```

> [!TIP]
> **💡 How it differs:** the per-signature **nonce `k`** is the weak point: reuse or bias leaks the private key (PlayStation 3, many wallets). RFC 6979 derives `k` from the key and message. **EdDSA** builds this in, **DSA** is the same algorithm in a prime-field group, and **RSA-PSS** has no secret nonce at all.

### EdDSA (Ed25519)

```mermaid
flowchart TB
    SK["Secret seed"] --> HS("Hash(seed) → scalar a, prefix")
    HS --> A["Public key A = a·B"]
    M["Message"] --> RN("r = Hash(prefix ‖ M)  (deterministic nonce)")
    HS --> RN
    RN --> R("R = r·B")
    R --> K("k = Hash(R ‖ A ‖ M)")
    A --> K
    M --> K
    K --> S("S = r + k·a mod L")
    R --> SIG["Signature (R, S), 64 bytes"]
    S --> SIG
    SIG --> V{"Verify: S·B == R + k·A ?"}
```

> [!TIP]
> **💡 How it differs from ECDSA:** **deterministic** nonce (no RNG at signing time), no modular inversion, complete twisted-Edwards formulas that are easy to make constant-time, and fixed 64-byte signatures. Preferred for new designs; P-256 ECDSA remains common where FIPS or existing PKI requires it.

### ElGamal

```mermaid
flowchart LR
    M["Message m (group element)"] --> C2("c2 = m · y^k mod p")
    K["Random k (new each time)"] --> C1("c1 = g^k mod p")
    K --> C2
    Y["Receiver public key y = g^x"] --> C2
    C1 --> CT["Ciphertext (c1, c2): 2× size"]
    C2 --> CT
    CT --> D("Receiver: m = c2 · (c1^x)⁻¹ mod p") --> M2["m"]
```

> [!TIP]
> **💡 How it differs:** it is "Diffie-Hellman used for encryption": `y^k` is a one-time DH secret that masks the message. Randomized (like OAEP) but ciphertext is **twice as long** and it is malleable. Today the same idea appears as **ECIES** (ECDH + KDF + AEAD).

### DSA

```mermaid
flowchart LR
    M["Message"] --> H("e = Hash(M)")
    K["Random k"] --> R("r = (g^k mod p) mod q")
    H --> S("s = k⁻¹ (e + x·r) mod q")
    R --> S
    X["Private x"] --> S
    S --> SIG["(r, s)"]
    R --> SIG
```

> [!TIP]
> **💡 How it differs from ECDSA:** identical structure, but in a **prime-field** subgroup (large `p`, `q`) instead of an elliptic curve, so keys are much bigger. FIPS 186-5 no longer allows **new** DSA signatures; verifying old ones is still allowed.

---

## F. Post-quantum

### KEM (generic)

```mermaid
sequenceDiagram
    participant R as Receiver
    participant S as Sender
    R->>R: KeyGen() → (pk, sk)
    R->>S: pk
    S->>S: Encaps(pk) → (ct, K)  (K chosen by the algorithm)
    S->>R: ct
    R->>R: Decaps(sk, ct) → K
    Note over R,S: Both hold K → KDF → AEAD keys
```

> [!TIP]
> **💡 How it differs:** a KEM **only transports a random key**; the sender can't choose a message. Compared with **RSA encryption** there is no padding to get wrong; compared with **(EC)DH** it is one-directional (pk → ct) rather than symmetric exchange.

### ML-KEM

```mermaid
flowchart TB
    subgraph KG["KeyGen"]
        direction TB
        RHO["Seed ρ"] --> A("Matrix A = expand(ρ) with SHAKE")
        SM("Small secret s, error e") --> T("t = A·s + e")
        A --> T
        T --> EK["ek = (t, ρ)  public"]
        SM --> DK["dk = s (+ ek, H(ek), z)  secret"]
    end
    subgraph EN["Encaps(ek)"]
        direction TB
        MSG["Random m (32 bytes)"] --> G("(K, r) = G(m ‖ H(ek))")
        G --> PKE("ct = Enc(ek, m; r):<br/>u = Aᵀ·r' + e1,  v = tᵀ·r' + e2 + encode(m)")
        G --> KOUT["Shared key K"]
    end
    subgraph DE["Decaps(dk, ct)"]
        direction TB
        DM("m' = Decode(v − sᵀ·u)") --> RE("(K', r') = G(m' ‖ H(ek));<br/>ct' = Enc(ek, m'; r')")
        RE --> EQ{"ct' == ct ?"}
        EQ -- "yes" --> KK["K'"]
        EQ -- "no" --> KR["K̄ = J(z ‖ ct)<br/>implicit rejection"]
    end
    EK --> EN
    PKE --> DE
    DK --> DE
```

> [!TIP]
> **💡 How it differs:** security comes from **Module-LWE** (noisy linear equations), not factoring or discrete logs, so Shor's algorithm doesn't apply. The **re-encrypt and compare** step (FO transform) means a tampered ciphertext returns a random-looking key instead of an error, so there is **no oracle** like RSA's padding errors. Keys/ciphertexts are ~1 KB (vs 32 B for X25519). Details: [ML-KEM page](03-post-quantum/ml-kem.md).

### ML-DSA

```mermaid
flowchart TB
    KG("KeyGen: A from seed, small s1, s2;<br/>t = A·s1 + s2 → public (ρ, t1)")
    M["Message"] --> MU("μ = H(tr ‖ M)")
    MU --> Y("Sample mask y")
    KG --> Y
    Y --> W("w = A·y,  w1 = HighBits(w)")
    W --> CH("c̃ = H(μ ‖ w1),  c = sparse ±1 polynomial")
    CH --> Z("z = y + c·s1")
    Z --> CHK{"z and low bits small enough?<br/>(would z leak s1?)"}
    CHK -- "no: abort and retry" --> Y
    CHK -- "yes" --> SIG["Signature (c̃, z, hint h) ≈ 3.3 KB"]
    SIG --> V("Verify: w1' = UseHint(h, A·z − c·t1·2^d);<br/>check c̃ == H(μ ‖ w1') and z small")
```

> [!TIP]
> **💡 How it differs from ECDSA/EdDSA:** "Fiat–Shamir **with aborts**": signing is a loop that **restarts** when the result could leak the secret, so signing time varies. Lattice-based (quantum-safe), ~1.3–2.6 KB public keys and 2.4–4.6 KB signatures, but verification is very fast, which suits secure boot.

### SLH-DSA

```mermaid
flowchart TB
    M["Message"] --> RND("Randomizer R; digest = H_msg(R, PK, M)")
    RND --> IDX("Split digest → FORS indices + tree/leaf index")
    IDX --> FORS("FORS few-time signature<br/>signs the digest")
    FORS --> FPK["FORS public key"]
    FPK --> L0("Layer 0 XMSS tree:<br/>WOTS+ one-time signature + auth path")
    L0 --> L1("Layer 1 … d−1 XMSS trees<br/>(each signs the root below)")
    L1 --> ROOT["Top root = public key"]
    FORS --> SIG["Signature = R ‖ FORS sig ‖ all layer sigs<br/>(7.8 – 50 KB)"]
    L0 --> SIG
    L1 --> SIG
```

> [!TIP]
> **💡 How it differs from ML-DSA:** built **only from hash functions** (most conservative assumption), **stateless** (unlike LMS/XMSS, which need a counter that must never repeat), tiny 32–64-byte public keys but **large, slow signatures**. Good for rarely-signed, long-lived roots of trust (firmware root keys).

### Hybrid key exchange

```mermaid
flowchart LR
    X("X25519 ECDH") --> S1["ss1 (classical)"]
    KEM("ML-KEM-768 encaps/decaps") --> S2["ss2 (post-quantum)"]
    S1 --> CAT("ss2 ‖ ss1  (X25519MLKEM768 order)")
    S2 --> CAT
    CAT --> KDF("TLS 1.3 key schedule (HKDF)<br/>bound to the handshake transcript") --> KEYS["Traffic keys"]
    style KEYS fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs:** stays secure if **either** X25519 or ML-KEM holds: protects against "harvest now, decrypt later" without betting everything on the newer algorithm. Costs ~1.2 KB extra per handshake. More: [hybrid page](03-post-quantum/hybrid.md).

---

## G. Protocols and automotive

### Certificate chain validation

```mermaid
flowchart TB
    LEAF["Server / ECU certificate<br/>(subject key, signed by intermediate)"] --> V1("Verify signature with<br/>intermediate CA public key")
    INT["Intermediate CA certificate"] --> V1
    INT --> V2("Verify signature with root public key")
    ROOT["Root CA = trust anchor<br/>(stored in OS / HSM / OTP)"] --> V2
    V1 --> CHECKS("For every cert: validity dates, name / SAN,<br/>key usage, basicConstraints, path length,<br/>revocation (CRL / OCSP)")
    V2 --> CHECKS
    CHECKS --> OK{"All pass?"}
    OK -- "yes" --> TRUST["Trust the leaf public key"]
    OK -- "no" --> REJ["Reject connection / update"]
    style REJ fill:#f8d7da,stroke:#c00
    style TRUST fill:#d4edda,stroke:#2a7
```

> [!TIP]
> **💡 How it differs from a raw signature check:** a signature proves *a key* signed something; the chain proves **whose** key it is, up to a root you already trust. Lab: [lab 10](../labs/10_certificate_chain.py).

### Secure boot chain

```mermaid
flowchart LR
    ROM["Boot ROM (immutable)<br/>+ hash of OEM public key in OTP/fuses"] --> V1("Verify signature + version<br/>of first bootloader")
    V1 -- "ok" --> BL["Bootloader"] --> V2("Verify kernel / IFS / app image")
    V2 -- "ok" --> OS["OS / application"]
    V1 -- "fail" --> REC["Recovery / stay in ROM loader"]
    V2 -- "fail" --> REC
    CNT["Anti-rollback counter (OTP / RPMB)"] -.-> V1
    CNT -.-> V2
    style REC fill:#f8d7da,stroke:#c00
```

> [!TIP]
> **💡 How it differs from measured boot:** **secure boot** *stops* on a bad signature; **measured boot** (TPM PCRs) records hashes of what ran and lets a remote verifier decide later. Many systems do both. Details: [Secure Boot pages](../../03_Security-Architecture/).

### AUTOSAR SecOC

```mermaid
flowchart TB
    subgraph TX["Sender ECU"]
        direction TB
        D["Authentic I-PDU (payload)"] --> MI("Data to authenticate =<br/>Data ID ‖ payload ‖ full freshness value")
        FV["Freshness value<br/>(counter / time)"] --> MI
        MI --> CM("AES-128-CMAC with shared key") --> TR("Truncate MAC (e.g. 24–64 bit)<br/>and freshness (e.g. 8 bit)")
        TR --> SP["Secured I-PDU = payload ‖ truncated FV ‖ truncated MAC"]
    end
    subgraph RX["Receiver ECU"]
        direction TB
        R1("Rebuild full freshness from local counter + truncated FV") --> R2("Recompute CMAC, compare truncated MAC")
        R2 --> R3{"MAC ok and FV newer?"}
        R3 -- "yes" --> ACC["Accept, update counter"]
        R3 -- "no" --> DROP["Drop PDU, report to IdsM"]
    end
    SP -- "CAN / CAN FD / Ethernet" --> R1
    style DROP fill:#f8d7da,stroke:#c00
```

> [!TIP]
> **💡 How it differs from TLS/GCM:** SecOC gives **authenticity and freshness only, no encryption**, and squeezes the MAC into a few bytes to fit CAN frames. The freshness value is what stops replay; plain CMAC alone would accept a recorded frame. Lab: [lab 04](../labs/04_cmac_secoc.py).

### SHE key update (M1-M5)

```mermaid
flowchart TB
    AK["Authorising key (e.g. MASTER_ECU_KEY)"] --> KDF1("K1 = KDF(AuthKey, KEY_UPDATE_ENC_C)")
    AK --> KDF2("K2 = KDF(AuthKey, KEY_UPDATE_MAC_C)")
    ID["UID ‖ target key ID ‖ auth key ID"] --> M1["M1"]
    NEW["New key ‖ counter ‖ flags"] --> M2E("CBC-encrypt with K1") --> M2["M2"]
    KDF1 --> M2E
    M1 --> M3C("CMAC with K2 over M1 ‖ M2") --> M3["M3"]
    M2 --> M3C
    KDF2 --> M3C
    M1 --> SHE("SHE: check M3, decrypt M2,<br/>check counter > old counter, store key")
    M2 --> SHE
    M3 --> SHE
    SHE --> M4["M4 = IDs ‖ encrypted counter (K3 from the new key)"]
    SHE --> M5["M5 = CMAC(K4 from the new key, M4)"]
    M4 --> PROOF("Tester recomputes M4/M5:<br/>proof the right key was stored")
    M5 --> PROOF
```

> [!TIP]
> **💡 How it differs:** a **symmetric-only** key-provisioning protocol for small HSMs: encryption (M2) + CMAC (M3) under keys derived from an authorising key, a **counter** against rollback, and M4/M5 as a receipt. Asymmetric provisioning (certificates, ECDH) does the same job with public keys and needs no pre-shared key. Details: [SHE project](../../04_Hardware-Security-Module/SHE/).

### TLS 1.3

The full TLS 1.2 vs 1.3 handshake sequence diagrams are on the [TLS page](05-tls.md).

> [!TIP]
> **💡 How it differs from TLS 1.2:** 1-RTT handshake, **only (EC)DHE** key exchange (forward secrecy is mandatory), only AEAD ciphers (AES-GCM, ChaCha20-Poly1305, AES-CCM), certificate encrypted, and RSA key transport, CBC, RC4, SHA-1 and compression removed.

---

## H. Which one should I use?

```mermaid
flowchart TB
    START{"What do you need?"} --> ENC{"Encrypt data?"}
    START --> AUTH{"Integrity only?"}
    START --> KEX{"Agree a key?"}
    START --> SIGN{"Sign / verify?"}
    START --> PW{"Store a password?"}
    ENC -- "AES hardware" --> GCM["AES-256-GCM<br/>(unique nonce!)"]
    ENC -- "no AES hardware" --> CHA["ChaCha20-Poly1305"]
    ENC -- "nonce may repeat" --> SIV["AES-GCM-SIV"]
    ENC -- "disk sector" --> XTS["AES-XTS"]
    ENC -- "tiny MCU / BLE" --> CCM["AES-CCM"]
    AUTH -- "has AES / HSM / CAN" --> CMAC["AES-CMAC (SecOC)"]
    AUTH -- "software" --> HMAC["HMAC-SHA-256"]
    KEX --> HYB["X25519 + ML-KEM-768 (hybrid)<br/>then HKDF"]
    SIGN -- "long-lived root, few signatures" --> SLH["SLH-DSA or LMS/XMSS"]
    SIGN -- "general, quantum-safe" --> MLD["ML-DSA (+ ECDSA hybrid)"]
    SIGN -- "classical today" --> ED["Ed25519 / ECDSA P-256 / RSA-PSS-3072"]
    PW --> ARG["Argon2id"]
```

---

## How they all differ: one table

| Compare | Key difference in one line |
|---|---|
| **Feistel vs SPN** | Feistel changes half the block per round and reuses the circuit for decryption; SPN (AES) changes the whole block and needs inverse layers |
| **ECB vs CBC vs CTR** | ECB: no IV (leaks patterns). CBC: chains ciphertext, sequential, padding. CTR: encrypts a counter, parallel, no padding |
| **CFB vs OFB vs CTR** | All are stream-like. CFB feeds back ciphertext, OFB feeds back keystream, CTR uses a counter (random access) |
| **CTR vs GCM** | GCM = CTR + GHASH tag over ciphertext and AAD (adds integrity) |
| **GCM vs CCM** | GCM: one pass, parallel, needs GF multiply. CCM: CBC-MAC + CTR, two passes, AES-encrypt only (small HW) |
| **GCM vs GCM-SIV** | GCM is destroyed by nonce reuse; GCM-SIV only reveals equal messages, but needs two passes |
| **GCM vs ChaCha20-Poly1305** | Same AEAD idea; AES + GHASH (fast with AES HW) vs ARX + Poly1305 (fast and constant-time in software) |
| **XTS vs GCM** | XTS: same-size output for disks, no integrity. GCM: adds nonce and tag |
| **RC4 vs ChaCha20** | RC4 has no nonce and biased output (broken); ChaCha20 has key, nonce, counter and 20 ARX rounds |
| **SHA-2 vs SHA-3** | Merkle–Damgård (length extension possible) vs sponge (hidden capacity, XOF output) |
| **HMAC vs CMAC vs GMAC/Poly1305** | Hash-based vs AES-based (HSM/SecOC) vs one-time polynomial MAC inside AEAD |
| **CBC-MAC vs CMAC** | CMAC adds subkeys K1/K2 to the last block so variable-length messages are safe |
| **HKDF vs PBKDF2 vs Argon2id** | HKDF for strong secrets (fast); PBKDF2 slow CPU-hard; Argon2id slow and memory-hard (best for passwords) |
| **TRNG vs DRBG** | TRNG = physical entropy, slow, health-tested; DRBG = fast deterministic expansion of a TRNG seed |
| **RSA-OAEP vs KEM** | OAEP pads a chosen message; a KEM generates the key itself, nothing to pad |
| **RSA-PSS vs PKCS#1 v1.5 signatures** | PSS randomized with a security proof; v1.5 deterministic and legacy |
| **DH vs ECDH** | Same protocol; ~3072-bit numbers vs 256-bit curve points |
| **ECDH vs RSA key transport** | ECDH(E): both contribute, forward secrecy; RSA: client picks the key, no forward secrecy |
| **ECDSA vs EdDSA** | ECDSA needs a secret random nonce per signature; EdDSA derives it deterministically and is easier to make constant-time |
| **DSA vs ECDSA** | Same algorithm, prime field vs elliptic curve |
| **ElGamal vs ECIES** | ElGamal masks a group element (2× size, malleable); ECIES = ECDH + KDF + AEAD |
| **ML-KEM vs X25519** | Lattice (quantum-safe, ~1 KB) vs curve (broken by Shor, 32 B); use both in hybrid |
| **ML-DSA vs SLH-DSA** | Lattice, medium signatures, fast vs hash-only, small keys, large slow signatures |
| **SLH-DSA vs LMS/XMSS** | SLH-DSA is stateless; LMS/XMSS need a counter that must never repeat |
| **Secure boot vs measured boot** | Secure boot stops on a bad image; measured boot records hashes for later attestation |
| **SecOC vs TLS** | SecOC: MAC + freshness in a few bytes, no encryption (CAN); TLS: full AEAD channel (Ethernet) |
| **SHE key update vs PKI provisioning** | Symmetric M1–M5 with a pre-shared authorising key vs certificates and public keys |

---

⬅️ [🚗 Embedded and automotive](07-embedded-automotive.md)  ·  🏠 [Index](../README.md)
