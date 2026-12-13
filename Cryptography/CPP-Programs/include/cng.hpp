// cng.hpp - small C++17 RAII wrapper over Windows CNG (bcrypt.h), plus a tiny test reporter.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "bcrypt.lib")
#endif

#ifndef NT_SUCCESS
#define NT_SUCCESS(s) (((NTSTATUS)(s)) >= 0)
#endif
#ifndef BCRYPT_ECDH_ALGORITHM
#define BCRYPT_ECDH_ALGORITHM L"ECDH"
#endif
#ifndef BCRYPT_ECC_CURVE_NAME
#define BCRYPT_ECC_CURVE_NAME L"ECCCurveName"
#endif
#ifndef BCRYPT_ECC_CURVE_25519
#define BCRYPT_ECC_CURVE_25519 L"curve25519"
#endif

namespace cng {

using Bytes = std::vector<std::uint8_t>;

constexpr NTSTATUS kInvalidSignature = static_cast<NTSTATUS>(0xC000A000L);
constexpr NTSTATUS kAuthTagMismatch  = static_cast<NTSTATUS>(0xC000A002L);
constexpr NTSTATUS kNotSupported     = static_cast<NTSTATUS>(0xC00000BBL);
constexpr NTSTATUS kNotFound         = static_cast<NTSTATUS>(0xC0000225L);

// Thrown when a CNG call fails; keeps the NTSTATUS.
class Error : public std::runtime_error {
public:
    Error(const char* what, NTSTATUS st);
    NTSTATUS status() const noexcept { return status_; }
    bool not_supported() const noexcept { return status_ == kNotSupported || status_ == kNotFound; }
private:
    NTSTATUS status_;
};

inline void check(NTSTATUS st, const char* what) {
    if (!NT_SUCCESS(st)) throw Error(what, st);
}

// ---- RAII handles -----------------------------------------------------------
class Algorithm {
public:
    explicit Algorithm(LPCWSTR id, ULONG flags = 0);
    ~Algorithm();
    Algorithm(const Algorithm&) = delete;
    Algorithm& operator=(const Algorithm&) = delete;
    void set_property(LPCWSTR name, std::wstring_view value);
    BCRYPT_ALG_HANDLE get() const noexcept { return h_; }
private:
    BCRYPT_ALG_HANDLE h_ = nullptr;
};

class Key {
public:
    Key() = default;
    explicit Key(BCRYPT_KEY_HANDLE h) : h_(h) {}
    ~Key();
    Key(Key&& o) noexcept : h_(o.h_) { o.h_ = nullptr; }
    Key& operator=(Key&& o) noexcept;
    Key(const Key&) = delete;
    Key& operator=(const Key&) = delete;
    BCRYPT_KEY_HANDLE get() const noexcept { return h_; }
    Bytes export_blob(LPCWSTR type) const;
private:
    BCRYPT_KEY_HANDLE h_ = nullptr;
};

// ---- Helpers by category (implemented in the matching .cpp file) ------------
Bytes random_bytes(std::size_t n);                                                       // rng.cpp
Bytes hash(LPCWSTR alg, const Bytes& data);                                              // hash.cpp
Bytes hmac(LPCWSTR alg, const Bytes& key, const Bytes& data);                            // hmac.cpp
Bytes cmac_aes(const Bytes& key, const Bytes& data);                                     // cmac.cpp
Key   aes_key(Algorithm& alg, const Bytes& key);                                         // symmetric.cpp
Key   generate_key_pair(Algorithm& alg, ULONG bits);                                     // rsa.cpp / ecc.cpp

// ---- Byte helpers ------------------------------------------------------------
Bytes from_hex(std::string_view hex);
std::string to_hex(const Bytes& b, std::size_t max_bytes = 32);
Bytes bytes(std::string_view s);
bool ct_equal(const Bytes& a, const Bytes& b);

// ---- Reporter ----------------------------------------------------------------
enum class Result { Pass, Fail, Skip };
void section(const std::string& title);
void report(const std::string& name, Result r, const std::string& detail = {});
inline void expect(const std::string& name, bool ok, const std::string& detail = {}) {
    report(name, ok ? Result::Pass : Result::Fail, detail);
}
void show(const std::string& label, const Bytes& b);
int failures();
void summary();

// Run one demo, turning exceptions into FAIL / SKIP lines.
void run_guarded(const std::string& name, const std::function<void()>& fn);

}  // namespace cng

// One demo per API category, each in its own file.
void demo_rng();
void demo_hash();
void demo_hmac();
void demo_symmetric();
void demo_cmac();
void demo_kdf();
void demo_rsa();
void demo_ecc();
