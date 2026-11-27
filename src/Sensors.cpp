#include "Sensors.h"
#include <iomanip>
#include <stdexcept>

namespace DisasterCore {
namespace Sensors {

int SensorStation::activeStations_ = 0;

// ------------------------------------------------------------ TelemetryBuffer
TelemetryBuffer::TelemetryBuffer(std::size_t capacity)
    : data_(nullptr), capacity_(capacity ? capacity : 1), count_(0) {
    data_ = new double[capacity_];
    std::fill(data_, data_ + capacity_, 0.0);
}

TelemetryBuffer::TelemetryBuffer(const double* seed, std::size_t n)
    : data_(nullptr), capacity_(n ? n : 1), count_(seed ? n : 0) {
    data_ = new double[capacity_];             // size decided at run time
    std::fill(data_, data_ + capacity_, 0.0);
    for (std::size_t i = 0; i < count_; ++i) data_[i] = seed[i];
}

TelemetryBuffer::TelemetryBuffer(const TelemetryBuffer& o)
    : data_(new double[o.capacity_]), capacity_(o.capacity_), count_(o.count_) {
    std::copy(o.data_, o.data_ + o.capacity_, data_);       // deep copy, not pointer copy
}

TelemetryBuffer& TelemetryBuffer::operator=(const TelemetryBuffer& o) {
    if (this != &o) {
        double* fresh = new double[o.capacity_];
        std::copy(o.data_, o.data_ + o.capacity_, fresh);
        delete[] data_;
        data_ = fresh;
        capacity_ = o.capacity_;
        count_ = o.count_;
    }
    return *this;
}

TelemetryBuffer::~TelemetryBuffer() { delete[] data_; }

void TelemetryBuffer::push(double v) {
    if (count_ == capacity_) {
        for (std::size_t i = 1; i < count_; ++i) data_[i - 1] = data_[i];
        --count_;
    }
    data_[count_++] = v;
}

double TelemetryBuffer::latest() const { return count_ ? data_[count_ - 1] : 0.0; }

double TelemetryBuffer::average() const {
    if (!count_) return 0.0;
    double s = 0.0;
    for (std::size_t i = 0; i < count_; ++i) s += data_[i];
    return s / static_cast<double>(count_);
}

double& TelemetryBuffer::at(std::size_t i) {
    if (i >= count_) throw std::out_of_range("TelemetryBuffer::at index out of range");
    return data_[i];
}
const double& TelemetryBuffer::at(std::size_t i) const {
    if (i >= count_) throw std::out_of_range("TelemetryBuffer::at index out of range");
    return data_[i];
}

// ------------------------------------------------------------ manipulators
int formatIndex() {
    static const int idx = std::ios_base::xalloc();
    return idx;
}
std::ostream& prettyFormat(std::ostream& os) { os.iword(formatIndex()) = 1; return os; }
std::ostream& rawFormat(std::ostream& os) { os.iword(formatIndex()) = 0; return os; }

// ------------------------------------------------------------ SensorStation
SensorStation::SensorStation()
    : id_(0), name_("Unassigned"), zone_("Unassigned"), loc_(), rainfallRate_(0.0), slopeAngle_(0.0),
      soilSaturation_(0.0), vibrationHz_(0.0), history_(16) {
    ++activeStations_;
}

SensorStation::SensorStation(int id, const std::string& name, const std::string& zone,
                             const GeoCoordinate& loc, double rain, double slope, double saturation,
                             double vibration)
    : id_(id), name_(name), zone_(zone), loc_(loc), rainfallRate_(rain), slopeAngle_(slope),
      soilSaturation_(saturation), vibrationHz_(vibration), history_(16) {
    ++activeStations_;
    history_.push(hazardIndex());
}

SensorStation::SensorStation(const SensorStation& o)
    : id_(o.id_), name_(o.name_), zone_(o.zone_), loc_(o.loc_), rainfallRate_(o.rainfallRate_),
      slopeAngle_(o.slopeAngle_), soilSaturation_(o.soilSaturation_), vibrationHz_(o.vibrationHz_),
      history_(o.history_) {
    ++activeStations_;
}

SensorStation& SensorStation::operator=(const SensorStation& o) {
    if (this != &o) {
        id_ = o.id_; name_ = o.name_; zone_ = o.zone_; loc_ = o.loc_;
        rainfallRate_ = o.rainfallRate_; slopeAngle_ = o.slopeAngle_;
        soilSaturation_ = o.soilSaturation_; vibrationHz_ = o.vibrationHz_;
        history_ = o.history_;
    }
    return *this;
}

SensorStation::~SensorStation() { --activeStations_; }

double SensorStation::hazardIndex() const {
    return computeHazardIndex(RainfallSlope(rainfallRate_, slopeAngle_),
                              SaturationVibration(soilSaturation_, vibrationHz_));
}

void SensorStation::updateReadings(double rain, double slope, double saturation, double vibration) {
    rainfallRate_ = rain; slopeAngle_ = slope; soilSaturation_ = saturation; vibrationHz_ = vibration;
    history_.push(hazardIndex());
}

std::ostream& operator<<(std::ostream& os, const SensorStation& s) {
    const std::ios::fmtflags f = os.flags();
    const std::streamsize p = os.precision();
    if (os.iword(formatIndex()) == 1) {
        os << "Station[" << s.id_ << "] " << std::left << std::setw(15) << s.name_ << std::setw(13)
           << s.zone_ << std::fixed << std::setprecision(1) << " rain=" << s.rainfallRate_
           << "mm/h slope=" << s.slopeAngle_ << " sat=" << s.soilSaturation_
           << "% vib=" << s.vibrationHz_ << "Hz  HI=" << s.hazardIndex();
    } else {   // raw, whitespace-delimited, round-trips through operator>>
        os << std::setprecision(10) << s.id_ << ' ' << s.name_ << ' ' << s.zone_ << ' '
           << s.loc_.latitude << ' ' << s.loc_.longitude << ' ' << s.loc_.elevationM << ' '
           << s.rainfallRate_ << ' ' << s.slopeAngle_ << ' ' << s.soilSaturation_ << ' '
           << s.vibrationHz_;
    }
    os.flags(f);
    os.precision(p);
    return os;
}

std::istream& operator>>(std::istream& is, SensorStation& s) {
    int id; std::string name, zone;
    double lat, lon, elev, rain, slope, sat, vib;
    if (is >> id >> name >> zone >> lat >> lon >> elev >> rain >> slope >> sat >> vib)
        s = SensorStation(id, name, zone, GeoCoordinate(lat, lon, elev), rain, slope, sat, vib);
    return is;
}

// ------------------------------------------------------------ TelemetryAuditor
void TelemetryAuditor::audit(const SensorStation& s, std::ostream& os) {
    os << "  [AUDIT] station " << s.id_ << " raw: rain=" << s.rainfallRate_ << " slope=" << s.slopeAngle_
       << " sat=" << s.soilSaturation_ << " vib=" << s.vibrationHz_
       << " | history samples=" << s.history_.size() << '\n';
}

bool TelemetryAuditor::calibrationSuspect(const SensorStation& s) {
    return s.soilSaturation_ > 100.0 || s.slopeAngle_ > 90.0 || s.rainfallRate_ < 0.0;
}

void TelemetryAuditor::validateOrThrow(const SensorStation& s) {
    if (s.soilSaturation_ > 100.0)
        throw ThresholdOverflowException(s.soilSaturation_, 100.0, s.name_ + " soil saturation");
    if (s.slopeAngle_ > 90.0)
        throw ThresholdOverflowException(s.slopeAngle_, 90.0, s.name_ + " slope angle");
}

// ------------------------------------------------------------ SensorCluster
SensorCluster SensorCluster::operator+(const SensorCluster& rhs) const {
    SensorCluster merged(zone_ + "+" + rhs.zone_);
    merged.stations_ = stations_;
    merged.stations_.insert(merged.stations_.end(), rhs.stations_.begin(), rhs.stations_.end());
    return merged;
}

double SensorCluster::meanHazard() const {
    if (stations_.empty()) return 0.0;
    double s = 0.0;
    for (std::size_t i = 0; i < stations_.size(); ++i) s += stations_[i].hazardIndex();
    return s / static_cast<double>(stations_.size());
}

const SensorStation& SensorCluster::hottestStation() const {
    if (stations_.empty()) throw std::out_of_range("empty cluster");
    const SensorStation* best = &stations_[0];
    for (std::size_t i = 1; i < stations_.size(); ++i)
        if (stations_[i] > *best) best = &stations_[i];
    return *best;
}

} // namespace Sensors
} // namespace DisasterCore
