// main.cpp - runs the crypto API demos. Each category lives in its own .cpp file.
//
//   CryptoCpp.exe            run everything
//   CryptoCpp.exe hash rsa   run only some categories
//   CryptoCpp.exe list       show the categories
//
// Exit code = number of failed checks (0 = all good).
#include "cng.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>

namespace {
struct Demo {
    const char* name;
    const char* file;
    void (*fn)();
    const char* what;
};

const Demo kDemos[] = {
    {"rng", "rng.cpp", demo_rng, "BCryptGenRandom"},
    {"hash", "hash.cpp", demo_hash, "SHA-256 / SHA-384 / SHA-512"},
    {"hmac", "hmac.cpp", demo_hmac, "HMAC-SHA256"},
    {"symmetric", "symmetric.cpp", demo_symmetric, "AES ECB / CBC / GCM"},
    {"cmac", "cmac.cpp", demo_cmac, "AES-CMAC (SHE, SecOC)"},
    {"kdf", "kdf.cpp", demo_kdf, "PBKDF2, HKDF"},
    {"rsa", "rsa.cpp", demo_rsa, "RSA-3072 OAEP / PSS"},
    {"ecc", "ecc.cpp", demo_ecc, "ECDSA P-256, ECDH P-256, X25519"},
};

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
}  // namespace

int main(int argc, char** argv) {
    std::cout << "Crypto API demos in C++17 (Windows CNG, bcrypt.h)\n";
    if (argc > 1 && lower(argv[1]) == "list") {
        for (const auto& d : kDemos) std::printf("  %-10s %-14s %s\n", d.name, d.file, d.what);
        return 0;
    }
    for (const auto& d : kDemos) {
        bool selected = argc == 1;
        for (int i = 1; i < argc; ++i) selected |= lower(argv[i]) == d.name;
        if (selected) d.fn();
    }
    cng::summary();
    return cng::failures();
}
