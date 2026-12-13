// cmac.cpp - AES-CMAC (RFC 4493): the MAC behind SHE key update (M3/M5) and AUTOSAR SecOC.
#include "cng.hpp"

namespace cng {
Bytes cmac_aes(const Bytes& key, const Bytes& data) {
    Algorithm alg(BCRYPT_AES_CMAC_ALGORITHM);   // opened like a hash; the key is the hash secret (Windows 8+)
    BCRYPT_HASH_HANDLE h = nullptr;
    Bytes out(16);
    check(BCryptCreateHash(alg.get(), &h, nullptr, 0, const_cast<PUCHAR>(key.data()),
                           static_cast<ULONG>(key.size()), 0), "BCryptCreateHash(AES-CMAC)");
    NTSTATUS st = BCryptHashData(h, const_cast<PUCHAR>(data.data()), static_cast<ULONG>(data.size()), 0);
    if (NT_SUCCESS(st)) st = BCryptFinishHash(h, out.data(), 16, 0);
    BCryptDestroyHash(h);
    check(st, "BCryptHashData/FinishHash");
    return out;
}
}  // namespace cng

void demo_cmac() {
    using namespace cng;
    section("CMAC: AES-128-CMAC");
    run_guarded("AES-CMAC", [] {
        auto tag = cmac_aes(from_hex("2b7e151628aed2a6abf7158809cf4f3c"), from_hex("6bc1bee22e409f96e93d7e117393172a"));
        show("CMAC tag", tag);
        expect("AES-CMAC RFC 4493 example 2", ct_equal(tag, from_hex("070a16b46b4d4144f79bdd9dd04a287c")));
        show("SecOC MAC(24)", Bytes(tag.begin(), tag.begin() + 3));
    });
}
