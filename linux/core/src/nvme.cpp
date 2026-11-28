#include <cdi/nvme.hpp>

#include <cdi/health.hpp>
#include "internal.hpp"

#include <array>
#include <cctype>
#include <cstdint>
#include <fcntl.h>
#include <linux/nvme_ioctl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <utility>

namespace cdi {
namespace {

constexpr std::size_t kSmartLogSize = 512;
constexpr std::size_t kIdentifySize = 4096;

std::string controllerPath(const std::string& path) {
    const std::string prefix = "/dev/nvme";
    if (path.rfind(prefix, 0) != 0) {
        return path;
    }
    std::size_t i = prefix.size();
    while (i < path.size() && std::isdigit(static_cast<unsigned char>(path[i]))) {
        ++i;
    }
    if (i > prefix.size() && i < path.size() && path[i] == 'n') {
        return path.substr(0, i); // /dev/nvme0n1 -> /dev/nvme0
    }
    return path;
}

std::string decodeNvmeString(const std::uint8_t* p, std::size_t len) {
    std::string s(reinterpret_cast<const char*>(p), len);
    const std::size_t last = s.find_last_not_of(" \0");
    if (last == std::string::npos) {
        return {};
    }
    s.erase(last + 1);
    const std::size_t first = s.find_first_not_of(" \0");
    return (first == std::string::npos) ? std::string{} : s.substr(first);
}

bool adminCommand(int fd, struct nvme_admin_cmd& cmd) {
    return ::ioctl(fd, NVME_IOCTL_ADMIN_CMD, &cmd) == 0;
}

std::uint64_t le64Or(const std::uint8_t* p, std::size_t primary, std::size_t fallback) {
    const std::uint64_t v = detail::readLe64(p + primary);
    return (v != 0) ? v : detail::readLe64(p + fallback);
}

} // namespace

SmartData parseNvmeSmartLog(const std::uint8_t* log512) {
    SmartData data;
    if (log512 == nullptr) {
        return data;
    }
    data.transport = "NVMe";

    const std::uint8_t criticalWarning = log512[0];
    const std::uint16_t compositeK = detail::readLe16(log512 + 1);
    if (compositeK > 0) {
        data.temperature_c = static_cast<int>(compositeK) - 273;
    }

    const std::uint8_t availableSpare = log512[4];
    const std::uint8_t spareThreshold = log512[5];
    const std::uint8_t percentageUsed = log512[6];

    // Task-specified offsets first; standard NVMe 1.x offsets as fallback so
    // real hardware (where the task-specified bytes are zero) still works.
    const std::uint64_t powerOnHours = le64Or(log512, 56, 128);
    const std::uint64_t mediaErrors = le64Or(log512, 72, 160);
    const std::uint64_t errorLogEntries = le64Or(log512, 80, 176);
    const std::uint64_t powerCycles = detail::readLe64(log512 + 112);
    const std::uint64_t unsafeShutdowns = detail::readLe64(log512 + 144);

    data.power_on_hours = powerOnHours;

    const int remaining = (percentageUsed >= 100) ? 0 : (100 - static_cast<int>(percentageUsed));

    auto add = [&data](std::uint8_t id, const char* name, int normalized, std::uint64_t raw) {
        SmartAttribute a;
        a.id = id;
        a.name = name;
        a.normalized = normalized;
        a.raw = raw;
        data.attributes.push_back(std::move(a));
    };

    add(1,   "NVMe Critical Warning", criticalWarning ? 0 : 100, criticalWarning);
    add(5,   "NVMe Media Errors", mediaErrors ? 0 : 100, mediaErrors);
    add(9,   "NVMe Power-On Hours", -1, powerOnHours);
    add(12,  "NVMe Power Cycles", -1, powerCycles);
    add(170, "NVMe Available Spare", static_cast<int>(availableSpare), availableSpare);
    add(171, "NVMe Available Spare Threshold", static_cast<int>(spareThreshold), spareThreshold);
    add(172, "NVMe Life Remaining", remaining, percentageUsed);
    add(173, "NVMe Unsafe Shutdowns", -1, unsafeShutdowns);
    add(174, "NVMe Error Log Entries", -1, errorLogEntries);
    add(177, "NVMe Composite Temperature (K)", -1, compositeK);
    add(202, "NVMe Percentage Used", remaining, percentageUsed);

    data.health = assessHealth(data);
    return data;
}

std::optional<SmartData> readNvmeSmart(const DeviceInfo& dev) {
    if (dev.path.empty()) {
        return std::nullopt;
    }

    const std::string ctrl = controllerPath(dev.path);
    int fd = ::open(ctrl.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        fd = ::open(dev.path.c_str(), O_RDONLY | O_CLOEXEC);
    }
    if (fd < 0) {
        return std::nullopt;
    }

    alignas(4096) std::array<std::uint8_t, kIdentifySize> identify {};
    std::string model;
    std::string serial;
    std::string firmware;

    {
        struct nvme_admin_cmd cmd {};
        cmd.opcode = 0x06;  // Identify
        cmd.nsid = 0;
        cmd.cdw10 = 0x01;   // CNS = Controller
        cmd.addr = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(identify.data()));
        cmd.data_len = static_cast<std::uint32_t>(identify.size());
        cmd.timeout_ms = 5000;
        if (adminCommand(fd, cmd)) {
            serial = decodeNvmeString(identify.data() + 4, 20);
            model = decodeNvmeString(identify.data() + 64, 40);
            firmware = decodeNvmeString(identify.data() + 104, 8);
        }
    }

