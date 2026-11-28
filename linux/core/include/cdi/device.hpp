#ifndef CDI_DEVICE_HPP
#define CDI_DEVICE_HPP

#include <string>

namespace cdi {

enum class Bus { Sata, Nvme, Usb, Sas, Unknown };

struct DeviceInfo {
    std::string path;
    std::string model;
    std::string serial;
    std::string firmware;
    Bus bus = Bus::Unknown;
};

} // namespace cdi

#endif // CDI_DEVICE_HPP
