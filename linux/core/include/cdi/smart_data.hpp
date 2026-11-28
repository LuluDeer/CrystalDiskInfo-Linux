#ifndef CDI_SMART_DATA_HPP
#define CDI_SMART_DATA_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "device.hpp"

namespace cdi {

enum class Health { Good, Caution, Bad, Unknown };

struct SmartAttribute {
    std::uint8_t id = 0;
    std::string name;
    int normalized = -1;
    std::uint64_t raw = 0;
    Health status = Health::Unknown;
};

struct SmartData {
    DeviceInfo device;
    Health health = Health::Unknown;
    int temperature_c = -273;          // 摄氏度；-273 表示无数据
    int health_percent = -1;           // 剩余寿命百分比（NVMe 100-percentage_used）
    std::uint64_t power_on_hours = 0;
    std::uint64_t power_on_count = 0;  // NVMe Power Cycles
    std::uint64_t host_reads_bytes = 0;
    std::uint64_t host_writes_bytes = 0;
    std::uint64_t capacity_bytes = 0;  // sysfs size * 512
    int rotation_rate = -1;            // 0=SSD；-1=未知；>0=RPM
    std::string interface_name;        // "NVMe Express" / "Serial ATA"
    std::string transfer_mode;         // 如 "PCIe 3.0 x4"；未知为空
    std::string standard;              // 如 "NVMe Express 1.4"；未知为空
    std::string features;              // 如 "S.M.A.R.T., TRIM"
    std::string drive_letter;          // Linux 上对应挂载点，如 "/"
    std::string transport;
    std::vector<SmartAttribute> attributes;
};

} // namespace cdi

#endif // CDI_SMART_DATA_HPP
