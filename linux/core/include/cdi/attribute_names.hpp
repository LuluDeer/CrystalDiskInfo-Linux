#ifndef CDI_ATTRIBUTE_NAMES_HPP
#define CDI_ATTRIBUTE_NAMES_HPP

#include <cstdint>
#include <string>

namespace cdi {

// Common SMART attribute ID -> generic English name.
// Unknown IDs yield "Unknown-<id>". Pure data table, no MFC/CString code.
std::string smartAttributeName(std::uint8_t id);

} // namespace cdi

#endif // CDI_ATTRIBUTE_NAMES_HPP
