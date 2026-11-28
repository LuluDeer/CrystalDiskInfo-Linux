#include "internal.hpp"

#include <algorithm>
#include <fstream>
#include <utility>

namespace cdi {
namespace detail {

std::string trim(const std::string& s) {
    const std::size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const std::size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

std::string readSysfsText(const std::string& path, const std::string& fallback) {
    std::ifstream f(path);
    if (!f.is_open()) {
        return fallback;
    }
    std::string line;
    if (!std::getline(f, line)) {
        return fallback;
    }
    return trim(line);
}

std::uint16_t readLe16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[1]) << 8);
}

std::uint64_t readLe64(const std::uint8_t* p) {
    std::uint64_t v = 0;
    for (int i = 7; i >= 0; --i) {
        v = (v << 8) | static_cast<std::uint64_t>(p[i]);
    }
    return v;
}

std::uint32_t nvmeNamespaceId(const std::string& path) {
    const std::string marker = "n";
    const std::size_t pos = path.find_last_of(marker);
    if (pos == std::string::npos || pos + 1 >= path.size()) {
        return 1;
    }
    std::uint32_t value = 0;
    for (std::size_t i = pos + 1; i < path.size(); ++i) {
        if (path[i] < '0' || path[i] > '9') {
            return 1;
        }
        value = value * 10 + static_cast<std::uint32_t>(path[i] - '0');
    }
    return value == 0 ? 1 : value;
}

std::string decodeIdentifyString(const unsigned char* data, std::size_t len) {
    std::string s(reinterpret_cast<const char*>(data), len);
    for (std::size_t i = 0; i + 1 < s.size(); i += 2) {
        std::swap(s[i], s[i + 1]);
    }
    // IDENTIFY padding is 0x20 (space); some devices use NUL.
    const std::size_t last = s.find_last_not_of(" \0");
    if (last == std::string::npos) {
        s.clear();
    } else {
        s.erase(last + 1);
    }
    return trim(s);
}

} // namespace detail
} // namespace cdi
