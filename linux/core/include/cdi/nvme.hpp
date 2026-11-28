#ifndef CDI_NVME_HPP
#define CDI_NVME_HPP

#include <cstdint>
#include <optional>

#include "smart_data.hpp"

namespace cdi {

std::optional<SmartData> readNvmeSmart(const DeviceInfo& dev);

// Pure parser for a 512-byte NVMe SMART/Health Information log page (LID 0x02).
SmartData parseNvmeSmartLog(const std::uint8_t* log512);

} // namespace cdi

#endif // CDI_NVME_HPP
