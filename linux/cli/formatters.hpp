#ifndef CDI_CLI_FORMATTERS_HPP
#define CDI_CLI_FORMATTERS_HPP

#include <cdi/cdi.hpp>

#include <string>
#include <vector>

namespace cdi_cli {

// table: aligned text columns; --health-only keeps only path/model/health/temp.
std::string formatTable(const std::vector<cdi::SmartData>& disks, bool healthOnly);

// csv: RFC-4180 style quoting; --health-only keeps only path/model/health/temp.
std::string formatCsv(const std::vector<cdi::SmartData>& disks, bool healthOnly);

// json: fixed schema from PLAN.md section 6; --health-only does not alter it.
std::string formatJson(const std::vector<cdi::SmartData>& disks);

namespace detail {

// Self-contained escaping: no third-party JSON library, no locale dependency.
std::string jsonEscape(const std::string& value);
std::string csvEscape(const std::string& value);

} // namespace detail
} // namespace cdi_cli

#endif // CDI_CLI_FORMATTERS_HPP
