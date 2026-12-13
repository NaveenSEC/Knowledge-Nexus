// hmac.cpp - HMAC-SHA256 (RFC 4231 test case 2).
#include "cng.hpp"

namespace cng {
Bytes hmac(LPCWSTR alg_id, const Bytes& key, const Bytes& data) {
    Algorithm alg(alg_id, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    BCRYPT_HASH_HANDLE h = nullptr;
    ULONG len = 0, got = 0;
    check(BCryptGetProperty(alg.get(), BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&len), sizeof len, &got, 0),
          "BCryptGetProperty(HASH_LENGTH)");
    Bytes out(len);
    check(BCryptCreateHash(alg.get(), &h, nullptr, 0, const_cast<PUCHAR>(key.data()),
                           static_cast<ULONG>(key.size()), 0), "BCryptCreateHash(HMAC)");
    NTSTATUS st = BCryptHashData(h, const_cast<PUCHAR>(data.data()), static_cast<ULONG>(data.size()), 0);
    if (NT_SUCCESS(st)) st = BCryptFinishHash(h, out.data(), len, 0);
    BCryptDestroyHash(h);
    check(st, "BCryptHashData/FinishHash");
    return out;
}
}  // namespace cng

void demo_hmac() {
    using namespace cng;
    section("HMAC: HMAC-SHA256");
    run_guarded("HMAC-SHA256", [] {
        auto msg = bytes("what do ya want for nothing?");
        auto tag = hmac(BCRYPT_SHA256_ALGORITHM, bytes("Jefe"), msg);
        show("HMAC tag", tag);
        expect("HMAC-SHA256 RFC 4231 #2",
               ct_equal(tag, from_hex("5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843")));
        expect("wrong key -> different tag", !ct_equal(tag, hmac(BCRYPT_SHA256_ALGORITHM, bytes("Jeff"), msg)),
               "compare tags with ct_equal()");
    });
}
