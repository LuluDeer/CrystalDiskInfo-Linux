#include <cdi/nvme.hpp>

#include <cdi/health.hpp>
#include "internal.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <fcntl.h>
#include <limits>
#include <linux/nvme_ioctl.h>
#include <string>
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
    const std::string padding(" \0", 2);
    const std::size_t last = s.find_last_not_of(padding);
    if (last == std::string::npos) {
        return {};
    }
    s.erase(last + 1);
    const std::size_t first = s.find_first_not_of(padding);
    return (first == std::string::npos) ? std::string{} : s.substr(first);
}

bool adminCommand(int fd, struct nvme_admin_cmd& cmd) {
    return ::ioctl(fd, NVME_IOCTL_ADMIN_CMD, &cmd) == 0;
}

// NVMe SMART/Health Information Log Page (LID 0x02) standard offsets.
// First six bytes are single-byte fields; NVMe 1.2+ 64-bit counters are
// 128-bit fields with a 16-byte stride. Only the low 64 bits are used here
// (matching nvme-cli on real devices); the high 64 bits are ignored.
constexpr std::size_t kCriticalWarningOffset = 0;
constexpr std::size_t kCompositeTempOffset = 1;
constexpr std::size_t kAvailableSpareOffset = 3;
constexpr std::size_t kSpareThresholdOffset = 4;
constexpr std::size_t kPercentageUsedOffset = 5;
constexpr std::size_t kDataUnitsReadOffset = 32;
constexpr std::size_t kDataUnitsWrittenOffset = 48;
constexpr std::size_t kHostReadCommandsOffset = 64;
constexpr std::size_t kHostWriteCommandsOffset = 80;
constexpr std::size_t kControllerBusyTimeOffset = 96;
constexpr std::size_t kPowerCyclesOffset = 112;
constexpr std::size_t kPowerOnHoursOffset = 128;
constexpr std::size_t kUnsafeShutdownsOffset = 144;
constexpr std::size_t kMediaErrorsOffset = 160;
constexpr std::size_t kErrorLogEntriesOffset = 176;

constexpr std::uint64_t kBytesPerDataUnit = 512000ULL;

// Identify Controller: NVM Version (VER) bytes 80..83 is a 32-bit value:
// bits 31..16 major, 15..8 minor, 7..0 tertiary. Real hardware reports
// 00 03 01 00 for 1.3.0, not the ASCII text "1.3.0".
std::string decodeNvmVersion(const std::uint8_t* identify) {
    const std::uint32_t ver = static_cast<std::uint32_t>(identify[80])
                            | (static_cast<std::uint32_t>(identify[81]) << 8U)
                            | (static_cast<std::uint32_t>(identify[82]) << 16U)
                            | (static_cast<std::uint32_t>(identify[83]) << 24U);
    const unsigned major = (ver >> 16U) & 0xFFFFU;
    const unsigned minor = (ver >> 8U) & 0xFFU;
    if (major == 0 && minor == 0) {
        return {};
    }
    return std::to_string(major) + "." + std::to_string(minor);
}

std::uint64_t dataUnitsToBytes(std::uint64_t units) {
    constexpr std::uint64_t kMax = std::numeric_limits<std::uint64_t>::max();
    if (units > kMax / kBytesPerDataUnit) {
        return kMax;
    }
    return units * kBytesPerDataUnit;
}

} // namespace

