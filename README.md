# ALF-EWG: Autonomous Landslide & Flash-Flood Early Warning Grid
**CIC-211 Object-Oriented Programming Using C++ : Project Assignment (Option 1)**

Standard C++ (compiles warning-free with `-std=c++11`, `c++14`, `c++17`; also clean under AddressSanitizer/UBSan).

## Build & run
```
make run          # or: g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o alf_ewg && ./alf_ewg
make clean
```

## Layout
| File | Contents |
|---|---|
| `include/Exceptions.h` | `SensorFailureException`, `TelemetryChecksumMismatch`, `ThresholdOverflowException` |
| `include/Sensors.h`, `src/Sensors.cpp` | `DisasterCore::Sensors` : hazard math, `TelemetryBuffer`, `SensorStation`, `TelemetryAuditor`, `SensorCluster` |
| `include/Nodes.h`, `src/Nodes.cpp` | Sensor node hierarchy, virtual diamond, `PowerSubsystem` |
| `include/Alerts.h`, `src/Alerts.cpp` | `DisasterCore::Alerts` : `EarlyWarningSiren`, `IncidentRecord`, functors, manipulators |
| `include/IncidentLogger.h`, `src/IncidentLogger.cpp` | Binary persistence with transactions |
| `src/main.cpp` | Demo driver, one section per unit |

## Syllabus coverage map
### Unit I
- Namespaces `DisasterCore::Sensors`, `DisasterCore::Alerts` (all headers)
- Inline risk functions: `clampHazard`, `computeHazardIndex` (`Sensors.h`)
- Overloaded `computeHazardIndex()`: `(RainfallSlope)`, `(SaturationVibration)`, `(RainfallSlope, SaturationVibration)`, `(TelemetryBuffer)`
- Call by reference: `transformGeo(GeoCoordinate&, ...)`; return by reference: `accumulate()` (chainable), `peakOf()` (lvalue), `SensorStation::location()`
- Friend class `TelemetryAuditor` reads private metrics (no getters exist for them)

### Unit II
- `SensorStation`, `EarlyWarningSiren`, `TelemetryBuffer` with data hiding and const-correct members
- Static members: `SensorStation::activeStations()`, `EarlyWarningSiren::globalAlertLevel()/totalActivations()`
- `TelemetryBuffer`: parameterized ctor, dynamic ctor (`const double*, n`), deep copy ctor, copy assignment, destructor
- Operators: `SensorCluster::operator+` (regional zones), `SensorStation::operator>`, `operator<<` / `operator>>` (console "pretty" format and raw file format, selected by manipulators `prettyFormat` / `rawFormat`)

### Unit III
- Abstract `BaseSensorNode` with pure virtuals `readTelemetry()` and `evaluateThreshold()`
- Diamond: `DisasterTelemetryDevice` (virtual root) -> `SolarPoweredNode` / `WirelessLoRaTransceiver` (virtual) -> `AutonomousHybridProbe`
- Containership: `PowerSubsystem` object composed inside `BaseSensorNode`
- `std::vector<BaseSensorNode*>` swept polymorphically (vtable dispatch), deleted through base pointers via virtual destructors (live-node counter proves no leaks)

### Unit IV
- Exceptions derived from `std::exception` with custom `what()`
- `IncidentLogger`: binary `std::fstream`; header record count is updated only on `commit()`; `rollback()` uses `seekp()/seekg()` and scrubs partial bytes; checksums verified on read-back and on load
- STL: `std::vector`, `std::map`, `std::sort` + `EvacuationPriorityComparator`, `std::for_each` + `EvacuationRouter` functor, manipulators `alertTableHeader`, `alertTableFooter`, `ruleLine(n)`

## Notes
- Sensor data is simulated with a seeded RNG, so output is reproducible.
- The demo injects a sensor failure (sweep 3) and a glitch spike (sweep 4) to exercise the exception paths.
