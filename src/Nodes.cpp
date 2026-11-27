#include "Nodes.h"
#include <random>

namespace DisasterCore {
namespace Sensors {

namespace {
std::mt19937& engine() {
    static std::mt19937 gen(2026u);
    return gen;
}
}
double randomUniform(double lo, double hi) {
    std::uniform_real_distribution<double> d(lo, hi);
    return d(engine());
}
void seedNoise(unsigned seed) { engine().seed(seed); }

int BaseSensorNode::liveNodes_ = 0;

BaseSensorNode::BaseSensorNode(int id, const std::string& label, double threshold, double batteryPct)
    : DisasterTelemetryDevice(id, label), power_(batteryPct), threshold_(threshold),
      hardLimit_(threshold * 2.0), lastReading_(0.0), failureInjected_(false), spikePending_(false),
      pendingSpike_(0.0) {
    ++liveNodes_;
}

BaseSensorNode::~BaseSensorNode() { --liveNodes_; }

double BaseSensorNode::commitReading(double raw) {
    if (power_.depleted()) throw SensorFailureException(deviceId(), "battery depleted");
    if (failureInjected_) {
        failureInjected_ = false;
        throw SensorFailureException(deviceId(), "transducer not responding");
    }
    if (spikePending_) { spikePending_ = false; raw = pendingSpike_; }
    power_.drain(0.6);
    if (raw > hardLimit_) throw ThresholdOverflowException(raw, hardLimit_, label());
    lastReading_ = raw;
    return raw;
}

double BaseSensorNode::normalizedHazard() const {
    return clampHazard(lastReading_ / threshold_ * 60.0);
}

double SoilMoistureNode::readTelemetry() {
    saturation_ = std::min(100.0, saturation_ + 5.0 + randomUniform(-1.0, 2.0));
    return commitReading(saturation_);
}

double GeophoneNode::readTelemetry() {
    vibration_ += 2.0 + randomUniform(-0.5, 0.8);
    return commitReading(vibration_);
}

double RiverSonarGauge::readTelemetry() {
    levelM_ += 0.55 + randomUniform(-0.1, 0.25);
    return commitReading(levelM_);
}

double AutonomousHybridProbe::readTelemetry() {
    saturation_ = std::min(100.0, saturation_ + 5.0 + randomUniform(-1.0, 1.5));
    vibration_ += 1.5 + randomUniform(-0.3, 0.6);
    harvestSolar(0.8);                                     // from SolarPoweredNode
    const double hi = computeHazardIndex(SaturationVibration(saturation_, vibration_));
    const double v = commitReading(hi);
    transmit(label() + ":" + std::to_string(v));            // from WirelessLoRaTransceiver
    return v;
}

} // namespace Sensors
} // namespace DisasterCore
