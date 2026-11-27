// Unit III: abstract base, virtual-inheritance diamond, containership, polymorphism
//
//            DisasterTelemetryDevice            (root, shared virtual base)
//                       ^
//              BaseSensorNode  (abstract; HAS-A PowerSubsystem)
//               ^                      ^
//     SolarPoweredNode        WirelessLoRaTransceiver     (virtual inheritance)
//               ^                      ^
//               +---- AutonomousHybridProbe ----+
#pragma once
#include <string>
#include "Exceptions.h"
#include "Sensors.h"

namespace DisasterCore {
namespace Sensors {

double randomUniform(double lo, double hi);   // deterministic simulated sensor noise
void seedNoise(unsigned seed);

// Containership: independent object composed INSIDE BaseSensorNode (HAS-A, not IS-A)
class PowerSubsystem {
    double batteryPct_;
public:
    explicit PowerSubsystem(double pct = 100.0) : batteryPct_(pct) {}
    void drain(double pct) { batteryPct_ = std::max(0.0, batteryPct_ - pct); }
    void charge(double pct) { batteryPct_ = std::min(100.0, batteryPct_ + pct); }
    double level() const { return batteryPct_; }
    bool depleted() const { return batteryPct_ <= 0.0; }
};

class DisasterTelemetryDevice {
    int id_;
    std::string label_;
public:
    DisasterTelemetryDevice(int id, const std::string& label) : id_(id), label_(label) {}
    virtual ~DisasterTelemetryDevice() {}
    int deviceId() const { return id_; }
    const std::string& label() const { return label_; }
};

class BaseSensorNode : public virtual DisasterTelemetryDevice {
    static int liveNodes_;
protected:
    PowerSubsystem power_;
    double threshold_, hardLimit_, lastReading_;
    bool failureInjected_, spikePending_;
    double pendingSpike_;
    double commitReading(double raw);        // fault checks + battery drain + store
public:
    BaseSensorNode(int id, const std::string& label, double threshold, double batteryPct = 100.0);
    BaseSensorNode(const BaseSensorNode&) = delete;
    BaseSensorNode& operator=(const BaseSensorNode&) = delete;
    virtual ~BaseSensorNode();

    virtual double readTelemetry() = 0;                  // pure virtual
    virtual bool evaluateThreshold() const = 0;          // pure virtual
    virtual std::string kind() const { return "BaseSensorNode"; }
    virtual double normalizedHazard() const;             // 0..100, reading relative to threshold

    void injectFailure() { failureInjected_ = true; }
    void injectSpike(double v) { spikePending_ = true; pendingSpike_ = v; }
    double lastReading() const { return lastReading_; }
    double threshold() const { return threshold_; }
    const PowerSubsystem& power() const { return power_; }
    static int liveNodes() { return liveNodes_; }
};

class SoilMoistureNode : public BaseSensorNode {
    double saturation_;
public:
    SoilMoistureNode(int id, const std::string& label, double threshold)
        : DisasterTelemetryDevice(id, label), BaseSensorNode(id, label, threshold), saturation_(62.0) {}
    double readTelemetry() override;
    bool evaluateThreshold() const override { return lastReading_ > threshold_; }
    std::string kind() const override { return "SoilMoisture(%)"; }
};

class GeophoneNode : public BaseSensorNode {
    double vibration_;
public:
    GeophoneNode(int id, const std::string& label, double threshold)
        : DisasterTelemetryDevice(id, label), BaseSensorNode(id, label, threshold), vibration_(5.5) {}
    double readTelemetry() override;
    bool evaluateThreshold() const override { return lastReading_ > threshold_; }
    std::string kind() const override { return "Geophone(Hz)"; }
};

class RiverSonarGauge : public BaseSensorNode {
    double levelM_;
public:
    RiverSonarGauge(int id, const std::string& label, double threshold)
        : DisasterTelemetryDevice(id, label), BaseSensorNode(id, label, threshold), levelM_(2.4) {}
    double readTelemetry() override;
    bool evaluateThreshold() const override { return lastReading_ > threshold_; }
    std::string kind() const override { return "RiverSonar(m)"; }
};

// ---- intermediate derivations (virtually inherit BaseSensorNode -> one shared copy) ----
class SolarPoweredNode : public virtual BaseSensorNode {
protected:
    double panelWatts_;
public:
    SolarPoweredNode(int id, const std::string& label, double threshold, double battery, double panelW)
        : DisasterTelemetryDevice(id, label), BaseSensorNode(id, label, threshold, battery),
          panelWatts_(panelW) {}
    void harvestSolar(double sunFactor) { power_.charge(panelWatts_ * sunFactor * 0.1); }
};

class WirelessLoRaTransceiver : public virtual BaseSensorNode {
protected:
    double frequencyMHz_;
    unsigned packetsSent_;
public:
    WirelessLoRaTransceiver(int id, const std::string& label, double threshold, double battery, double freq)
        : DisasterTelemetryDevice(id, label), BaseSensorNode(id, label, threshold, battery),
          frequencyMHz_(freq), packetsSent_(0) {}
    std::size_t transmit(const std::string& payload) {
        ++packetsSent_;
        power_.drain(0.3);
        return payload.size();
    }
    unsigned packetsSent() const { return packetsSent_; }
    double frequencyMHz() const { return frequencyMHz_; }
};

// ---- derived leaf (diamond) ----
class AutonomousHybridProbe : public SolarPoweredNode, public WirelessLoRaTransceiver {
    double saturation_, vibration_;
public:
    AutonomousHybridProbe(int id, const std::string& label, double threshold, double panelW,
                          double freq = 865.0)
        : DisasterTelemetryDevice(id, label), BaseSensorNode(id, label, threshold, 100.0),
          SolarPoweredNode(id, label, threshold, 100.0, panelW),
          WirelessLoRaTransceiver(id, label, threshold, 100.0, freq),
          saturation_(50.0), vibration_(4.0) {}
    double readTelemetry() override;
    bool evaluateThreshold() const override { return lastReading_ > threshold_; }
    std::string kind() const override { return "HybridProbe(HI)"; }
};

} // namespace Sensors
} // namespace DisasterCore
