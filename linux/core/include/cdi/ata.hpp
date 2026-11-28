#ifndef CDI_ATA_HPP
#define CDI_ATA_HPP

#include <cstdint>
#include <optional>
#include <vector>

#include "smart_data.hpp"

namespace cdi {

std::optional<SmartData> readAtaSmart(const DeviceInfo& dev);

// Pure parser for a 512-byte SMART RETURN VALUES sector.
std::vector<SmartAttribute> parseAtaSmartValues(const std::uint8_t* sector512);

} // namespace cdi

#endif // CDI_ATA_HPP
