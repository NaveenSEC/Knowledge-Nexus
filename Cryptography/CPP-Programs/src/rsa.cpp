// rsa.cpp - RSA-3072 key generation, OAEP encryption and PSS signatures.
#include "cng.hpp"

#include <iostream>

namespace cng {
Key generate_key_pair(Algorithm& alg, ULONG bits) {
    BCRYPT_KEY_HANDLE h = nullptr;
    check(BCryptGenerateKeyPair(alg.get(), &h, bits, 0), "BCryptGenerateKeyPair");
    Key k(h);
    check(BCryptFinalizeKeyPair(k.get(), 0), "BCryptFinalizeKeyPair");
    return k;
}
}  // namespace cng

void demo_rsa() {
    using namespace cng;
    section("RSA: RSA-3072 OAEP / PSS");
    run_guarded("RSA", [] {
        Algorithm alg(BCRYPT_RSA_ALGORITHM);
        std::cout << "    generating a 3072-bit key (takes a moment)...\n";
        Key key = generate_key_pair(alg, 3072);

        BCRYPT_OAEP_PADDING_INFO oaep{BCRYPT_SHA256_ALGORITHM, nullptr, 0};
        auto enc = [&](const Bytes& m) {
            Bytes out(384);
            ULONG n = 0;
            check(BCryptEncrypt(key.get(), const_cast<PUCHAR>(m.data()), static_cast<ULONG>(m.size()), &oaep,
                                nullptr, 0, out.data(), 384, &n, BCRYPT_PAD_OAEP), "BCryptEncrypt(OAEP)");
            out.resize(n);
            return out;
        };
        auto msg = bytes("pay 100");
        auto c1 = enc(msg), c2 = enc(msg);
        show("OAEP ct", c1);
        expect("OAEP is randomised (same msg, new ct)", c1 != c2);
        Bytes back(384);
        ULONG n = 0;
        check(BCryptDecrypt(key.get(), c1.data(), static_cast<ULONG>(c1.size()), &oaep, nullptr, 0, back.data(),
                            384, &n, BCRYPT_PAD_OAEP), "BCryptDecrypt(OAEP)");
        back.resize(n);
        expect("OAEP decrypt", back == msg);

        BCRYPT_PSS_PADDING_INFO pss{BCRYPT_SHA256_ALGORITHM, 32};
        auto h = hash(BCRYPT_SHA256_ALGORITHM, bytes("firmware v2.4.1"));
        Bytes sig(384);
        ULONG ns = 0;
        check(BCryptSignHash(key.get(), &pss, h.data(), 32, sig.data(), 384, &ns, BCRYPT_PAD_PSS), "BCryptSignHash");
        sig.resize(ns);
        show("PSS signature", sig);
        expect("PSS verify",
               NT_SUCCESS(BCryptVerifySignature(key.get(), &pss, h.data(), 32, sig.data(), ns, BCRYPT_PAD_PSS)));
        h[0] ^= 1;
        expect("PSS rejects altered message",
               BCryptVerifySignature(key.get(), &pss, h.data(), 32, sig.data(), ns, BCRYPT_PAD_PSS) == kInvalidSignature);
    });
}
