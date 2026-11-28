#include "internal.hpp"

#include <algorithm>
#include <fstream>
#include <limits>
#include <sstream>
#include <utility>
#include <vector>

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
    // IDENTIFY padding is 0x20 (space); some devices use NUL. Use an explicit
    // std::string so the NUL byte is really part of the trim character set.
    const std::string padding(" \0", 2);
    const std::size_t last = s.find_last_not_of(padding);
    if (last == std::string::npos) {
        s.clear();
    } else {
        s.erase(last + 1);
    }
    return trim(s);
}

namespace {

std::string basenameOf(const std::string& path) {
    const std::size_t pos = path.find_last_of('/');
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
}

// Resolve a /dev path (including a partition such as /dev/nvme0n1p1) to the
// matching /sys/block/<name> entry. Returns empty when there is no match.
std::string blockNameFor(const std::string& devicePath) {
    std::string name = basenameOf(devicePath);
    if (name.empty()) {
        return {};
    }
    const auto exists = [](const std::string& candidate) {
        std::ifstream f("/sys/block/" + candidate + "/size");
        return f.is_open();
    };
    if (exists(name)) {
        return name;
    }
    // Partition names end with pN (nvme0n1p1, mmcblk0p1, ...).
    const std::size_t p = name.find_last_of('p');
    if (p != std::string::npos && p + 1 < name.size()) {
        const std::string base = name.substr(0, p);
        bool digits = true;
        for (std::size_t i = p + 1; i < name.size(); ++i) {
            if (name[i] < '0' || name[i] > '9') {
                digits = false;
                break;
            }
        }
        if (digits && exists(base)) {
            return base;
        }
    }
    return {};
}

// /proc/mounts and mountinfo escape spaces/tabs/backslashes as \\040, \\011, \\134.
std::string unescapeMount(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 3 < text.size() &&
            text[i + 1] >= '0' && text[i + 1] <= '7' &&
            text[i + 2] >= '0' && text[i + 2] <= '7' &&
            text[i + 3] >= '0' && text[i + 3] <= '7') {
            const unsigned value = static_cast<unsigned>((text[i + 1] - '0') * 64 +
                                                         (text[i + 2] - '0') * 8 +
                                                         (text[i + 3] - '0'));
            out.push_back(static_cast<char>(value & 0xFFu));
            i += 3;
        } else {
            out.push_back(text[i]);
        }
    }
    return out;
}

bool sourceMatches(const std::string& source, const std::string& devicePath) {
    const std::string s = unescapeMount(source);
    if (s == devicePath) {
        return true;
    }
    // A whole disk is usually mounted through a numbered partition.
    return devicePath.size() < s.size() &&
           s.compare(0, devicePath.size(), devicePath) == 0 &&
           s[devicePath.size()] == 'p';
}

std::string leadingInteger(const std::string& text) {
    std::size_t i = 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) {
        ++i;
    }
    std::string digits;
    for (; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') {
            break;
        }
        digits.push_back(text[i]);
    }
    return digits;
}

} // namespace

std::uint64_t blockCapacityBytes(const std::string& devicePath) {
    const std::string name = blockNameFor(devicePath);
    if (name.empty()) {
        return 0;
    }
    const std::string text = readSysfsText("/sys/block/" + name + "/size");
    if (text.empty()) {
        return 0;
    }
    try {
        const std::uint64_t sectors = std::stoull(text);
        if (sectors > std::numeric_limits<std::uint64_t>::max() / 512u) {
            return 0;
        }
        return sectors * 512u;
    } catch (...) {
        return 0;
    }
}

std::string mountPointFor(const std::string& devicePath) {
    if (devicePath.empty()) {
        return {};
    }

    std::string best;
    const auto consider = [&best](const std::string& rawMountPoint) {
        const std::string mountPoint = unescapeMount(rawMountPoint);
        if (mountPoint.empty()) {
            return;
        }
        // Prefer the root mount, otherwise the shortest matching path.
        if (best.empty() || mountPoint == "/" ||
            (best != "/" && mountPoint.size() < best.size())) {
            best = mountPoint;
        }
    };

    {
        std::ifstream f("/proc/self/mountinfo");
        std::string line;
        while (std::getline(f, line)) {
            std::istringstream iss(line);
            std::vector<std::string> fields;
            std::string field;
            while (iss >> field) {
                fields.push_back(field);
            }
            if (fields.size() < 8) {
                continue;
            }
            const auto dash = std::find(fields.begin() + 6, fields.end(), std::string("-"));
            if (dash == fields.end() || dash + 2 >= fields.end()) {
                continue;
            }
            // mountinfo: [4] = mount point, [dash+2] = mount source.
            if (sourceMatches(*(dash + 2), devicePath)) {
                consider(fields[4]);
            }
        }
    }
    if (!best.empty()) {
        return best;
    }

    {
        std::ifstream f("/proc/mounts");
        std::string line;
        while (std::getline(f, line)) {
            std::istringstream iss(line);
            std::string source;
            std::string mountPoint;
            if (iss >> source >> mountPoint && sourceMatches(source, devicePath)) {
                consider(mountPoint);
            }
        }
    }
    return best;
}

std::string pcieTransferMode(const std::string& devicePath) {
    const std::string name = blockNameFor(devicePath);
    if (name.empty()) {
        return {};
    }

    const std::string base = "/sys/block/" + name + "/device";
    std::string speed = readSysfsText(base + "/device/max_link_speed");
    std::string width = readSysfsText(base + "/device/max_link_width");
    if (speed.empty()) {
        speed = readSysfsText(base + "/max_link_speed");
    }
    if (width.empty()) {
        width = readSysfsText(base + "/max_link_width");
    }
    if (speed.empty() || width.empty()) {
        return {};
    }

    // max_link_speed is e.g. "8.0 GT/s PCIe"; max_link_width is e.g. "4".
    double gts = 0.0;
    try {
        gts = std::stod(speed);
    } catch (...) {
        return {};
    }
    const std::string lanes = leadingInteger(width);
    if (lanes.empty()) {
        return {};
    }

    const char* generation = nullptr;
    if (gts >= 2.0 && gts < 3.5) {
        generation = "1.1";
    } else if (gts >= 4.5 && gts < 6.5) {
        generation = "2.0";
    } else if (gts >= 7.0 && gts < 10.0) {
        generation = "3.0";
    } else if (gts >= 14.0 && gts < 20.0) {
        generation = "4.0";
    } else if (gts >= 28.0 && gts < 40.0) {
        generation = "5.0";
    } else if (gts >= 56.0 && gts < 80.0) {
        generation = "6.0";
    }
    if (generation == nullptr) {
        return {};
    }
    return std::string("PCIe ") + generation + " x" + lanes;
}

} // namespace detail
} // namespace cdi