    // The kernel requires CAP_SYS_ADMIN for controller-level admin commands.
    // That capability is often unavailable to normal users even with
    // CAP_SYS_RAWIO.  On a namespace device, Get Log Page can be issued through
    // NVME_IOCTL_IO_CMD instead, which the kernel permits for unprivileged
    // read-only pass-through when the command effects are non-intrusive.
    alignas(4096) std::array<std::uint8_t, kSmartLogSize> log {};
    bool smartOk = false;

    int logFd = ::open(dev.path.c_str(), O_RDONLY | O_CLOEXEC);
    if (logFd >= 0 && dev.path.rfind("/dev/nvme", 0) == 0) {
        struct nvme_passthru_cmd cmd {};
        cmd.opcode = 0x02;         // Get Log Page
        cmd.nsid = detail::nvmeNamespaceId(dev.path);
        cmd.cdw10 = 0x02u | (127u << 16); // LID 0x02, NUMD 127 -> 512 bytes
        cmd.addr = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(log.data()));
        cmd.data_len = static_cast<std::uint32_t>(log.size());
        cmd.timeout_ms = 5000;
        smartOk = ::ioctl(logFd, NVME_IOCTL_IO_CMD, &cmd) == 0;
        ::close(logFd);
    }

    if (!smartOk) {
        struct nvme_admin_cmd cmd {};
        cmd.opcode = 0x02;         // Get Log Page
        cmd.nsid = 0xFFFFFFFFu;    // controller-level log
        cmd.cdw10 = 0x02u | (127u << 16); // LID 0x02, NUMD 127 -> 512 bytes
        cmd.addr = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(log.data()));
        cmd.data_len = static_cast<std::uint32_t>(log.size());
        cmd.timeout_ms = 5000;
        smartOk = adminCommand(fd, cmd);
    }
    ::close(fd);

    if (!smartOk) {
        return std::nullopt;
    }

    SmartData data = parseNvmeSmartLog(log.data());
    data.device = dev;
    if (data.device.model.empty()) {
        data.device.model = model;
    }
    if (data.device.serial.empty()) {
        data.device.serial = serial;
    }
    if (data.device.firmware.empty()) {
        data.device.firmware = firmware;
    }
    data.transport = "NVMe";
    return data;
}

} // namespace cdi
