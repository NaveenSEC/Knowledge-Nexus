// Topic 10 - Strings, string_view, streams, std::format
// -----------------------------------------------------
// Concepts:
//   - std::string owns its characters (heap, with small-string optimisation for short text)
//   - std::string_view is a non-owning (pointer, length) view: cheap to pass, but must not
//     outlive the string it looks at
//   - find, substr, replace, starts_with/ends_with (C++20), conversions std::to_string / std::stoi
//   - std::stringstream for parsing and building text
//   - std::format (C++20): type-safe printf-style formatting   std::format("{:>8.2f}", x)
//
//   std::string s = "hello world";   string_view sv = s;  sv.substr(6) -> view of "world"
//   s:  [h e l l o _ w o r l d]            no copy, just (ptr+6, len 5)
#include "topics.hpp"

#include <algorithm>
#include <cctype>
#include <version>
#if defined(__cpp_lib_format)
#include <format>
#else
#include <cstdio>   // fallback for older compilers (e.g. GCC 12 on Raspberry Pi OS)
#endif
#include <sstream>
#include <vector>

static std::vector<std::string_view> split(std::string_view text, char sep) {
    std::vector<std::string_view> parts;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto pos = text.find(sep, start);
        if (pos == std::string_view::npos) pos = text.size();
        parts.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

void topic_10_strings_formatting() {
    using learn::sub;
    learn::title("10 Strings and formatting");

    sub("std::string operations");
    std::string s = "vehicle speed sensor";
    auto pos = s.find("speed");
    std::string word = s.substr(pos, 5);
    s.replace(pos, 5, "wheel");
    std::cout << "  found at " << pos << ", word '" << word << "', replaced: " << s << '\n';
    EXPECT(word == "speed" && s == "vehicle wheel sensor");
    EXPECT(s.starts_with("vehicle") && s.ends_with("sensor"));

    sub("upper-case with an algorithm");
    std::string up = s;
    std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    EXPECT(up == "VEHICLE WHEEL SENSOR");

    sub("string_view splitting (no copies)");
    auto fields = split("0x7E0,ECM,500kbps", ',');
    for (auto f : fields) std::cout << "  [" << f << "]";
    std::cout << '\n';
    EXPECT(fields.size() == 3 && fields[1] == "ECM");

    sub("conversions");
    int rpm = std::stoi("4200");
    std::string back = std::to_string(rpm + 100);
    EXPECT(rpm == 4200 && back == "4300");
    bool threw = false;
    try { (void)std::stoi("abc"); } catch (const std::invalid_argument&) { threw = true; }
    EXPECT(threw);

    sub("stringstream parsing");
    std::istringstream in("12 7.5 brake");
    int a = 0; double b = 0; std::string c;
    in >> a >> b >> c;
    EXPECT(a == 12 && b == 7.5 && c == "brake");

    sub("std::format");
#if defined(__cpp_lib_format)
    std::string line = std::format("|{:<6}|{:>8.2f}|{:04X}|{}|", "temp", 21.456, 255, true);
#else
    char tmp[64];
    std::snprintf(tmp, sizeof tmp, "|%-6s|%8.2f|%04X|%s|", "temp", 21.456, 255u, "true");
    std::string line = tmp;
    std::cout << "  (std::format not available in this standard library: used snprintf)\n";
#endif
    std::cout << "  " << line << '\n';
    EXPECT(line == "|temp  |   21.46|00FF|true|");
}
