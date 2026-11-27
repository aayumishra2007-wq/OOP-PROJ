// ALF-EWG : Autonomous Landslide & Flash-Flood Early Warning Grid
// CIC-211 Object-Oriented Programming Using C++ -- Project (Option 1)
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

#include "Alerts.h"
#include "IncidentLogger.h"
#include "Nodes.h"
#include "Sensors.h"

using namespace DisasterCore;

static void banner(const std::string& t) { std::cout << "\n==== " << t << " ====\n"; }

static Alerts::IncidentRecord makeIncident(unsigned id, const Sensors::BaseSensorNode& n,
                                           const std::string& zone) {
    Alerts::IncidentRecord r;
    std::memset(&r, 0, sizeof r);
    r.incidentId = id;
    r.stationId = n.deviceId();
    r.hazardIndex = n.normalizedHazard();
    r.level = static_cast<int>(Alerts::levelFromHazard(r.hazardIndex));
    r.timestamp = static_cast<std::int64_t>(std::time(nullptr));
    std::strncpy(r.zone, zone.c_str(), sizeof(r.zone) - 1);
    std::snprintf(r.description, sizeof(r.description), "%s %.2f > limit %.2f", n.label().c_str(),
                  n.lastReading(), n.threshold());
    return r;
}

// ---------------------------------------------------------------------------------
static void demoUnitI() {
    banner("UNIT I : namespaces, inline, overloading, references, friend");
    std::cout << std::fixed << std::setprecision(2);

    Sensors::RainfallSlope rs(110.0, 38.0);
    Sensors::SaturationVibration sv(82.0, 9.5);
    Sensors::TelemetryBuffer hist(4);
    hist.push(40.0); hist.push(55.0); hist.push(72.0);
    std::cout << "computeHazardIndex(rain+slope)        = " << Sensors::computeHazardIndex(rs) << '\n';
    std::cout << "computeHazardIndex(saturation+vib)    = " << Sensors::computeHazardIndex(sv) << '\n';
    std::cout << "computeHazardIndex(combined)          = " << Sensors::computeHazardIndex(rs, sv) << '\n';
    std::cout << "computeHazardIndex(history buffer)    = " << Sensors::computeHazardIndex(hist) << '\n';

    Sensors::GeoCoordinate gc(30.7346, 79.0669, 3583.0);
    Sensors::transformGeo(gc, 0.0012, -0.0008, 4.5);             // call by reference
    std::cout << std::setprecision(4) << "geo after transform (by ref)       = " << gc.latitude << ", "
              << gc.longitude << ", elev " << gc.elevationM << std::setprecision(2) << '\n';

    Sensors::TelemetryState st;                                  // return by reference (chaining)
    Sensors::accumulate(Sensors::accumulate(Sensors::accumulate(st, 41.5), 58.0), 73.25);
    Sensors::peakOf(st) += 1.0;                                  // return by reference used as lvalue
    std::cout << "telemetry state: samples=" << st.samples << " sum=" << st.sum << " peak=" << st.peak << '\n';

    Sensors::SensorStation s(1, "Chamoli_N1", "Chamoli", gc, 85, 42, 78, 9);
    std::cout << "friend TelemetryAuditor (no getters):\n";
    Sensors::TelemetryAuditor::audit(s, std::cout);
}

