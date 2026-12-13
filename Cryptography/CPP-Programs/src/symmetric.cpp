// symmetric.cpp - AES: ECB known answer + pattern leak, CBC with padding, GCM with tamper detection.
#include "cng.hpp"

#include <algorithm>

namespace cng {
Key aes_key(Algorithm& alg, const Bytes& key) {
    BCRYPT_KEY_HANDLE h = nullptr;
    check(BCryptGenerateSymmetricKey(alg.get(), &h, nullptr, 0, const_cast<PUCHAR>(key.data()),
                                     static_cast<ULONG>(key.size()), 0), "BCryptGenerateSymmetricKey");
    return Key(h);
}
}  // namespace cng

namespace {
using namespace cng;

Bytes encrypt(const Key& k, const Bytes& in, void* pad, Bytes* iv, ULONG flags) {
    ULONG n = 0;
    Bytes ivc = iv ? *iv : Bytes{};    // CNG changes the IV buffer in place, so use a copy
    PUCHAR ivp = iv ? ivc.data() : nullptr;
    ULONG ivl = static_cast<ULONG>(ivc.size());
    check(BCryptEncrypt(k.get(), const_cast<PUCHAR>(in.data()), static_cast<ULONG>(in.size()), pad, ivp, ivl,
                        nullptr, 0, &n, flags), "BCryptEncrypt(size)");
    Bytes out(n);
    if (iv) {
        ivc = *iv;              // reset the IV for the real call
        ivp = ivc.data();
    }
    check(BCryptEncrypt(k.get(), const_cast<PUCHAR>(in.data()), static_cast<ULONG>(in.size()), pad, ivp, ivl,
                        out.data(), n, &n, flags), "BCryptEncrypt");
    out.resize(n);
    return out;
}

NTSTATUS decrypt(const Key& k, const Bytes& in, void* pad, Bytes* iv, ULONG flags, Bytes& out) {
    ULONG n = 0;
    Bytes ivc = iv ? *iv : Bytes{};
    out.assign(in.size() + 16, 0);
    NTSTATUS st = BCryptDecrypt(k.get(), const_cast<PUCHAR>(in.data()), static_cast<ULONG>(in.size()), pad,
                                iv ? ivc.data() : nullptr, static_cast<ULONG>(ivc.size()), out.data(),
                                static_cast<ULONG>(out.size()), &n, flags);
    out.resize(NT_SUCCESS(st) ? n : 0);
    return st;
}
}  // namespace

void demo_symmetric() {
    using namespace cng;
    section("Symmetric: AES-ECB / AES-CBC / AES-GCM");

    run_guarded("AES-ECB", [] {
        Algorithm alg(BCRYPT_AES_ALGORITHM);
        alg.set_property(BCRYPT_CHAINING_MODE, BCRYPT_CHAIN_MODE_ECB);
        Key k = aes_key(alg, from_hex("000102030405060708090a0b0c0d0e0f"));
        auto ct = encrypt(k, from_hex("00112233445566778899aabbccddeeff"), nullptr, nullptr, 0);
        show("AES-128 ct", ct);
        expect("AES-128 FIPS-197 known answer", ct == from_hex("69c4e0d86a7b0430d8cdb78070b4c55a"));
        Bytes img = bytes(std::string(16, 'A') + std::string(16, 'B') + std::string(16, 'A') + std::string(16, 'C'));
        auto c = encrypt(k, img, nullptr, nullptr, 0);
        expect("ECB leaks equal blocks (why not to use it)",
               std::equal(c.begin(), c.begin() + 16, c.begin() + 32), "ct block 0 == ct block 2");
    });

    run_guarded("AES-CBC", [] {
        Algorithm alg(BCRYPT_AES_ALGORITHM);
        alg.set_property(BCRYPT_CHAINING_MODE, BCRYPT_CHAIN_MODE_CBC);
        Key k = aes_key(alg, random_bytes(32));
        Bytes iv = random_bytes(16);
        auto msg = bytes("CBC needs a random IV and a MAC on top.");
        auto ct = encrypt(k, msg, nullptr, &iv, BCRYPT_BLOCK_PADDING);
        show("AES-256-CBC", ct);
        Bytes back;
        check(decrypt(k, ct, nullptr, &iv, BCRYPT_BLOCK_PADDING, back), "BCryptDecrypt");
        expect("AES-256-CBC + PKCS#7 round trip", back == msg, "no integrity: add HMAC or use GCM");
    });

    run_guarded("AES-GCM", [] {
        Algorithm alg(BCRYPT_AES_ALGORITHM);
        alg.set_property(BCRYPT_CHAINING_MODE, BCRYPT_CHAIN_MODE_GCM);
        Key k = aes_key(alg, random_bytes(32));
        Bytes nonce = random_bytes(12), tag(16), aad = bytes("CAN-ID=0x123"), msg = bytes("brake_pressure=042");

        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;
        BCRYPT_INIT_AUTH_MODE_INFO(info);
        info.pbNonce = nonce.data();  info.cbNonce = static_cast<ULONG>(nonce.size());
        info.pbAuthData = aad.data(); info.cbAuthData = static_cast<ULONG>(aad.size());
        info.pbTag = tag.data();      info.cbTag = static_cast<ULONG>(tag.size());

        auto ct = encrypt(k, msg, &info, nullptr, 0);
        show("AES-256-GCM", ct);
        show("GCM tag", tag);
        Bytes back;
        check(decrypt(k, ct, &info, nullptr, 0, back), "BCryptDecrypt(GCM)");
        expect("AES-256-GCM round trip", back == msg);

        ct[0] ^= 0x01;
        expect("GCM rejects a flipped bit", decrypt(k, ct, &info, nullptr, 0, back) == kAuthTagMismatch,
               "STATUS_AUTH_TAG_MISMATCH");
        ct[0] ^= 0x01;
        Bytes other = bytes("CAN-ID=0x124");
        info.pbAuthData = other.data();
        expect("GCM rejects a changed header (AAD)", decrypt(k, ct, &info, nullptr, 0, back) == kAuthTagMismatch);
    });
}
