// hash.cpp - SHA-2 family with known-answer tests (FIPS 180-4, message "abc").
#include "cng.hpp"

#include <bitset>

namespace cng {
Bytes hash(LPCWSTR alg_id, const Bytes& data) {
    Algorithm alg(alg_id);
    BCRYPT_HASH_HANDLE h = nullptr;
    ULONG len = 0, got = 0;
    check(BCryptGetProperty(alg.get(), BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&len), sizeof len, &got, 0),
          "BCryptGetProperty(HASH_LENGTH)");
    Bytes out(len);
    check(BCryptCreateHash(alg.get(), &h, nullptr, 0, nullptr, 0, 0), "BCryptCreateHash");
    NTSTATUS st = BCryptHashData(h, const_cast<PUCHAR>(data.data()), static_cast<ULONG>(data.size()), 0);
    if (NT_SUCCESS(st)) st = BCryptFinishHash(h, out.data(), len, 0);
    BCryptDestroyHash(h);
    check(st, "BCryptHashData/FinishHash");
    return out;
}
}  // namespace cng

void demo_hash() {
    using namespace cng;
    section("Hash: SHA-256 / SHA-384 / SHA-512");
    struct Kat { const char* name; LPCWSTR id; const char* hex; };
    const Kat kats[] = {
        {"SHA-256", BCRYPT_SHA256_ALGORITHM, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"SHA-384", BCRYPT_SHA384_ALGORITHM,
         "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7"},
        {"SHA-512", BCRYPT_SHA512_ALGORITHM,
         "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
         "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"},
    };
    for (const auto& k : kats) {
        run_guarded(k.name, [&] {
            auto d = hash(k.id, bytes("abc"));
            show(k.name, d);
            expect(k.name, d == from_hex(k.hex), "known answer for \"abc\"");
        });
    }
    run_guarded("avalanche", [] {
        auto a = hash(BCRYPT_SHA256_ALGORITHM, bytes("speed=100"));
        auto b = hash(BCRYPT_SHA256_ALGORITHM, bytes("speed=101"));
        std::size_t diff = 0;
        for (std::size_t i = 0; i < a.size(); ++i) diff += std::bitset<8>(a[i] ^ b[i]).count();
        expect("avalanche effect", diff > 90 && diff < 166, std::to_string(diff) + " of 256 bits differ");
    });
}
