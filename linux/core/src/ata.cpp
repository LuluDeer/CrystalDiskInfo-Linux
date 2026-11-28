#include <cdi/ata.hpp>

#include <cdi/attribute_names.hpp>
#include <cdi/health.hpp>
#include "internal.hpp"

#include <array>
#include <cstdint>
#include <fcntl.h>
#include <linux/hdreg.h>
#include <scsi/sg.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <utility>

namespace cdi {
namespace {

constexpr std::size_t kSmartSectorSize = 512;

bool sgIoSmart(int fd, std::uint8_t* buffer, std::size_t len, bool use16) {
    unsigned char sense[32] = {};
    sg_io_hdr io {};
    io.interface_id = 'S';
    io.dxfer_direction = SG_DXFER_FROM_DEV;
    io.dxferp = buffer;
    io.dxfer_len = static_cast<unsigned int>(len);
    io.sbp = sense;
    io.mx_sb_len = static_cast<unsigned char>(sizeof(sense));
    io.timeout = 5000;

    if (use16) {
        unsigned char cdb[16] = {};
        cdb[0] = 0x85;  // ATA PASS-THROUGH (16)
        cdb[1] = 0x20;  // PROTOCOL = PIO data-in
        cdb[3] = 0xDA;  // FEATURES = SMART RETURN VALUES
        cdb[13] = 0xB0; // COMMAND = SMART
        io.cmdp = cdb;
        io.cmd_len = 16;
    } else {
        unsigned char cdb[12] = {};
        cdb[0] = 0xA1;  // ATA PASS-THROUGH (12)
        cdb[1] = 0x20;  // PROTOCOL = PIO data-in
        cdb[2] = 0xDA;  // FEATURES = SMART RETURN VALUES
        cdb[8] = 0xB0;  // COMMAND = SMART
        io.cmdp = cdb;
        io.cmd_len = 12;
    }

    if (::ioctl(fd, SG_IO, &io) != 0) {
        return false;
    }
    return io.status == 0 && io.host_status == 0 && io.driver_status == 0;
}

} // namespace

std::vector<SmartAttribute> parseAtaSmartValues(const std::uint8_t* sector512) {
    std::vector<SmartAttribute> attrs;
    if (sector512 == nullptr) {
        return attrs;
    }

    // byte 0-1: structure version; byte 510: 0xB5 signature.
    // Attributes start at offset 2, 12 bytes each (id, flags[2], normalized, raw[6], spare[2]).
    for (std::size_t off = 2; off + 12 <= kSmartSectorSize; off += 12) {
        const std::uint8_t* p = sector512 + off;
        const std::uint8_t id = p[0];
        if (id == 0) {
            continue;
        }

        SmartAttribute a;
        a.id = id;
        a.name = smartAttributeName(id);
        a.normalized = static_cast<int>(p[3]);

        std::uint64_t raw = 0;
        for (int i = 5; i >= 0; --i) {
            raw = (raw << 8) | static_cast<std::uint64_t>(p[4 + i]);
        }
        a.raw = raw;

        attrs.push_back(std::move(a));
    }
    return attrs;
}

std::optional<SmartData> readAtaSmart(const DeviceInfo& dev) {
    if (dev.path.empty()) {
        return std::nullopt;
    }

    const int fd = ::open(dev.path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return std::nullopt;
    }

    SmartData data;
    data.device = dev;
    data.transport = (dev.bus == Bus::Usb) ? "SAT(USB)" : "ATA/SAT";
    data.interface_name = "Serial ATA";
    data.capacity_bytes = detail::blockCapacityBytes(dev.path);
    data.drive_letter = detail::mountPointFor(dev.path);

    // IDENTIFY is best effort; non-empty sysfs values in dev take precedence.
    struct hd_driveid identify {};
    if (::ioctl(fd, HDIO_GET_IDENTITY, &identify) == 0) {
        if (data.device.model.empty()) {
            data.device.model = detail::decodeIdentifyString(identify.model, sizeof(identify.model));
        }
        if (data.device.serial.empty()) {
            data.device.serial = detail::decodeIdentifyString(identify.serial_no, sizeof(identify.serial_no));
        }
        if (data.device.firmware.empty()) {
            data.device.firmware = detail::decodeIdentifyString(identify.fw_rev, sizeof(identify.fw_rev));
        }
        // IDENTIFY word 217 = rotation rate: 1 => SSD(0), 2..0xFDFF => RPM,
        // 0 / 0xFFFF / reserved => unknown (-1).
        const std::uint16_t rotation = detail::readLe16(
            reinterpret_cast<const std::uint8_t*>(&identify) + 217 * 2);
        if (rotation == 0x0001u) {
            data.rotation_rate = 0;
        } else if (rotation >= 0x0002u && rotation <= 0xFDFFu) {
            data.rotation_rate = static_cast<int>(rotation);
        }
    }

    std::array<std::uint8_t, kSmartSectorSize> sector {};
    bool smartOk = sgIoSmart(fd, sector.data(), sector.size(), true);
    if (!smartOk) {
        sector.fill(0);
        smartOk = sgIoSmart(fd, sector.data(), sector.size(), false);
    }
    ::close(fd);

    if (!smartOk) {
        return std::nullopt;
    }

    data.attributes = parseAtaSmartValues(sector.data());

    for (const SmartAttribute& a : data.attributes) {
        switch (a.id) {
            case 9: // Power-On Hours
                data.power_on_hours = a.raw;
                break;
            case 190: // Airflow Temperature
            case 194: // Temperature Celsius (0xC2)
            {
                int t = static_cast<int>(a.raw & 0xFFu);
                if (t <= 0 && a.normalized > 0 && a.normalized <= 120) {
                    t = a.normalized;
                }
                if (t > 0 && t < 200) {
                    data.temperature_c = t;
                }
                break;
            }
            default:
                break;
        }
    }

    data.health = assessHealth(data);
    return data;
}

} // namespace cdi
