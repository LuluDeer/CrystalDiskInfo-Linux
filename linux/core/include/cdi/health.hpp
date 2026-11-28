#ifndef CDI_HEALTH_HPP
#define CDI_HEALTH_HPP

#include "smart_data.hpp"

namespace cdi {

const char* healthToString(Health h);
const char* busToString(Bus b);

// Pure health assessment based on normalized values, raw counters and
// critical attributes. Unknown/missing values never produce Bad.
Health assessHealth(const SmartData& data);

} // namespace cdi

#endif // CDI_HEALTH_HPP
