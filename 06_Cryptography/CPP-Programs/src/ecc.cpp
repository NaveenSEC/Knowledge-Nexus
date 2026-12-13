// ecc.cpp - elliptic curves: ECDSA P-256 (UDS 0x29-style challenge), ECDH P-256 and X25519.
#include "cng.hpp"

namespace {
using namespace cng;

Bytes sign(const Key& k, const Bytes& h) {
    ULONG n = 0;
    check(BCryptSignHash(k.get(), nullptr, const_cast<PUCHAR>(h.data()), static_cast<ULONG>(h.size()), nullptr, 0, &n, 0),
          "BCryptSignHash(size)");
    Bytes sig(n);
    check(BCryptSignHash(k.get(), nullptr, const_cast<PUCHAR>(h.data()), static_cast<ULONG>(h.size()), sig.data(), n, &n, 0),
          "BCryptSignHash");
    return sig;
}

NTSTATUS verify(const Key& k, const Bytes& h, const Bytes& sig) {
    return BCryptVerifySignature(k.get(), nullptr, const_cast<PUCHAR>(h.data()), static_cast<ULONG>(h.size()),
                                 const_cast<PUCHAR>(sig.data()), static_cast<ULONG>(sig.size()), 0);
}

// My private key + peer's public blob -> SHA-256 of the shared secret.
Bytes agree(Algorithm& alg, const Key& mine, const Bytes& peer_blob) {
    BCRYPT_KEY_HANDLE ph = nullptr;
    check(BCryptImportKeyPair(alg.get(), nullptr, BCRYPT_ECCPUBLIC_BLOB, &ph, const_cast<PUCHAR>(peer_blob.data()),
                              static_cast<ULONG>(peer_blob.size()), 0), "BCryptImportKeyPair");
    Key peer(ph);
    BCRYPT_SECRET_HANDLE secret = nullptr;
    check(BCryptSecretAgreement(mine.get(), peer.get(), &secret, 0), "BCryptSecretAgreement");

    std::wstring hash_name = BCRYPT_SHA256_ALGORITHM;
    BCryptBuffer buf{static_cast<ULONG>((hash_name.size() + 1) * sizeof(wchar_t)), KDF_HASH_ALGORITHM, hash_name.data()};
    BCryptBufferDesc desc{BCRYPTBUFFER_VERSION, 1, &buf};
    Bytes out(32);
    ULONG n = 0;
    NTSTATUS st = BCryptDeriveKey(secret, BCRYPT_KDF_HASH, &desc, out.data(), 32, &n, 0);
    BCryptDestroySecret(secret);
    check(st, "BCryptDeriveKey");
    return out;
}

void exchange(const std::string& name, Algorithm& alg, ULONG bits) {
    Key a = generate_key_pair(alg, bits), b = generate_key_pair(alg, bits);
    auto ka = agree(alg, a, b.export_blob(BCRYPT_ECCPUBLIC_BLOB));   // Alice: her private + Bob's public
    auto kb = agree(alg, b, a.export_blob(BCRYPT_ECCPUBLIC_BLOB));   // Bob:   his private + Alice's public
    show("session key", ka);
    expect(name, ct_equal(ka, kb), "both sides derive the same key");
}
}  // namespace

void demo_ecc() {
    using namespace cng;
    section("ECC: ECDSA P-256 / ECDH P-256 / X25519");

    run_guarded("ECDSA P-256", [] {
        Algorithm alg(BCRYPT_ECDSA_P256_ALGORITHM);
        Key tester = generate_key_pair(alg, 256);
        auto challenge = random_bytes(32);                                  // ECU -> tester
        auto sig = sign(tester, hash(BCRYPT_SHA256_ALGORITHM, challenge));  // tester's proof
        show("challenge", challenge);
        show("ECDSA r||s", sig);
        expect("ECDSA P-256 proof of ownership",
               NT_SUCCESS(verify(tester, hash(BCRYPT_SHA256_ALGORITHM, challenge), sig)), "UDS 0x29 ACR idea");
        expect("old proof replayed on new challenge",
               verify(tester, hash(BCRYPT_SHA256_ALGORITHM, random_bytes(32)), sig) == kInvalidSignature, "rejected");
    });

    run_guarded("ECDH P-256", [] {
        Algorithm alg(BCRYPT_ECDH_P256_ALGORITHM);
        exchange("ECDH P-256", alg, 256);
    });

    run_guarded("X25519", [] {
        Algorithm alg(BCRYPT_ECDH_ALGORITHM);                               // Windows 10 and later
        alg.set_property(BCRYPT_ECC_CURVE_NAME, BCRYPT_ECC_CURVE_25519);
        exchange("X25519", alg, 255);
    });
}
