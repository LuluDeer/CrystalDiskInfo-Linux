#include <cdi/collect.hpp>

#include <cdi/ata.hpp>
#include <cdi/enumerate.hpp>
#include <cdi/nvme.hpp>

#include <utility>

namespace cdi {

std::vector<SmartData> collectAll() {
    std::vector<SmartData> result;
    const std::vector<DeviceInfo> devices = enumerateDevices();
    for (const DeviceInfo& dev : devices) {
        std::optional<SmartData> data;
        try {
            if (dev.bus == Bus::Nvme) {
                data = readNvmeSmart(dev);
            } else {
                data = readAtaSmart(dev);
            }
        } catch (...) {
            // A single bad device must not abort the whole collection.
            continue;
        }
        if (data) {
            result.push_back(std::move(*data));
        }
    }
    return result;
}

} // namespace cdi
