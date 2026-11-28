#pragma once

// 合成 SMART 字节流 fixtures：不依赖真实硬件、不需要 root。
// ATA  : 512 字节 SMART values 扇区（version / 12 字节属性项 / 0xB5 签名 / checksum）。
// NVMe : 512 字节 SMART/Health log page（critical warning / 温度 / POH / media errors / error log entries）。

#include <array>
#include <cstdint>
#include <initializer_list>

namespace cdi_fixtures {

using Sector = std::array<std::uint8_t, 512>;

struct AtaAttributeInput {
    std::uint8_t id;
    int normalized;
    std::uint64_t raw;
};

struct NvmeLogInput {
    std::uint8_t critical_warning = 0;
    std::uint16_t temperature_k = 0;      // 开尔文
    std::uint64_t power_on_hours = 0;
    std::uint64_t media_errors = 0;
    std::uint64_t error_log_entries = 0;
};

inline void writeLe(std::uint8_t* dst, std::uint64_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) {
        dst[i] = static_cast<std::uint8_t>((value >> (8 * i)) & 0xFFu);
    }
}

// 构造 512 字节 ATA SMART values 扇区。
// 布局：byte0-1 = version；offset 2 起每 12 字节一项：
//   +0 id, +1..2 flags, +3 normalized, +4..9 raw6(LE), +10..11 reserved；
// offset 510 = 0xB5；offset 511 = checksum，使 512 字节和为 0 (mod 256)。
inline Sector buildAtaSector(std::initializer_list<AtaAttributeInput> attrs,
                             std::uint16_t version = 0x0001u) {
    Sector sector{};
    writeLe(sector.data(), version, 2);

    std::size_t offset = 2;
    for (const auto& a : attrs) {
        if (offset + 12 > 510) {
            break; // 扇区容量上限，最多 42 项；不越界写 signature/checksum。
        }
        sector[offset + 0] = a.id;
        writeLe(sector.data() + offset + 1, 0x0000u, 2); // flags
        sector[offset + 3] = static_cast<std::uint8_t>(a.normalized);
        writeLe(sector.data() + offset + 4, a.raw, 6);   // raw6 小端
        sector[offset + 10] = 0;
        sector[offset + 11] = 0;
        offset += 12;
    }

    sector[510] = 0xB5u;
    std::uint8_t sum = 0;
    for (std::size_t i = 0; i < 511; ++i) {
        sum = static_cast<std::uint8_t>(sum + sector[i]);
    }
    sector[511] = static_cast<std::uint8_t>(0u - sum);
    return sector;
}

// 构造 512 字节 NVMe SMART/Health Information log page。
// 布局：byte0 critical warning；byte1-2 temperature(K, LE)；
// bytes56-63 power_on_hours(LE)；bytes72-79 media_errors(LE)；
// bytes80-87 error_log_entries(LE)。
inline Sector buildNvmeLog(const NvmeLogInput& in) {
    Sector log{};
    log[0] = in.critical_warning;
    writeLe(log.data() + 1, in.temperature_k, 2);
    writeLe(log.data() + 56, in.power_on_hours, 8);
    writeLe(log.data() + 72, in.media_errors, 8);
    writeLe(log.data() + 80, in.error_log_entries, 8);
    return log;
}

inline Sector buildNvmeLog(std::uint8_t critical_warning,
                           std::uint16_t temperature_k,
                           std::uint64_t power_on_hours,
                           std::uint64_t media_errors = 0,
                           std::uint64_t error_log_entries = 0) {
    return buildNvmeLog(NvmeLogInput{critical_warning, temperature_k,
                                     power_on_hours, media_errors,
                                     error_log_entries});
}

} // namespace cdi_fixtures
