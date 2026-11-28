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
    int temperature_c = -273;
    std::uint64_t power_on_hours = 0;
    std::string transport;
    std::vector<SmartAttribute> attributes;
};

} // namespace cdi

#endif // CDI_SMART_DATA_HPP
