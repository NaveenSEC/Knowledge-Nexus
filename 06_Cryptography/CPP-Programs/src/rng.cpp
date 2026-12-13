// rng.cpp - random numbers with BCryptGenRandom (system CSPRNG). Never use rand() / std::mt19937 for keys.
#include "cng.hpp"

#include <bitset>

namespace cng {
Bytes random_bytes(std::size_t n) {
    Bytes out(n);
    check(BCryptGenRandom(nullptr, out.data(), static_cast<ULONG>(n), BCRYPT_USE_SYSTEM_PREFERRED_RNG),
          "BCryptGenRandom");
    return out;
}
}  // namespace cng

void demo_rng() {
    using namespace cng;
    section("RNG: BCryptGenRandom");
    run_guarded("rng", [] {
        auto a = random_bytes(32), b = random_bytes(32);
        show("random #1", a);
        show("random #2", b);
        expect("two calls give different output", a != b);
        std::size_t ones = 0;
        for (auto v : a) ones += std::bitset<8>(v).count();
        expect("bit balance sanity check", ones > 80 && ones < 176, std::to_string(ones) + " of 256 bits set");
    });
}