SmartData parseNvmeSmartLog(const std::uint8_t* log512) {
    SmartData data;
    if (log512 == nullptr) {
        return data;
    }
    data.transport = "NVMe";
    data.interface_name = "NVMe Express";
    data.rotation_rate = 0;
    data.features = "S.M.A.R.T., TRIM, Volatile Write Cache";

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

    const std::uint64_t dataUnitsRead = detail::readLe64(log512 + kDataUnitsReadOffset);
    const std::uint64_t dataUnitsWritten = detail::readLe64(log512 + kDataUnitsWrittenOffset);
    const std::uint64_t hostReadCommands = detail::readLe64(log512 + kHostReadCommandsOffset);
    const std::uint64_t hostWriteCommands = detail::readLe64(log512 + kHostWriteCommandsOffset);
    const std::uint64_t controllerBusyTime = detail::readLe64(log512 + kControllerBusyTimeOffset);
    const std::uint64_t powerCycles = detail::readLe64(log512 + kPowerCyclesOffset);
    const std::uint64_t powerOnHours = detail::readLe64(log512 + kPowerOnHoursOffset);
    const std::uint64_t unsafeShutdowns = detail::readLe64(log512 + kUnsafeShutdownsOffset);
    const std::uint64_t mediaErrors = detail::readLe64(log512 + kMediaErrorsOffset);
    const std::uint64_t errorLogEntries = detail::readLe64(log512 + kErrorLogEntriesOffset);

    // Windows-aligned top-level fields.
    data.power_on_hours = powerOnHours;
    data.power_on_count = powerCycles;
    data.host_reads_bytes = dataUnitsToBytes(dataUnitsRead);
    data.host_writes_bytes = dataUnitsToBytes(dataUnitsWritten);
    data.health_percent = std::max(0, 100 - static_cast<int>(percentageUsed));

    const Health spareHealth = (availableSpare == 0) ? Health::Bad
                               : (availableSpare < spareThreshold) ? Health::Caution
                               : Health::Good;
    const Health lifeHealth = (percentageUsed >= 100) ? Health::Bad
                              : (percentageUsed >= 85) ? Health::Caution
                              : Health::Good;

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

    // Official Windows CrystalDiskInfo IDs 0x01..0x0F; raw values stay intact
    // so the GUI can render them in hexadecimal.
    add(0x01, "Critical Warning", criticalWarning ? 0 : 100,
        criticalWarning, criticalWarning ? Health::Bad : Health::Good);
    add(0x02, "Composite Temperature", -1, compositeK, Health::Unknown);
    add(0x03, "Available Spare", static_cast<int>(availableSpare),
        availableSpare, spareHealth);
    // Threshold is information, not a health measurement.
    add(0x04, "Available Spare Threshold", -1, spareThreshold, Health::Unknown);
    add(0x05, "Percentage Used", static_cast<int>(percentageUsed),
        percentageUsed, lifeHealth);
    add(0x06, "Data Units Read", -1, dataUnitsRead, Health::Unknown);
    add(0x07, "Data Units Written", -1, dataUnitsWritten, Health::Unknown);
    add(0x08, "Host Read Commands", -1, hostReadCommands, Health::Unknown);
    add(0x09, "Host Write Commands", -1, hostWriteCommands, Health::Unknown);
    add(0x0A, "Controller Busy Time", -1, controllerBusyTime, Health::Unknown);
    add(0x0B, "Power Cycles", -1, powerCycles, Health::Unknown);
    add(0x0C, "Power-On Hours", -1, powerOnHours, Health::Unknown);
    // Informational counters only. They do not indicate current media health.
    add(0x0D, "Unsafe Shutdowns", -1, unsafeShutdowns, Health::Unknown);
    add(0x0E, "Media and Data Integrity Errors", -1, mediaErrors,
        mediaErrors ? Health::Bad : Health::Good);
    add(0x0F, "Error Information Log Entries", -1, errorLogEntries, Health::Unknown);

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
    std::string nvmVersion;

    {
        struct nvme_admin_cmd cmd {};
        cmd.opcode = 0x06;  // Identify
        cmd.nsid = 0;
        cmd.cdw10 = 0x01;   // CNS = Controller
        cmd.addr = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(identify.data()));
        cmd.data_len = static_cast<std::uint32_t>(identify.size());
        cmd.timeout_ms = 5000;
        if (adminCommand(fd, cmd)) {
            // Identify Controller: SN bytes 4..23, MN bytes 24..63,
            // FR bytes 64..71, VER bytes 80..83.
            serial = decodeNvmeString(identify.data() + 4, 20);
            model = decodeNvmeString(identify.data() + 24, 40);
            firmware = decodeNvmeString(identify.data() + 64, 8);
            nvmVersion = decodeNvmVersion(identify.data());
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
    if (!nvmVersion.empty()) {
        data.standard = "NVMe Express " + nvmVersion;
    }
    data.transfer_mode = detail::pcieTransferMode(dev.path);
    data.capacity_bytes = detail::blockCapacityBytes(dev.path);
    data.drive_letter = detail::mountPointFor(dev.path);
    data.transport = "NVMe";
    return data;
}

} // namespace cdi
