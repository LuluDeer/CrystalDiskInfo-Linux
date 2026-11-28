#include <cdi/enumerate.hpp>

#include "internal.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <system_error>
#include <utility>

namespace cdi {
namespace fs = std::filesystem;
namespace {

std::string lowercase(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string detectBusKind(const std::string& name) {
    const fs::path base = fs::path("/sys/block") / name / "device";

    std::error_code ec;
    const fs::path subsystem = fs::read_symlink(base / "subsystem", ec);
    if (!ec) {
        const std::string target = lowercase(subsystem.string());
        if (target.find("usb") != std::string::npos) {
            return "usb";
        }
    }

    const std::string transport = lowercase(detail::readSysfsText((base / "transport").string()));
    if (transport.find("sas") != std::string::npos) {
        return "sas";
    }

    const std::string bus = lowercase(detail::readSysfsText((base / "bus").string()));
    if (bus.find("sas") != std::string::npos) {
        return "sas";
    }
    if (bus.find("usb") != std::string::npos) {
        return "usb";
    }

    return {};
}

} // namespace

std::vector<DeviceInfo> enumerateDevices() {
    std::vector<DeviceInfo> out;
    try {
        const fs::path root("/sys/class/block");
        if (!fs::exists(root)) {
            return out;
        }
        for (const auto& entry : fs::directory_iterator(root)) {
            const std::string name = entry.path().filename().string();

            // /sys/class/block also lists partitions; real block devices have
            // a /sys/block/<name> directory.
            std::error_code ec;
            if (!fs::exists(fs::path("/sys/block") / name, ec)) {
                continue;
            }

            DeviceInfo dev;
            dev.path = "/dev/" + name;
            const fs::path base = fs::path("/sys/block") / name / "device";
            dev.model = detail::readSysfsText((base / "model").string());
            dev.serial = detail::readSysfsText((base / "serial").string());
            dev.firmware = detail::readSysfsText((base / "fwrev").string());

            if (name.rfind("nvme", 0) == 0) {
                dev.bus = Bus::Nvme;
            } else {
                const std::string kind = detectBusKind(name);
                if (kind == "usb") {
                    dev.bus = Bus::Usb;
                } else if (kind == "sas") {
                    dev.bus = Bus::Sas;
                } else {
                    dev.bus = Bus::Sata;
                }
            }
            out.push_back(std::move(dev));
        }
    } catch (...) {
        // enumerateDevices must never throw to the caller.
    }
    return out;
}

} // namespace cdi
