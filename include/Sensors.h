// DisasterCore::Sensors  -- Units I & II
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>
#include "Exceptions.h"

namespace DisasterCore {
namespace Sensors {

// ---------------------------------------------------------------- Unit I
struct GeoCoordinate {
    double latitude, longitude, elevationM;
    GeoCoordinate(double lat = 0.0, double lon = 0.0, double elev = 0.0)
        : latitude(lat), longitude(lon), elevationM(elev) {}
};

struct TelemetryState {
    double sum, peak;
    std::size_t samples;
    TelemetryState() : sum(0.0), peak(0.0), samples(0) {}
};

// Strong parameter types so computeHazardIndex() can be overloaded for
// "rain + slope" vs "saturation + vibration" even though both are (double,double).
struct RainfallSlope {
    double rainMmHr, slopeDeg;
    RainfallSlope(double r, double s) : rainMmHr(r), slopeDeg(s) {}
};
struct SaturationVibration {
    double saturationPct, vibrationHz;
    SaturationVibration(double s, double v) : saturationPct(s), vibrationHz(v) {}
};

// inline functions for real-time risk indexing (0..100)
inline double clampHazard(double v) { return v < 0.0 ? 0.0 : (v > 100.0 ? 100.0 : v); }

inline double computeHazardIndex(const RainfallSlope& p) {
    const double rad = p.slopeDeg * 3.14159265358979323846 / 180.0;
    return clampHazard(0.5 * p.rainMmHr * (0.3 + 0.7 * std::sin(rad)));
}
inline double computeHazardIndex(const SaturationVibration& p) {
    return clampHazard(0.7 * p.saturationPct + 1.2 * p.vibrationHz);
}
inline double computeHazardIndex(const RainfallSlope& a, const SaturationVibration& b) {
    return std::max(computeHazardIndex(a), computeHazardIndex(b));
}

// call by reference: mutate caller's object in place, no copies
inline void transformGeo(GeoCoordinate& c, double dLat, double dLon, double dElev = 0.0) {
    c.latitude += dLat;
    c.longitude += dLon;
    c.elevationM += dElev;
}
// return by reference: allows chaining  accumulate(accumulate(s, a), b)
inline TelemetryState& accumulate(TelemetryState& s, double v) {
    s.sum += v;
    ++s.samples;
    if (v > s.peak) s.peak = v;
    return s;
}
// return by reference to a member: usable as an lvalue  (peakOf(s) = 0;)
inline double& peakOf(TelemetryState& s) { return s.peak; }

// ---------------------------------------------------------------- Unit II
// Dynamic telemetry buffer: parameterized ctor, dynamic ctor, deep copy, destructor.
class TelemetryBuffer {
    double* data_;
    std::size_t capacity_;
    std::size_t count_;
public:
    explicit TelemetryBuffer(std::size_t capacity = 8);              // parameterized
    TelemetryBuffer(const double* seed, std::size_t n);              // dynamic constructor
    TelemetryBuffer(const TelemetryBuffer& other);                   // deep copy
    TelemetryBuffer& operator=(const TelemetryBuffer& other);
    ~TelemetryBuffer();

    void push(double v);                    // drops oldest when full
    double latest() const;
    double average() const;
    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    double& at(std::size_t i);              // return by reference
    const double& at(std::size_t i) const;
};

// 4th overload of computeHazardIndex: smoothed hazard from a history buffer
inline double computeHazardIndex(const TelemetryBuffer& b) {
    return clampHazard(0.6 * b.latest() + 0.4 * b.average());
}

// stream-format manipulators for SensorStation (console = pretty, file = raw)
int formatIndex();
std::ostream& prettyFormat(std::ostream& os);
std::ostream& rawFormat(std::ostream& os);

class TelemetryAuditor;

class SensorStation {
    int id_;
    std::string name_;
    std::string zone_;
    GeoCoordinate loc_;
    double rainfallRate_, slopeAngle_, soilSaturation_, vibrationHz_;   // raw private metrics
    TelemetryBuffer history_;
    static int activeStations_;                                         // network-wide count

    friend class TelemetryAuditor;
    friend std::ostream& operator<<(std::ostream&, const SensorStation&);
    friend std::istream& operator>>(std::istream&, SensorStation&);
public:
    SensorStation();
    SensorStation(int id, const std::string& name, const std::string& zone, const GeoCoordinate& loc,
                  double rain, double slope, double saturation, double vibration);
    SensorStation(const SensorStation& other);
    SensorStation& operator=(const SensorStation& other);
    ~SensorStation();

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& zone() const { return zone_; }
    double hazardIndex() const;
    void updateReadings(double rain, double slope, double saturation, double vibration);
    GeoCoordinate& location() { return loc_; }                  // return by reference
    const GeoCoordinate& location() const { return loc_; }
    const TelemetryBuffer& history() const { return history_; }

    bool operator>(const SensorStation& other) const { return hazardIndex() > other.hazardIndex(); }
    static int activeStations() { return activeStations_; }
};

std::ostream& operator<<(std::ostream& os, const SensorStation& s);
std::istream& operator>>(std::istream& is, SensorStation& s);

// friend class: reads private metrics with no public getters
class TelemetryAuditor {
public:
    static void audit(const SensorStation& s, std::ostream& os);
    static bool calibrationSuspect(const SensorStation& s);
    static void validateOrThrow(const SensorStation& s);   // throws ThresholdOverflowException
};

// A group of stations; operator+ aggregates clusters into a regional zone vector
class SensorCluster {
    std::string zone_;
    std::vector<SensorStation> stations_;
public:
    explicit SensorCluster(const std::string& zone = "Unassigned") : zone_(zone) {}
    void add(const SensorStation& s) { stations_.push_back(s); }
    SensorCluster operator+(const SensorCluster& rhs) const;
    const std::string& zone() const { return zone_; }
    std::size_t size() const { return stations_.size(); }
    const std::vector<SensorStation>& stations() const { return stations_; }
    double meanHazard() const;
    const SensorStation& hottestStation() const;
};

} // namespace Sensors
} // namespace DisasterCore