// ---------------------------------------------------------------------------------
static void demoUnitII() {
    banner("UNIT II : data abstraction, static, dynamic memory, operators");
    using Sensors::SensorStation;
    using Sensors::GeoCoordinate;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "live stations at start: " << SensorStation::activeStations() << '\n';

    {
        SensorStation a(11, "Chamoli_N1", "Chamoli", GeoCoordinate(30.41, 79.32, 1130), 85, 42, 78, 9);
        SensorStation b(12, "Chamoli_N2", "Chamoli", GeoCoordinate(30.45, 79.30, 1350), 40, 25, 55, 4);
        SensorStation c(21, "Rudraprayag_N1", "Rudraprayag", GeoCoordinate(30.28, 78.98, 895), 140, 55, 90, 14);
        std::cout << "live stations after creating 3: " << SensorStation::activeStations() << '\n';

        std::cout << Sensors::prettyFormat << a << '\n' << b << '\n' << c << '\n';
        std::cout << "a > b ? " << (a > b ? "yes" : "no") << "   c > a ? " << (c > a ? "yes" : "no") << '\n';

        Sensors::SensorCluster chamoli("Chamoli"), rudra("Rudraprayag"), tehri("Tehri");
        chamoli.add(a); chamoli.add(b); rudra.add(c);
        tehri.add(SensorStation(31, "Tehri_N1", "Tehri", GeoCoordinate(30.38, 78.43, 770), 30, 18, 40, 2));
        Sensors::SensorCluster region = chamoli + rudra + tehri;          // operator+
        std::cout << "regional zone '" << region.zone() << "': " << region.size() << " stations, mean HI="
                  << region.meanHazard() << ", hottest=" << region.hottestStation().name() << '\n';

        // file stream round trip using operator<< / operator>> in raw format
        {
            std::ofstream out("stations.txt");
            out << Sensors::rawFormat << a << '\n' << b << '\n' << c << '\n';
        }
        std::ifstream in("stations.txt");
        SensorStation r;
        std::cout << "re-read from file via operator>>:\n";
        while (in >> r) std::cout << "  " << Sensors::prettyFormat << r << '\n';
        std::cout << "live stations inside scope (incl. cluster copies): " << SensorStation::activeStations() << '\n';
    }
    std::cout << "live stations after scope (no leaks): " << SensorStation::activeStations() << '\n';

    // deep copy proof
    Sensors::TelemetryBuffer b1(4);
    b1.push(10); b1.push(20);
    Sensors::TelemetryBuffer b2 = b1;                                      // deep copy ctor
    b2.push(99);
    const double seed[3] = {5.0, 6.0, 7.0};
    Sensors::TelemetryBuffer b3(seed, 3);                                  // dynamic constructor
    std::cout << "b1.size=" << b1.size() << " b2.size=" << b2.size() << " separate storage="
              << (&b1.at(0) != &b2.at(0) ? "yes" : "no") << " b3.avg=" << b3.average() << '\n';
}

// ---------------------------------------------------------------------------------
static std::vector<Alerts::IncidentRecord> runSweeps(std::map<int, std::string>& zoneOf) {
    banner("UNIT III : polymorphic sensor sweeps (virtual diamond, containership)");
    std::vector<Sensors::BaseSensorNode*> grid;
    grid.push_back(new Sensors::SoilMoistureNode(101, "SoilMoist-01", 70.0));
    grid.push_back(new Sensors::GeophoneNode(102, "Geophone-02", 12.0));
    grid.push_back(new Sensors::RiverSonarGauge(103, "RiverSonar-03", 4.5));
    Sensors::AutonomousHybridProbe* probe = new Sensors::AutonomousHybridProbe(104, "HybridProbe-04", 55.0, 20.0);
    grid.push_back(probe);
    zoneOf[101] = "Chamoli"; zoneOf[102] = "Rudraprayag"; zoneOf[103] = "Tehri"; zoneOf[104] = "Uttarkashi";

    std::cout << "nodes alive: " << Sensors::BaseSensorNode::liveNodes()
              << " | hybrid probe has ONE shared DisasterTelemetryDevice: id=" << probe->deviceId()
              << " (no ambiguity), LoRa freq=" << probe->frequencyMHz() << " MHz\n";

    std::vector<Alerts::IncidentRecord> incidents;
    unsigned nextId = 1;
    std::cout << std::fixed << std::setprecision(2);
    for (int sweep = 1; sweep <= 5; ++sweep) {
        std::cout << "-- sweep " << sweep << " --\n";
        if (sweep == 3) grid[1]->injectFailure();     // geophone dies once
        if (sweep == 4) grid[2]->injectSpike(99.0);   // sonar glitch beyond physical limit
        for (std::size_t i = 0; i < grid.size(); ++i) {
            Sensors::BaseSensorNode* n = grid[i];
            try {
                const double v = n->readTelemetry();                 // runtime dispatch via vtable
                std::cout << "  " << std::left << std::setw(16) << n->label() << std::setw(16) << n->kind()
                          << std::right << std::setw(8) << v << "  battery " << n->power().level() << "%";
                if (n->evaluateThreshold()) {                        // runtime dispatch
                    incidents.push_back(makeIncident(nextId++, *n, zoneOf[n->deviceId()]));
                    std::cout << "  ** THRESHOLD EXCEEDED";
                }
                std::cout << '\n';
            } catch (const SensorFailureException& e) {
                std::cout << "  " << e.what() << " -> node skipped this cycle\n";
            } catch (const ThresholdOverflowException& e) {
                std::cout << "  " << e.what() << " -> reading discarded\n";
            }
        }
    }
    std::cout << "hybrid probe LoRa packets sent: " << probe->packetsSent() << '\n';

    for (std::size_t i = 0; i < grid.size(); ++i) delete grid[i];   // virtual destructors
    std::cout << "nodes alive after delete (no leaks): " << Sensors::BaseSensorNode::liveNodes() << '\n';
    return incidents;
}

