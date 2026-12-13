// cng.cpp - RAII handle implementations, byte helpers and the reporter.
#include "cng.hpp"

#include <cstdio>
#include <iostream>

namespace cng {

static std::string make_msg(const char* what, NTSTATUS st) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%08lX", static_cast<unsigned long>(st));
    return std::string(what) + " failed with " + buf;
}

Error::Error(const char* what, NTSTATUS st) : std::runtime_error(make_msg(what, st)), status_(st) {}

Algorithm::Algorithm(LPCWSTR id, ULONG flags) {
    check(BCryptOpenAlgorithmProvider(&h_, id, nullptr, flags), "BCryptOpenAlgorithmProvider");
}
Algorithm::~Algorithm() {
    if (h_) BCryptCloseAlgorithmProvider(h_, 0);
}
void Algorithm::set_property(LPCWSTR name, std::wstring_view value) {
    std::wstring v(value);
    check(BCryptSetProperty(h_, name, reinterpret_cast<PUCHAR>(v.data()),
                            static_cast<ULONG>((v.size() + 1) * sizeof(wchar_t)), 0),
          "BCryptSetProperty");
}

Key::~Key() {
    if (h_) BCryptDestroyKey(h_);
}
Key& Key::operator=(Key&& o) noexcept {
    if (this != &o) {
        if (h_) BCryptDestroyKey(h_);
        h_ = o.h_;
        o.h_ = nullptr;
    }
    return *this;
}
Bytes Key::export_blob(LPCWSTR type) const {
    ULONG n = 0;
    check(BCryptExportKey(h_, nullptr, type, nullptr, 0, &n, 0), "BCryptExportKey(size)");
    Bytes out(n);
    check(BCryptExportKey(h_, nullptr, type, out.data(), n, &n, 0), "BCryptExportKey");
    out.resize(n);
    return out;
}

Bytes from_hex(std::string_view hex) {
    Bytes out;
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2)
        out.push_back(static_cast<std::uint8_t>(std::stoi(std::string(hex.substr(i, 2)), nullptr, 16)));
    return out;
}

std::string to_hex(const Bytes& b, std::size_t max_bytes) {
    static const char* d = "0123456789abcdef";
    std::string s;
    for (std::size_t i = 0; i < b.size() && i < max_bytes; ++i) {
        s += d[b[i] >> 4];
        s += d[b[i] & 15];
    }
    if (b.size() > max_bytes) s += "...";
    return s;
}

Bytes bytes(std::string_view s) { return Bytes(s.begin(), s.end()); }

bool ct_equal(const Bytes& a, const Bytes& b) {
    if (a.size() != b.size()) return false;
    std::uint8_t diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i) diff |= static_cast<std::uint8_t>(a[i] ^ b[i]);
    return diff == 0;
}

static int g_pass = 0, g_fail = 0, g_skip = 0;

void section(const std::string& title) { std::cout << "\n==== " << title << " ====\n"; }

void report(const std::string& name, Result r, const std::string& detail) {
    const char* tag = r == Result::Pass ? "PASS" : r == Result::Fail ? "FAIL" : "SKIP";
    std::printf("  [%s] %-40s %s\n", tag, name.c_str(), detail.c_str());
    (r == Result::Pass ? g_pass : r == Result::Fail ? g_fail : g_skip)++;
}

void show(const std::string& label, const Bytes& b) {
    std::printf("    %-14s%s (%zu bytes)\n", label.c_str(), to_hex(b).c_str(), b.size());
}

int failures() { return g_fail; }

void summary() {
    std::printf("\n==== Summary: %d passed, %d failed, %d skipped ====\n", g_pass, g_fail, g_skip);
}

void run_guarded(const std::string& name, const std::function<void()>& fn) {
    try {
        fn();
    } catch (const Error& e) {
        report(name, e.not_supported() ? Result::Skip : Result::Fail, e.what());
    } catch (const std::exception& e) {
        report(name, Result::Fail, e.what());
    }
}

}  // namespace cng
