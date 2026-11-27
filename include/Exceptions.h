// Unit IV: custom exception hierarchy (all derive from std::exception)
#pragma once
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

namespace DisasterCore {

class SensorFailureException : public std::exception {
    std::string msg_;
    int nodeId_;
public:
    SensorFailureException(int nodeId, const std::string& reason)
        : msg_("[SensorFailureException] node #" + std::to_string(nodeId) + ": " + reason),
          nodeId_(nodeId) {}
    const char* what() const noexcept override { return msg_.c_str(); }
    int nodeId() const noexcept { return nodeId_; }
};

class TelemetryChecksumMismatch : public std::exception {
    std::string msg_;
public:
    TelemetryChecksumMismatch(std::uint32_t stored, std::uint32_t computed, std::size_t recordIndex) {
        std::ostringstream os;
        os << "[TelemetryChecksumMismatch] record #" << recordIndex << " stored=0x" << std::hex
           << stored << " computed=0x" << computed << " (data corrupted on disk)";
        msg_ = os.str();
    }
    const char* what() const noexcept override { return msg_.c_str(); }
};

class ThresholdOverflowException : public std::exception {
    std::string msg_;
    double value_, limit_;
public:
    ThresholdOverflowException(double value, double limit, const std::string& source)
        : value_(value), limit_(limit) {
        std::ostringstream os;
        os << "[ThresholdOverflowException] " << source << " reported " << value
           << " which exceeds physical limit " << limit;
        msg_ = os.str();
    }
    const char* what() const noexcept override { return msg_.c_str(); }
    double value() const noexcept { return value_; }
    double limit() const noexcept { return limit_; }
};

} // namespace DisasterCore
