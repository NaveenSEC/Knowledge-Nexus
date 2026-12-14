# Chinese commercial cryptography: SM2, SM3, SM4 (and SM9, ZUC)

[← Cryptography](../README.md) · [Block ciphers](01-symmetric/block-ciphers.md) · [ECC](02-asymmetric/ecc.md) · [TLS](05-tls.md) · [Regulations mapping (GB 44495)](../../03_Security-Architecture/Security-Concepts/Regulations-Mapping.md#5-differences-that-bite-in-projects)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public sources** (RFC 8998, the NICCS/IETF 125 overview of China's commercial algorithms, public GM/T and GB/T algorithm descriptions, OpenSSL documentation) **with the help of Claude** (Anthropic's AI assistant), 14 Dec 2026. The OpenSSL commands below were **run and checked** against the official test vectors. GB/T standards are official texts: named, not copied. Whether a product **must** use SM algorithms depends on Chinese cryptography law, sector rules and the OEM's requirements: check per project.

"SM" = **ShangMi (商密, commercial cryptography)**, also called **Guomi (国密, national cryptography)**. They are China's national algorithms published by the State Cryptography Administration (OSCCA), later turned into GB/T national standards and mostly adopted by ISO/IEC.

## 1. The family at a glance

| Algorithm | Type | Western counterpart | Sizes | Industry std | National std | ISO/IEC |
|---|---|---|---|---|---|---|
| **SM2** | Elliptic-curve public key: **signature, key exchange, encryption** | ECDSA + ECDH (+ ECIES) on P-256 | 256-bit curve, 256-bit private key, signature 64 bytes (r,s) | GM/T 0003-2012 | GB/T 32918-2016 | Signature in ISO/IEC 14888-3:2018 |
| **SM3** | **Hash** function | SHA-256 | 512-bit block, **256-bit digest** | GM/T 0004-2012 | GB/T 32905-2016 | ISO/IEC 10118-3:2018 |
| **SM4** | **Block cipher** | AES-128 | **128-bit block, 128-bit key**, 32 rounds | GM/T 0002-2012 | GB/T 32907-2016 | ISO/IEC 18033-3:2010/AMD1:2021 |
| **SM9** | **Identity-based** cryptography (pairings): signature, key exchange, encryption | IBE / IBS (no X.509 certificates) | 256-bit BN curve | GM/T 0044-2016 | GB/T 38635-2020 | Signature in ISO/IEC 14888-3; IBE in ISO/IEC 18033-5/AMD1:2021; key exchange in ISO/IEC 11770-3:2021 |
| **ZUC** | **Stream cipher** | SNOW 3G / AES-CTR in 3GPP | 128-bit key + 128-bit IV (ZUC-256 for 5G) | GM/T 0001-2012 | GB/T 33133-2016 | ISO/IEC 18033-4/AMD1:2020 |
| SM1, SM7 | Symmetric block ciphers | – | Algorithm **not public**, only available inside approved hardware (SM1 in security chips, SM7 in contactless cards) | – | – | – |

There is no "SM5/SM6/SM8" in common use; when people say "SM algorithms" in automotive they nearly always mean **SM2 + SM3 + SM4**.

```mermaid
flowchart LR
    subgraph ASYM["Public key"]
        SM2["SM2<br/>ECC 256-bit<br/>sign · key exchange · encrypt"]
        SM9["SM9<br/>identity-based (pairings)<br/>no certificates"]
    end
    subgraph SYM["Symmetric"]
        SM4["SM4<br/>128-bit block cipher<br/>(GCM, CCM, CBC, CTR, CMAC)"]
        ZUC["ZUC<br/>stream cipher<br/>(LTE/5G 128-EEA3/EIA3)"]
    end
    subgraph HASH["Hash"]
        SM3["SM3<br/>256-bit digest<br/>(HMAC-SM3, KDF)"]
    end
    SM3 --> SM2
    SM3 --> SM9
    SM2 -- "key agreement → session key" --> SM4
```

## 2. How the SMs differ from each other

| Question | SM2 | SM3 | SM4 | SM9 |
|---|---|---|---|---|
| What problem does it solve? | Prove who signed (authenticity), agree keys, encrypt small data to a public key | Fingerprint of data (integrity), building block for MAC/KDF/signature | Encrypt bulk data fast (confidentiality), MAC via CMAC/GCM | Same as SM2, but the public key **is the identity** (e.g. VIN, e-mail) |
| Key | Private scalar *d*, public point *P = d·G* | No key (keyed as HMAC-SM3) | 128-bit secret key shared by both sides | Private key issued by a Key Generation Centre (KGC) from the ID |
| Speed | Slow (scalar multiplication) | Fast | Fast | Slowest (bilinear pairing) |
| Typical use in a vehicle | Signing firmware, certificates (PKI, V2X), UDS 0x29 authentication, TLS | Image hash for secure boot, HMAC, certificate hashing | SecOC-style MAC (SM4-CMAC), data encryption, TLS records | Rare in vehicles; some enterprise / IoT systems |
| Needs PKI? | Yes (X.509 with SM2/SM3 OIDs) | No | Key management, not PKI | No PKI, but a trusted KGC (key escrow!) |

## 3. SM2 in detail (and how it differs from ECDSA)

### 3.1 Curve

One **fixed** recommended 256-bit prime curve (named `curveSM2`, TLS group 41). Unlike ECDSA, SM2 must not be used with other curves. Short Weierstrass form *y² = x³ + ax + b* over F*p*, with *a = p − 3*, like the NIST curves, but different *p*, *b*, *G* and *n*.

### 3.2 Signature

The message is not hashed alone: SM2 first hashes the signer's **identity and public key** into *Z_A*:

```text
Z_A = SM3( ENTL_A ‖ ID_A ‖ a ‖ b ‖ x_G ‖ y_G ‖ x_A ‖ y_A )
        ENTL_A = bit length of ID_A (2 bytes); default ID_A = "1234567812345678"
e   = SM3( Z_A ‖ M )

Sign (private key d, 1 ≤ d ≤ n−2):
  1. pick random k in [1, n−1]
  2. (x1, y1) = k·G
  3. r = (e + x1) mod n         ; retry if r = 0 or r + k = n
  4. s = ((1 + d)^−1 · (k − r·d)) mod n   ; retry if s = 0
  signature = (r, s)

Verify (public key P):
  1. check r, s in [1, n−1]
  2. e = SM3(Z_A ‖ M)
  3. t = (r + s) mod n          ; reject if t = 0
  4. (x1', y1') = s·G + t·P
  5. accept if (e + x1') mod n == r
```

```mermaid
flowchart LR
    ID["Signer ID + public key<br/>+ curve params"] --> ZA["Z_A = SM3(...)"]
    M["Message / firmware image"] --> E["e = SM3(Z_A ‖ M)"]
    ZA --> E
    E --> S["Sign with d, random k<br/>r = (e + x1) mod n<br/>s = (1+d)^-1 (k - r·d) mod n"]
    S --> SIG["(r, s) 64 bytes"]
    SIG --> V["Verify with P:<br/>t = r + s, point = s·G + t·P<br/>(e + x1') mod n == r ?"]
```

| | ECDSA (P-256 + SHA-256) | SM2 (SM3) |
|---|---|---|
| Hash input | H(M) | SM3(**Z_A** ‖ M): binds signature to signer identity and key |
| r | x-coordinate of kG mod n | **(e + x1) mod n** |
| s | k⁻¹(e + r·d) mod n | **(1 + d)⁻¹(k − r·d) mod n**: no modular inverse of k needed |
| Verify | u1 = e·s⁻¹, u2 = r·s⁻¹ | **t = r + s**, no inverse needed |
| Private key range | [1, n−1] | **[1, n−2]** (1 + d must be invertible) |
| Curve | Any (P-256, P-384, …) | Fixed curveSM2 |
| Common interop bug | – | **Different ID_A** (custom vs default) → valid signatures fail |
| Nonce rule | k must be secret and unique | **Same**: reused / biased k leaks d (use RFC 6979-style deterministic k or a good TRNG) |

### 3.3 Encryption and key exchange

- **Encryption** (ECIES-like): `C1 = k·G`, shared point `(x2, y2) = k·P`, `C2 = M ⊕ KDF(x2 ‖ y2, len)`, `C3 = SM3(x2 ‖ M ‖ y2)`. Current standard output order is **C1 ‖ C3 ‖ C2**; older code used **C1 ‖ C2 ‖ C3** → a classic interoperability bug. Also check whether C1 is encoded with the `04` prefix and whether the whole thing is ASN.1-wrapped.
- **Key exchange**: authenticated, uses both static and ephemeral keys plus identities (Z_A, Z_B) and optional confirmation hashes. TLS 1.3 (RFC 8998) uses plain **ECDHE on curveSM2** instead.

## 4. SM3 in detail (vs SHA-256)

| | SHA-256 | SM3 |
|---|---|---|
| Structure | Merkle–Damgård, Davies–Meyer | Merkle–Damgård, similar compression idea |
| Block / digest | 512 / 256 bits | 512 / 256 bits |
| Rounds | 64 | 64 |
| Message expansion | 64 words | **132 words** (68 W + 64 W′), with permutation P1 |
| Boolean functions | Ch, Maj constant across rounds | **FF_j, GG_j change after round 16** (XOR in rounds 0–15, majority / choose after) |
| Round constants | 64 different K_t | **Two constants** T_j (0x79CC4519 for j < 16, 0x7A879D8A after), rotated per round |
| Security level | 128-bit collision | 128-bit collision (no practical attack known) |
| Test: hash("abc") | ba7816bf… | **66c7f0f4…** (verified below) |

Uses: secure-boot image hashing, HMAC-SM3, KDF in SM2, certificate signatures (SM2-with-SM3).

## 5. SM4 in detail (vs AES-128)

| | AES-128 | SM4 |
|---|---|---|
| Block / key | 128 / 128 bits | 128 / 128 bits |
| Structure | Substitution–permutation network | **Unbalanced (generalised) Feistel**, four 32-bit branches |
| Rounds | 10 | **32** |
| Round function | SubBytes, ShiftRows, MixColumns, AddRoundKey | X_{i+4} = X_i ⊕ T(X_{i+1} ⊕ X_{i+2} ⊕ X_{i+3} ⊕ rk_i), T = L(τ(·)): 4 parallel 8-bit S-boxes + linear rotation-XOR L |
| Key schedule | Expansion with S-box + Rcon | Same round structure with constants FK and CK, linear L′ |
| Decryption | Separate inverse transforms | **Same algorithm, round keys reversed** (cheap in hardware) |
| Modes | ECB, CBC, CTR, GCM, CCM, CMAC, XTS | Same modes apply: **SM4-GCM / SM4-CCM** in TLS 1.3 (RFC 8998), SM4-CMAC for MACs |
| Hardware | AES-NI, Arm AES | **Arm v8.2 optional SM4 instructions** (SM4E, SM4EKEY); SM3 instructions too; HSMs for the Chinese market |
| Origin | NIST competition (Rijndael) | Formerly **SMS4**, cipher of China's WAPI Wi-Fi security |

## 6. Where they appear in automotive / embedded

```mermaid
flowchart TB
    subgraph BOOT["Secure boot / flashing"]
        A1["Image hash: SM3"] --> A2["Signature: SM2 (with SM3, Z_A)"]
        A2 --> A3["Root: hash of OEM SM2 public key in OTP"]
    end
    subgraph COMM["In-vehicle communication"]
        B1["SecOC-style MAC: SM4-CMAC<br/>(instead of AES-128-CMAC)"]
    end
    subgraph EXT["External connections"]
        C1["TLS 1.3: TLS_SM4_GCM_SM3 (0x00C6)<br/>TLS_SM4_CCM_SM3 (0x00C7)<br/>sm2sig_sm3 (0x0708), curveSM2 (41)"]
        C2["TLCP (GB/T 38636): Chinese TLS-like protocol<br/>with separate signing + encryption certificates"]
        C3["C-V2X security certificates<br/>(Chinese profiles support SM2/SM3)"]
    end
    subgraph DIAG["Diagnostics"]
        D1["UDS 0x29 certificates signed with SM2"]
    end
```

Practical points for China projects:

1. **Dual stack**: many ECUs for global platforms must support **both** NIST algorithms (ECDSA P-256, SHA-256, AES) and SM2/SM3/SM4, selected by market / variant. Design the crypto layer (AUTOSAR Csm/CryIf, PKCS#11 mechanisms) to be **algorithm-agile**.
2. **HSM support**: check the HSM datasheet for SM2/SM3/SM4 hardware acceleration; SM2 in software on a small HSM core can be slow for boot-time signature checks.
3. **Certificates**: X.509 with SM2 public keys (OID 1.2.156.10197.1.301) and SM2-with-SM3 signatures (1.2.156.10197.1.501); test your parsers.
4. **Z_A / ID**: agree the signer ID (default `1234567812345678` or a project value) across backend, tester and ECU.
5. **Ciphertext format** for SM2 encryption: C1C3C2 vs C1C2C3, raw vs ASN.1.
6. **Certification**: commercial crypto products in China may need certification by Chinese authorities; whether that applies to an ECU is a legal/OEM question.
7. GB 44495 itself is algorithm-neutral; the push to SM algorithms comes from China's Cryptography Law, commercial-cryptography rules and OEM requirements.

## 7. Lab: SM2 / SM3 / SM4 with OpenSSL 3 (tested)

```bash
openssl version                                   # OpenSSL 3.0.13 (SM2/SM3/SM4 built in since 1.1.1)

# SM3 vs SHA-256 of "abc"
echo -n "abc" | openssl dgst -sm3
#  SM3(stdin)= 66c7f0f462eeedd9d1f2d46bdc10e4e24167c4875cf2f7a2297da02b8f4ba8e0   (= official test vector)
echo -n "abc" | openssl dgst -sha256
#  SHA2-256(stdin)= ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad

# SM4 official test vector (key = plaintext = 0123456789abcdeffedcba9876543210)
python3 -c "open('pt.bin','wb').write(bytes.fromhex('0123456789abcdeffedcba9876543210'))"
openssl enc -sm4-ecb -K 0123456789abcdeffedcba9876543210 -nopad -in pt.bin | od -An -tx1
#  68 1e df 34 d2 06 96 5e 86 b3 e9 4f 53 6e 42 46                                  (= official test vector)

# SM2 key pair, sign a "firmware image" with SM2-with-SM3, verify
openssl genpkey -algorithm SM2 -out sm2.key        # lab key only, never a real signing key
openssl pkey -in sm2.key -pubout -out sm2.pub
echo -n "firmware-image" > fw.bin
openssl pkeyutl -sign   -inkey sm2.key -in fw.bin -rawin -digest sm3 -out fw.sig
openssl pkeyutl -verify -pubin -inkey sm2.pub -in fw.bin -rawin -digest sm3 -sigfile fw.sig
#  Signature Verified Successfully
# (-rawin makes OpenSSL compute Z_A with the default ID; add -pkeyopt distid:<ID> for a project ID)

openssl list -cipher-algorithms | grep -i sm4      # SM4-CBC, -CFB, -CTR, -ECB, -OFB (OIDs 1.2.156.10197.1.104.x)
```

The SM2 signature differs on every run (random *k*); verification is what you check.

## 8. Summary: which one when

| Need | NIST choice | SM choice |
|---|---|---|
| Firmware signature | ECDSA P-256/P-384 + SHA-256/384 | SM2 + SM3 |
| Image / data hash | SHA-256 | SM3 |
| Bus MAC (SecOC) | AES-128-CMAC | SM4-CMAC |
| Data encryption | AES-128/256-GCM | SM4-GCM |
| Key agreement | ECDH P-256 | SM2 key exchange / ECDHE on curveSM2 |
| TLS | TLS 1.3 AES-GCM suites | TLS 1.3 SM suites (RFC 8998) or TLCP |
| Cellular radio | AES / SNOW 3G | ZUC |
| Certificate-less IDs | (rare) | SM9 |

## References

- [RFC 8998: ShangMi (SM) Cipher Suites for TLS 1.3](https://www.rfc-editor.org/rfc/rfc8998)
- [NICCS: Introduction to the Next-generation Commercial Cryptographic Algorithms Program, IETF 125 SAAG, Mar 2026](https://datatracker.ietf.org/meeting/125/materials/slides-125-saag-introduction-to-the-next-generation-commercial-cryptographic-algorithms-program-01) (table of GM/T, GB/T and ISO numbers)
- GB/T 32918 (SM2), GB/T 32905 (SM3), GB/T 32907 (SM4), GB/T 38635 (SM9), GB/T 33133 (ZUC), GB/T 38636 (TLCP): names only
- OpenSSL 3 manual: `openssl-genpkey`, `openssl-pkeyutl` (SM2 `distid` option)
- Arm Architecture Reference Manual: FEAT_SM3, FEAT_SM4