// ---------------------------------------------------------------------------------
static void demoUnitIV(const std::vector<Alerts::IncidentRecord>& incidents) {
    banner("UNIT IV : exceptions, binary persistence, STL");
    using namespace Alerts;

    // custom exceptions caught through the std::exception base
    Sensors::SensorStation bad(99, "Faulty_N9", "Chamoli", Sensors::GeoCoordinate(), 10, 20, 104.0, 3);
    try {
        Sensors::TelemetryAuditor::validateOrThrow(bad);
    } catch (const std::exception& e) {
        std::cout << "caught via std::exception&: " << e.what() << '\n';
    }

    std::remove("alf_incidents.bin");
    {
        IncidentLogger log("alf_incidents.bin");
        log.begin();
        for (std::size_t i = 0; i < incidents.size(); ++i) log.append(incidents[i]);
        log.commit();
        std::cout << "committed " << log.count() << " incidents to alf_incidents.bin\n";

        // transactional rollback: batch fails half way, nothing becomes visible
        try {
            log.begin();
            log.append(incidents[0]);
            log.append(incidents[1]);
            throw SensorFailureException(104, "power brown-out while logging");
        } catch (const SensorFailureException& e) {
            log.rollback();
            std::cout << e.what() << "\n  -> rollback via seekp/seekg; committed count still " << log.count() << '\n';
        }
    }

    // detect on-disk corruption
    {
        std::remove("corrupt_demo.bin");
        { IncidentLogger tmp("corrupt_demo.bin"); tmp.begin(); tmp.append(incidents[0]); tmp.commit(); }
        std::fstream raw("corrupt_demo.bin", std::ios::in | std::ios::out | std::ios::binary);
        raw.seekp(IncidentLogger::headerSize() + 3);
        raw.put('\x7f');
        raw.close();
        try {
            IncidentLogger tmp("corrupt_demo.bin");
            tmp.readAll();
        } catch (const TelemetryChecksumMismatch& e) {
            std::cout << e.what() << '\n';
        }
        std::remove("corrupt_demo.bin");
    }

    // restore from disk, STL sort + functors + manipulators
    IncidentLogger reader("alf_incidents.bin");
    std::vector<IncidentRecord> recs = reader.readAll();
    std::sort(recs.begin(), recs.end(), EvacuationPriorityComparator());

    std::cout << "\nPrioritised incident table (std::sort + functor + manipulators):\n";
    std::cout << alertTableHeader;
    for (std::size_t i = 0; i < recs.size(); ++i) std::cout << recs[i] << '\n';
    std::cout << alertTableFooter;

    std::cout << "\nEvacuation routing (std::for_each + functor):\n";
    std::map<std::string, int> dispatchCount;
    std::for_each(recs.begin(), recs.end(), EvacuationRouter(dispatchCount, std::cout));

    std::map<std::string, AlertLevel> worst;                 // std::map: highest level per zone
    for (std::size_t i = 0; i < recs.size(); ++i) {
        AlertLevel l = static_cast<AlertLevel>(recs[i].level);
        std::map<std::string, AlertLevel>::iterator it = worst.find(recs[i].zone);
        if (it == worst.end() || static_cast<int>(l) > static_cast<int>(it->second)) worst[recs[i].zone] = l;
    }

    std::cout << "\nSiren dispatch per zone:\n";
    std::vector<EarlyWarningSiren> sirens;
    int sid = 1;
    for (std::map<std::string, AlertLevel>::const_iterator it = worst.begin(); it != worst.end(); ++it)
        sirens.push_back(EarlyWarningSiren(sid++, it->first));
    std::size_t k = 0;
    for (std::map<std::string, AlertLevel>::const_iterator it = worst.begin(); it != worst.end(); ++it, ++k)
        sirens[k].trigger(it->second);
    std::cout << "network-wide: global alert level = " << EarlyWarningSiren::globalAlertLevel()
              << ", total siren activations = " << EarlyWarningSiren::totalActivations() << '\n';
}

int main() {
    std::cout << "ALF-EWG  Autonomous Landslide & Flash-Flood Early Warning Grid\n";
    demoUnitI();
    demoUnitII();
    std::map<int, std::string> zoneOf;
    std::vector<Alerts::IncidentRecord> incidents = runSweeps(zoneOf);
    demoUnitIV(incidents);
    std::cout << "\nFinal live stations: " << Sensors::SensorStation::activeStations() << '\n';
    return 0;
}
