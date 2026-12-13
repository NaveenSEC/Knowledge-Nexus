// kdf.cpp - key derivation: PBKDF2 (CNG built-in) and HKDF (RFC 5869, built from HMAC).
#include "cng.hpp"

namespace {
using namespace cng;

Bytes pbkdf2_sha256(const Bytes& pw, const Bytes& salt, ULONGLONG iterations, std::size_t len) {
    Algorithm prf(BCRYPT_SHA256_ALGORITHM, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    Bytes out(len);
    check(BCryptDeriveKeyPBKDF2(prf.get(), const_cast<PUCHAR>(pw.data()), static_cast<ULONG>(pw.size()),
                                const_cast<PUCHAR>(salt.data()), static_cast<ULONG>(salt.size()), iterations,
                                out.data(), static_cast<ULONG>(len), 0), "BCryptDeriveKeyPBKDF2");
    return out;
}

Bytes hkdf_sha256(const Bytes& salt, const Bytes& ikm, const Bytes& info, std::size_t len) {
    Bytes prk = hmac(BCRYPT_SHA256_ALGORITHM, salt, ikm);           // extract
    Bytes okm, t;
    for (std::uint8_t i = 1; okm.size() < len; ++i) {               // expand
        Bytes in = t;
        in.insert(in.end(), info.begin(), info.end());
        in.push_back(i);
        t = hmac(BCRYPT_SHA256_ALGORITHM, prk, in);
        okm.insert(okm.end(), t.begin(), t.end());
    }
    okm.resize(len);
    return okm;
}
}  // namespace

void demo_kdf() {
    using namespace cng;
    section("KDF: PBKDF2 / HKDF");
    run_guarded("PBKDF2", [] {
        auto k = pbkdf2_sha256(bytes("password"), bytes("salt"), 1, 32);
        show("PBKDF2 (c=1)", k);
        expect("PBKDF2-HMAC-SHA256 known answer",
               k == from_hex("120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b"),
               "use >= 600000 iterations for passwords");
    });
    run_guarded("HKDF", [] {
        Bytes ikm(22, 0x0b), salt, info;
        for (int i = 0; i < 13; ++i) salt.push_back(static_cast<std::uint8_t>(i));
        for (int i = 0; i < 10; ++i) info.push_back(static_cast<std::uint8_t>(0xf0 + i));
        auto okm = hkdf_sha256(salt, ikm, info, 42);
        show("HKDF OKM", okm);
        expect("HKDF-SHA256 RFC 5869 test 1", okm == from_hex(
            "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865"));
        expect("different info -> different keys",
               hkdf_sha256(salt, ikm, bytes("enc key"), 16) != hkdf_sha256(salt, ikm, bytes("mac key"), 16));
    });
}
