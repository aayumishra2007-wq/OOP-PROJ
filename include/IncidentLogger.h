// Unit IV: binary std::fstream persistence with transactional rollback (seekp/seekg)
//
// File layout:  [Header: magic "ALF1" + committed record count][record][record]...
// A transaction appends records after the committed end. The header count is only
// updated on commit(), so an interrupted/rolled-back batch is never visible.
#pragma once
#include <fstream>
#include <string>
#include <vector>
#include "Alerts.h"

namespace DisasterCore {
namespace Alerts {

class IncidentLogger {
    std::string path_;
    std::fstream file_;
    std::uint32_t committed_;
    std::uint32_t pending_;
    std::streamoff txnStart_;
    bool inTxn_;

    std::streamoff endOffset() const;
    void writeHeader();
    void readHeaderOrInit();
public:
    explicit IncidentLogger(const std::string& path);
    ~IncidentLogger();
    IncidentLogger(const IncidentLogger&) = delete;
    IncidentLogger& operator=(const IncidentLogger&) = delete;

    void begin();
    void append(const IncidentRecord& r);
    void commit();      // verifies checksums by reading back; rolls back on any failure
    void rollback();    // seekp() to txn start, scrub partial bytes
    std::vector<IncidentRecord> readAll();
    std::uint32_t count() const { return committed_; }
    static std::streamoff headerSize() { return 8; }
};

} // namespace Alerts
} // namespace DisasterCore
