#include "formatters.hpp"

#include <algorithm>
#include <locale>
#include <sstream>

namespace cdi_cli {
namespace {

std::string healthName(cdi::Health health) {
    const char* text = cdi::healthToString(health);
    return text != nullptr ? std::string(text) : std::string("Unknown");
}

std::string busName(cdi::Bus bus) {
    const char* text = cdi::busToString(bus);
    return text != nullptr ? std::string(text) : std::string("Unknown");
}

// Count UTF-8 code points without locale/facet dependencies: continuation
// bytes (10xxxxxx) do not advance the terminal cursor column.
std::size_t displayWidth(const std::string& text) {
    std::size_t width = 0;
    for (unsigned char byte : text) {
        if ((byte & 0xC0U) != 0x80U) {
            ++width;
        }
    }
    return width;
}

std::string padRight(const std::string& text, std::size_t width) {
    const std::size_t current = displayWidth(text);
    if (current >= width) {
        return text;
    }
    std::string result = text;
    result.append(width - current, ' ');
    return result;
}

} // namespace

namespace detail {

std::string jsonEscape(const std::string& value) {
    static const char hexDigits[] = "0123456789abcdef";
    std::string result;
    result.reserve(value.size() + 2);

    for (unsigned char byte : value) {
        switch (byte) {
        case '"':  result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\b': result += "\\b";  break;
        case '\f': result += "\\f";  break;
        case '\n': result += "\\n";  break;
        case '\r': result += "\\r";  break;
        case '\t': result += "\\t";  break;
        default:
            if (byte < 0x20U) {
                result += "\\u00";
                result += hexDigits[(byte >> 4U) & 0x0FU];
                result += hexDigits[byte & 0x0FU];
            } else {
                // Bytes >= 0x20 are passed through verbatim, including UTF-8.
                result += static_cast<char>(byte);
            }
            break;
        }
    }
    return result;
}

std::string csvEscape(const std::string& value) {
    const bool needsQuoting = value.find_first_of(",\"\r\n") != std::string::npos;
    if (!needsQuoting) {
        return value;
    }

    std::string result;
    result.reserve(value.size() + 2);
    result += '"';
    for (char ch : value) {
        if (ch == '"') {
            result += "\"\"";
        } else {
            result += ch;
        }
    }
    result += '"';
    return result;
}

} // namespace detail

std::string formatTable(const std::vector<cdi::SmartData>& disks, bool healthOnly) {
    if (disks.empty()) {
        return "No disks found.\n"
               "Hint: SMART needs raw device access. Try 'sudo crystaldiskinfo-cli',\n"
               "or: sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo-cli\n";
    }

    std::vector<std::string> headers = {"PATH", "MODEL", "HEALTH", "TEMP(C)"};
    if (!healthOnly) {
        headers.push_back("HOURS");
    }

    std::vector<std::vector<std::string>> rows;
    rows.reserve(disks.size() + 1);
    rows.push_back(headers);

    for (const cdi::SmartData& disk : disks) {
        std::vector<std::string> row = {
            disk.device.path,
            disk.device.model,
            healthName(disk.health),
            std::to_string(disk.temperature_c)
        };
        if (!healthOnly) {
            row.push_back(std::to_string(disk.power_on_hours));
        }
        rows.push_back(std::move(row));
    }

    std::vector<std::size_t> widths(headers.size(), 0);
    for (const std::vector<std::string>& row : rows) {
        for (std::size_t column = 0; column < widths.size(); ++column) {
            widths[column] = std::max(widths[column], displayWidth(row[column]));
        }
    }

    std::ostringstream output;
    output.imbue(std::locale::classic());
    for (const std::vector<std::string>& row : rows) {
        for (std::size_t column = 0; column < row.size(); ++column) {
            if (column != 0) {
                output << "  ";
            }
            if (column + 1 == row.size()) {
                output << row[column]; // no trailing padding on the last column
            } else {
                output << padRight(row[column], widths[column]);
            }
        }
        output << '\n';
    }
    return output.str();
}

std::string formatCsv(const std::vector<cdi::SmartData>& disks, bool healthOnly) {
    std::ostringstream output;
    output.imbue(std::locale::classic());

    if (disks.empty()) {
        output << "No disks found.\n";
        return output.str();
    }

    output << "path,model,health,temperature_c";
    if (!healthOnly) {
        output << ",power_on_hours";
    }
    output << '\n';

    for (const cdi::SmartData& disk : disks) {
        output << detail::csvEscape(disk.device.path) << ','
               << detail::csvEscape(disk.device.model) << ','
               << detail::csvEscape(healthName(disk.health)) << ','
               << detail::csvEscape(std::to_string(disk.temperature_c));
        if (!healthOnly) {
            output << ',' << detail::csvEscape(std::to_string(disk.power_on_hours));
        }
        output << '\n';
    }
    return output.str();
}

std::string formatJson(const std::vector<cdi::SmartData>& disks) {
    std::ostringstream output;
    output.imbue(std::locale::classic());

    output << "{\"schema_version\":1,\"disks\":[";
    for (std::size_t diskIndex = 0; diskIndex < disks.size(); ++diskIndex) {
        const cdi::SmartData& disk = disks[diskIndex];
        if (diskIndex != 0) {
            output << ',';
        }

        output << "{\"path\":\"" << detail::jsonEscape(disk.device.path)
               << "\",\"model\":\"" << detail::jsonEscape(disk.device.model)
               << "\",\"serial\":\"" << detail::jsonEscape(disk.device.serial)
               << "\",\"firmware\":\"" << detail::jsonEscape(disk.device.firmware)
               << "\",\"bus\":\"" << detail::jsonEscape(busName(disk.device.bus))
               << "\",\"transport\":\"" << detail::jsonEscape(disk.transport)
               << "\",\"health\":\"" << detail::jsonEscape(healthName(disk.health))
               << "\",\"temperature_c\":" << disk.temperature_c
               << ",\"health_percent\":" << disk.health_percent
               << ",\"power_on_hours\":" << disk.power_on_hours
               << ",\"power_on_count\":" << disk.power_on_count
               << ",\"host_reads_bytes\":" << disk.host_reads_bytes
               << ",\"host_writes_bytes\":" << disk.host_writes_bytes
               << ",\"capacity_bytes\":" << disk.capacity_bytes
               << ",\"rotation_rate\":" << disk.rotation_rate
               << ",\"interface_name\":\"" << detail::jsonEscape(disk.interface_name)
               << "\",\"transfer_mode\":\"" << detail::jsonEscape(disk.transfer_mode)
               << "\",\"standard\":\"" << detail::jsonEscape(disk.standard)
               << "\",\"features\":\"" << detail::jsonEscape(disk.features)
               << "\",\"drive_letter\":\"" << detail::jsonEscape(disk.drive_letter)
               << "\",\"attributes\":[";

        for (std::size_t attributeIndex = 0; attributeIndex < disk.attributes.size(); ++attributeIndex) {
            const cdi::SmartAttribute& attribute = disk.attributes[attributeIndex];
            if (attributeIndex != 0) {
                output << ',';
            }
            output << "{\"id\":" << static_cast<unsigned int>(attribute.id)
                   << ",\"name\":\"" << detail::jsonEscape(attribute.name)
                   << "\",\"normalized\":" << attribute.normalized
                   << ",\"raw\":" << attribute.raw
                   << ",\"status\":\"" << detail::jsonEscape(healthName(attribute.status))
                   << "\"}";
        }
        output << "]}";
    }
    output << "]}\n";
    return output.str();
}

} // namespace cdi_cli
