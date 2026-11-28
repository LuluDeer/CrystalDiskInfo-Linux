#include <cdi/attribute_names.hpp>

#include <cstddef>

namespace cdi {
namespace {

struct NameEntry {
    std::uint8_t id;
    const char* name;
};

// Generic SMART attribute names. Derived from the common ID mapping used by
// upstream CrystalDiskInfo (AtaSmart.cpp / AtaSmart.h) as pure data only.
const NameEntry kNames[] = {
    {1,   "Raw Read Error Rate"},
    {2,   "Throughput Performance"},
    {3,   "Spin-Up Time"},
    {4,   "Start/Stop Count"},
    {5,   "Reallocated Sectors Count"},
    {6,   "Read Channel Margin"},
    {7,   "Seek Error Rate"},
    {8,   "Seek Time Performance"},
    {9,   "Power-On Hours"},
    {10,  "Spin Retry Count"},
    {11,  "Calibration Retry Count"},
    {12,  "Power Cycle Count"},
    {13,  "Soft Read Error Rate"},
    {22,  "Current Helium Level"},
    {100, "Erase/Bad Block Count"},
    {101, "Unknown-101"},
    {102, "Unknown-102"},
    {103, "Unknown-103"},
    {170, "Available Reserved Space"},
    {171, "Program Fail Count"},
    {172, "Erase Fail Count"},
    {173, "Wear Leveling Count"},
    {174, "Unexpected Power Loss Count"},
    {175, "Program Fail Count (Chip)"},
    {176, "Erase Fail Count (Chip)"},
    {177, "Wear Range Delta"},
    {178, "Used Reserved Block Count"},
    {179, "Unused Reserved Block Count"},
    {180, "Unused Reserved Block Count (Total)"},
    {181, "Program Fail Count (Total)"},
    {182, "Erase Fail Count (Total)"},
    {183, "SATA Downshift Error Count"},
    {184, "End-to-End Error"},
    {185, "Head Stability"},
    {186, "Induced Op-Vibration Detection"},
    {187, "Reported Uncorrectable"},
    {188, "Command Timeout"},
    {189, "High Fly Writes"},
    {190, "Airflow Temperature"},
    {191, "G-sense Error Rate"},
    {192, "Power-Off Retract Count"},
    {193, "Load/Unload Cycle Count"},
    {194, "Temperature Celsius"},
    {195, "Hardware ECC Recovered"},
    {196, "Reallocation Event Count"},
    {197, "Current Pending Sector"},
    {198, "Offline Uncorrectable"},
    {199, "UDMA CRC Error"},
    {200, "Write Error Rate"},
    {201, "Soft Read Error Rate"},
    {202, "Percent Lifetime Remaining"},
    {203, "Run Out Cancel"},
    {204, "Soft ECC Correction"},
    {205, "Thermal Asperity Rate"},
    {206, "Flying Height"},
    {207, "Spin High Current"},
    {208, "Buzz Off"},
    {209, "Online Seek Error Rate"},
    {210, "Offline Seek Performance"},
    {211, "Vibration During Write"},
    {212, "Shock During Write"},
    {220, "Disk Shift"},
    {221, "G-Sense Error Rate"},
    {222, "Loaded Hours"},
    {223, "Load/Unload Retry Count"},
    {224, "Load Friction"},
    {225, "Load/Unload Cycle Count"},
    {226, "Load 'In'-time"},
    {227, "Torque Amplification Count"},
    {228, "Power-Off Retract Cycle"},
    {230, "Drive Life Protection Status"},
    {231, "SSD Life Left"},
    {232, "Available Reserved Space"},
    {233, "Media Wearout Indicator"},
    {234, "Average Erase Count"},
    {235, "POR Recovery Count"},
    {240, "Head Flying Hours"},
    {241, "Total LBAs Written"},
    {242, "Total LBAs Read"},
    {250, "Read Error Retry Rate"},
};

constexpr std::size_t kNameCount = sizeof(kNames) / sizeof(kNames[0]);

} // namespace

std::string smartAttributeName(std::uint8_t id) {
    for (std::size_t i = 0; i < kNameCount; ++i) {
        if (kNames[i].id == id) {
            return kNames[i].name;
        }
    }
    return "Unknown-" + std::to_string(static_cast<unsigned int>(id));
}

} // namespace cdi
