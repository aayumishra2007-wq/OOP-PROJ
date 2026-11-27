// DisasterCore::Alerts -- sirens, incident records, functors, manipulators
#pragma once
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

namespace DisasterCore {
namespace Alerts {

enum class AlertLevel : int { Normal = 0, Advisory, Watch, Warning, Evacuate };

inline AlertLevel levelFromHazard(double h) {
    if (h < 25.0) return AlertLevel::Normal;
    if (h < 45.0) return AlertLevel::Advisory;
    if (h < 65.0) return AlertLevel::Watch;
    if (h < 80.0) return AlertLevel::Warning;
    return AlertLevel::Evacuate;
}
inline const char* levelName(AlertLevel l) {
    switch (l) {
        case AlertLevel::Normal:   return "NORMAL";
        case AlertLevel::Advisory: return "ADVISORY";
        case AlertLevel::Watch:    return "WATCH";
        case AlertLevel::Warning:  return "WARNING";
        case AlertLevel::Evacuate: return "EVACUATE";
    }
    return "UNKNOWN";
}
inline std::ostream& operator<<(std::ostream& os, AlertLevel l) { return os << levelName(l); }

// Fixed-size POD so it can be written to disk with std::fstream::write (no padding: 120 bytes)
struct IncidentRecord {
    double hazardIndex;
    std::int64_t timestamp;
    std::uint32_t incidentId;
    std::int32_t stationId;
    std::int32_t level;
    std::uint32_t checksum;
    char zone[24];
    char description[64];
};
std::uint32_t computeChecksum(const IncidentRecord& r);   // FNV-1a over all bytes except checksum

// ---- custom stream manipulators for tabular alert dispatch ----
struct RuleLine { int width; char ch; };
inline RuleLine ruleLine(int width, char ch = '-') { RuleLine r = {width, ch}; return r; }
inline std::ostream& operator<<(std::ostream& os, const RuleLine& r) {
    return os << std::string(static_cast<std::size_t>(r.width), r.ch) << '\n';
}
inline std::ostream& alertTableHeader(std::ostream& os) {
    const std::ios::fmtflags f = os.flags();
    os << std::left << std::setw(8) << "INC-ID" << std::setw(9) << "STATION" << std::setw(14) << "ZONE"
       << std::setw(11) << "LEVEL" << std::right << std::setw(8) << "HAZARD" << "  " << std::left
       << "DESCRIPTION\n" << ruleLine(78);
    os.flags(f);
    return os;
}
inline std::ostream& alertTableFooter(std::ostream& os) { return os << ruleLine(78); }

inline std::ostream& operator<<(std::ostream& os, const IncidentRecord& r) {
    const std::ios::fmtflags f = os.flags();
    os << std::left << std::setw(8) << r.incidentId << std::setw(9) << r.stationId << std::setw(14)
       << r.zone << std::setw(11) << levelName(static_cast<AlertLevel>(r.level)) << std::right
       << std::setw(8) << std::fixed << std::setprecision(1) << r.hazardIndex << "  " << r.description;
    os.flags(f);
    return os;
}

// ---- functors for priority-based evacuation routing ----
struct EvacuationPriorityComparator {
    bool operator()(const IncidentRecord& a, const IncidentRecord& b) const {
        if (a.level != b.level) return a.level > b.level;               // most severe first
        if (a.hazardIndex != b.hazardIndex) return a.hazardIndex > b.hazardIndex;
        return a.incidentId < b.incidentId;
    }
};

class EvacuationRouter {
    std::map<std::string, int>& dispatchCount_;
    std::ostream& os_;
public:
    EvacuationRouter(std::map<std::string, int>& counts, std::ostream& os)
        : dispatchCount_(counts), os_(os) {}
    void operator()(const IncidentRecord& r) {
        if (r.level < static_cast<int>(AlertLevel::Warning)) return;      // only Warning+ gets a route
        const int n = ++dispatchCount_[r.zone];
        os_ << "  -> " << levelName(static_cast<AlertLevel>(r.level)) << " #" << r.incidentId << ": "
            << r.zone << " residents to Relief Camp " << r.zone << "-" << n << " via downslope road\n";
    }
};

// ---- sirens: static members track global emergency level across all instances ----
class EarlyWarningSiren {
    int sirenId_;
    std::string region_;
    bool active_;
    AlertLevel level_;
    static AlertLevel globalLevel_;
    static int totalActivations_;
public:
    EarlyWarningSiren(int id, const std::string& region)
        : sirenId_(id), region_(region), active_(false), level_(AlertLevel::Normal) {}
    void trigger(AlertLevel lvl);
    void silence() { active_ = false; level_ = AlertLevel::Normal; }
    bool active() const { return active_; }
    AlertLevel level() const { return level_; }
    const std::string& region() const { return region_; }
    static AlertLevel globalAlertLevel() { return globalLevel_; }
    static int totalActivations() { return totalActivations_; }
    static void resetGlobal() { globalLevel_ = AlertLevel::Normal; totalActivations_ = 0; }
};

} // namespace Alerts
} // namespace DisasterCore
