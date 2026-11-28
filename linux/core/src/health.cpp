#include <cdi/health.hpp>

namespace cdi {

const char* healthToString(Health h) {
    switch (h) {
        case Health::Good:    return "Good";
        case Health::Caution: return "Caution";
        case Health::Bad:     return "Bad";
        case Health::Unknown: return "Unknown";
    }
    return "Unknown";
}

const char* busToString(Bus b) {
    switch (b) {
        case Bus::Sata:    return "SATA";
        case Bus::Nvme:    return "NVMe";
        case Bus::Usb:     return "USB";
        case Bus::Sas:     return "SAS";
        case Bus::Unknown: return "Unknown";
    }
    return "Unknown";
}

namespace {

int rank(Health h) {
    switch (h) {
        case Health::Unknown: return 0;
        case Health::Good:    return 1;
        case Health::Caution: return 2;
        case Health::Bad:     return 3;
    }
    return 0;
}

Health worse(Health a, Health b) {
    return (rank(a) >= rank(b)) ? a : b;
}

int defaultThreshold(std::uint8_t id) {
    switch (id) {
        case 5:   // Reallocated Sectors Count
        case 197: // Current Pending Sector
        case 198: // Offline Uncorrectable
        case 187: // Reported Uncorrectable
        case 188: // Command Timeout
            return 10;
        case 1:   // Raw Read Error Rate
        case 7:   // Seek Error Rate
        case 9:   // Power-On Hours (counter, normalized not meaningful)
        case 12:  // Power Cycle Count
            return 0;
        default:
            return 10;
    }
}

bool isCritical(std::uint8_t id) {
    return id == 5 || id == 197 || id == 198 || id == 187;
}

Health computeFromValues(const SmartData& data) {
    if (data.attributes.empty()) {
        return Health::Unknown;
    }

    bool anyKnown = false;
    bool caution = false;

    for (const SmartAttribute& a : data.attributes) {
        // NVMe critical warning: any non-zero bit signals degradation/failure.
        if (a.name.find("Critical Warning") != std::string::npos && a.raw != 0) {
            return Health::Bad;
        }

        // Life remaining attributes: normalized is 0..100 remaining percent.
        if ((a.id == 172 || a.id == 202) && a.normalized >= 0) {
            anyKnown = true;
            if (a.normalized <= 0) {
                return Health::Bad;
            }
            if (a.normalized <= 15) {
                caution = true;
            }
            continue;
        }

        // Missing/unknown normalized value must never be treated as failure.
        if (a.normalized < 0) {
            continue;
        }
        anyKnown = true;

        const int threshold = defaultThreshold(a.id);
        if (a.normalized <= threshold) {
            if (isCritical(a.id) || a.raw > 0) {
                return Health::Bad;
            }
            caution = true;
        } else if (a.normalized <= threshold + 20) {
            caution = true;
        } else if (isCritical(a.id) && a.raw > 0 && a.normalized < 50) {
            caution = true;
        }
    }

    if (caution) {
        return Health::Caution;
    }
    if (anyKnown) {
        return Health::Good;
    }
    return Health::Unknown;
}

} // namespace

Health assessHealth(const SmartData& data) {
    Health result = computeFromValues(data);

    // Explicit per-attribute status also participates: the worst state wins.
    for (const SmartAttribute& a : data.attributes) {
        if (a.status != Health::Unknown) {
            result = worse(result, a.status);
        }
    }
    if (data.health != Health::Unknown) {
        result = worse(result, data.health);
    }

    // Unknown devices with no attributes stay Unknown.
    if (data.attributes.empty() && data.health == Health::Unknown) {
        return Health::Unknown;
    }
    return result;
}

} // namespace cdi
