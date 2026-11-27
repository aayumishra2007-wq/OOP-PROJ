#include "Alerts.h"

namespace DisasterCore {
namespace Alerts {

AlertLevel EarlyWarningSiren::globalLevel_ = AlertLevel::Normal;
int EarlyWarningSiren::totalActivations_ = 0;

void EarlyWarningSiren::trigger(AlertLevel lvl) {
    active_ = true;
    level_ = lvl;
    ++totalActivations_;
    if (static_cast<int>(lvl) > static_cast<int>(globalLevel_)) globalLevel_ = lvl;
    std::cout << "  [SIREN #" << sirenId_ << "] " << region_ << " -> " << levelName(lvl) << '\n';
}

std::uint32_t computeChecksum(const IncidentRecord& r) {
    IncidentRecord copy = r;
    copy.checksum = 0;
    const unsigned char* p = reinterpret_cast<const unsigned char*>(&copy);
    std::uint32_t h = 2166136261u;
    for (std::size_t i = 0; i < sizeof(copy); ++i) { h ^= p[i]; h *= 16777619u; }
    return h;
}

} // namespace Alerts
} // namespace DisasterCore
