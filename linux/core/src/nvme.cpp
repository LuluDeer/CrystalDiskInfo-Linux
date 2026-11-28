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

// NVMe SMART/Health Information Log Page (LID 0x02) standard offsets.
constexpr std::size_t kCriticalWarningOffset = 0;
constexpr std::size_t kCompositeTempOffset = 1;
constexpr std::size_t kAvailableSpareOffset = 3;
constexpr std::size_t kSpareThresholdOffset = 4;
constexpr std::size_t kPercentageUsedOffset = 5;
constexpr std::size_t kPowerCyclesOffset = 72;
constexpr std::size_t kPowerOnHoursOffset = 80;
constexpr std::size_t kUnsafeShutdownsOffset = 88;
constexpr std::size_t kMediaErrorsOffset = 96;
constexpr std::size_t kErrorLogEntriesOffset = 104;

} // namespace

SmartData parseNvmeSmartLog(const std::uint8_t* log512) {
    SmartData data;
    if (log512 == nullptr) {
        return data;
    }
    data.transport = "NVMe";

    const std::uint8_t criticalWarning = log512[kCriticalWarningOffset];
    const std::uint16_t compositeK = detail::readLe16(log512 + kCompositeTempOffset);
    // SMART temperatures are Kelvin in a narrow real-world range. Reject
    // garbage bytes so corrupted/log-mismatch data never becomes "63945 C".
    if (compositeK >= 200 && compositeK <= 500) {
        data.temperature_c = static_cast<int>(compositeK) - 273;
    }

    const std::uint8_t availableSpare = log512[kAvailableSpareOffset];
    const std::uint8_t spareThreshold = log512[kSpareThresholdOffset];
    const std::uint8_t percentageUsed = log512[kPercentageUsedOffset];

    const std::uint64_t powerCycles = detail::readLe64(log512 + kPowerCyclesOffset);
    const std::uint64_t powerOnHours = detail::readLe64(log512 + kPowerOnHoursOffset);
    const std::uint64_t unsafeShutdowns = detail::readLe64(log512 + kUnsafeShutdownsOffset);
    const std::uint64_t mediaErrors = detail::readLe64(log512 + kMediaErrorsOffset);
    const std::uint64_t errorLogEntries = detail::readLe64(log512 + kErrorLogEntriesOffset);

    data.power_on_hours = powerOnHours;

    const int remaining = (percentageUsed >= 100) ? 0 : (100 - static_cast<int>(percentageUsed));
    const Health spareHealth = (availableSpare == 0 || availableSpare < spareThreshold)
                                 ? Health::Bad : Health::Good;
    const Health lifeHealth = (remaining <= 0) ? Health::Bad
                              : (remaining <= 15) ? Health::Caution : Health::Good;

    auto add = [&data](std::uint8_t id, const char* name, int normalized,
                       std::uint64_t raw, Health status) {
        SmartAttribute a;
        a.id = id;
        a.name = name;
        a.normalized = normalized;
        a.raw = raw;
        a.status = status;
        data.attributes.push_back(std::move(a));
    };

    add(1,   "NVMe Critical Warning", criticalWarning ? 0 : 100,
        criticalWarning, criticalWarning ? Health::Bad : Health::Good);
    add(5,   "NVMe Media Errors", mediaErrors ? 0 : 100,
        mediaErrors, mediaErrors ? Health::Bad : Health::Good);
    add(9,   "NVMe Power-On Hours", -1, powerOnHours, Health::Unknown);
    add(12,  "NVMe Power Cycles", -1, powerCycles, Health::Unknown);
    add(170, "NVMe Available Spare", static_cast<int>(availableSpare),
        availableSpare, spareHealth);
    // The threshold value is information, not a health measurement. Keep it
    // normalized=-1 so generic threshold logic cannot misreport it as Bad.
    add(171, "NVMe Available Spare Threshold", -1, spareThreshold, Health::Unknown);
    add(172, "NVMe Life Remaining", remaining, percentageUsed, lifeHealth);
    add(173, "NVMe Unsafe Shutdowns", -1, unsafeShutdowns,
        unsafeShutdowns ? Health::Caution : Health::Good);
    add(174, "NVMe Error Log Entries", -1, errorLogEntries,
        errorLogEntries ? Health::Caution : Health::Good);
    add(177, "NVMe Composite Temperature (K)", -1, compositeK, Health::Unknown);
    add(202, "NVMe Percentage Used", remaining, percentageUsed, lifeHealth);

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

    // Get Log Page is an admin command (I/O opcode 0x02 is READ, not log page).
    // Do NOT issue this through NVME_IOCTL_IO_CMD: that would read user data.
    alignas(4096) std::array<std::uint8_t, kSmartLogSize> log {};
    bool smartOk = false;
    {
        struct nvme_admin_cmd cmd {};
        cmd.opcode = 0x02;         // Get Log Page (admin opcode)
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
