#ifndef CDI_INTERNAL_HPP
#define CDI_INTERNAL_HPP

// Internal helpers shared by cdi_core translation units. Not part of the public API.

#include <cstddef>
#include <cstdint>
#include <string>

namespace cdi {
namespace detail {

std::string trim(const std::string& s);
std::string readSysfsText(const std::string& path, const std::string& fallback = "");
std::uint16_t readLe16(const std::uint8_t* p);
std::uint64_t readLe64(const std::uint8_t* p);

// Extract the namespace id from /dev/nvme0n1 (returns 1 when absent).
std::uint32_t nvmeNamespaceId(const std::string& path);

// IDENTIFY strings are word-swapped ASCII pairs, padded with spaces/NULs.
std::string decodeIdentifyString(const unsigned char* data, std::size_t len);

// Best-effort system information helpers used to fill SmartData's Windows-aligned fields.
// All return 0 / empty string on failure; they never throw.
std::uint64_t blockCapacityBytes(const std::string& devicePath);
std::string mountPointFor(const std::string& devicePath);
std::string pcieTransferMode(const std::string& devicePath);

} // namespace detail
} // namespace cdi

#endif // CDI_INTERNAL_HPP
