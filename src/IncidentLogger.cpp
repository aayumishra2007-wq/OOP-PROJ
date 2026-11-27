#include "IncidentLogger.h"
#include <cstring>
#include <stdexcept>
#include "Exceptions.h"

namespace DisasterCore {
namespace Alerts {

namespace {
struct Header {
    char magic[4];
    std::uint32_t count;
};
const char kMagic[4] = {'A', 'L', 'F', '1'};
}

IncidentLogger::IncidentLogger(const std::string& path)
    : path_(path), committed_(0), pending_(0), txnStart_(0), inTxn_(false) {
    file_.open(path_.c_str(), std::ios::in | std::ios::out | std::ios::binary);
    if (!file_.is_open()) {                    // first run: create the file, then reopen read/write
        file_.clear();
        std::ofstream create(path_.c_str(), std::ios::binary);
        create.close();
        file_.open(path_.c_str(), std::ios::in | std::ios::out | std::ios::binary);
    }
    if (!file_.is_open()) throw SensorFailureException(-1, "cannot open incident log " + path_);
    readHeaderOrInit();
}

IncidentLogger::~IncidentLogger() {
    if (inTxn_) rollback();                    // never leave a half-written batch behind
}

std::streamoff IncidentLogger::endOffset() const {
    return headerSize() + static_cast<std::streamoff>(committed_) * static_cast<std::streamoff>(sizeof(IncidentRecord));
}

void IncidentLogger::writeHeader() {
    Header h;
    std::memcpy(h.magic, kMagic, 4);
    h.count = committed_;
    file_.clear();
    file_.seekp(0);
    file_.write(reinterpret_cast<const char*>(&h), sizeof h);
    file_.flush();
}

void IncidentLogger::readHeaderOrInit() {
    Header h;
    file_.clear();
    file_.seekg(0);
    file_.read(reinterpret_cast<char*>(&h), sizeof h);
    if (file_.gcount() == static_cast<std::streamsize>(sizeof h) && std::memcmp(h.magic, kMagic, 4) == 0) {
        committed_ = h.count;
    } else if (file_.gcount() == 0) {          // empty file -> initialise
        committed_ = 0;
        writeHeader();
    } else {
        throw std::runtime_error("incident log has invalid header: " + path_);
    }
}

void IncidentLogger::begin() {
    if (inTxn_) throw std::logic_error("transaction already open");
    file_.clear();
    txnStart_ = endOffset();
    file_.seekp(txnStart_);
    pending_ = 0;
    inTxn_ = true;
}

void IncidentLogger::append(const IncidentRecord& rec) {
    if (!inTxn_) throw std::logic_error("append() outside transaction");
    IncidentRecord r = rec;
    r.checksum = computeChecksum(r);
    file_.write(reinterpret_cast<const char*>(&r), sizeof r);
    if (!file_) throw SensorFailureException(-1, "disk write failed while logging incident");
    ++pending_;
}

void IncidentLogger::commit() {
    if (!inTxn_) throw std::logic_error("commit() outside transaction");
    file_.flush();
    file_.clear();
    file_.seekg(txnStart_);                    // read-back verification of everything just written
    for (std::uint32_t i = 0; i < pending_; ++i) {
        IncidentRecord r;
        file_.read(reinterpret_cast<char*>(&r), sizeof r);
        if (!file_) { rollback(); throw SensorFailureException(-1, "read-back failed during commit"); }
        const std::uint32_t actual = computeChecksum(r);
        if (actual != r.checksum) {
            rollback();
            throw TelemetryChecksumMismatch(r.checksum, actual, committed_ + i);
        }
    }
    committed_ += pending_;                    // atomic point: header update makes batch visible
    writeHeader();
    pending_ = 0;
    inTxn_ = false;
}

void IncidentLogger::rollback() {
    file_.clear();
    if (pending_ > 0) {                        // scrub partial bytes so no stale data remains
        std::vector<char> zeros(static_cast<std::size_t>(pending_) * sizeof(IncidentRecord), 0);
        file_.seekp(txnStart_);
        file_.write(zeros.data(), static_cast<std::streamsize>(zeros.size()));
        file_.flush();
        file_.clear();
    }
    file_.seekp(txnStart_);
    file_.seekg(txnStart_);
    pending_ = 0;
    inTxn_ = false;
}

std::vector<IncidentRecord> IncidentLogger::readAll() {
    if (inTxn_) throw std::logic_error("readAll() during open transaction");
    std::vector<IncidentRecord> out;
    file_.clear();
    file_.seekg(headerSize());
    for (std::uint32_t i = 0; i < committed_; ++i) {
        IncidentRecord r;
        file_.read(reinterpret_cast<char*>(&r), sizeof r);
        if (!file_) throw SensorFailureException(-1, "incident log truncated");
        const std::uint32_t actual = computeChecksum(r);
        if (actual != r.checksum) throw TelemetryChecksumMismatch(r.checksum, actual, i);
        out.push_back(r);
    }
    return out;
}

} // namespace Alerts
} // namespace DisasterCore
