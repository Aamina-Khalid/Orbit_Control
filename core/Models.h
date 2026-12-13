// Models.h - plain data records stored inside the hand-written data structures.
// Pure C++ (no Qt) so the core can be compiled and tested in the console.
#pragma once
#include <string>

enum class Orbit { LEO, SSO, MEO, GEO, Lunar };
enum class SatStatus { Active, Standby, Decommissioned };
enum class Shift { Morning, Evening, Night };
enum class VertexKind { Station, Satellite };

constexpr int ORBIT_COUNT = 5;
constexpr int STATUS_COUNT = 3;
constexpr int SHIFT_COUNT = 3;
constexpr int EVENT_TYPE_COUNT = 6;

// Satellite Registry record (singly linked list + AVL index)
struct Satellite {
    std::string id;          // unique, uppercase, 3-10 chars
    std::string name;
    Orbit orbit = Orbit::LEO;
    int launchYear = 2000;
    SatStatus status = SatStatus::Active;
};

// Mission Log record (doubly linked list)
struct LogEntry {
    int logNo = 0;
    std::string satId;
    std::string timestamp;   // "2026-12-10 08:15 UTC"
    std::string type;        // one of EVENT_TYPES
    std::string note;
};

// Duty Roster record (circular linked list + hash table index)
struct Operator {
    std::string name;
    std::string station;
    Shift shift = Shift::Morning;
};

// Command Queue record (queue)
struct Command {
    int cmdNo = 0;
    std::string satId;
    std::string text;
    std::string queuedAt;
};

inline const char* const EVENT_TYPES[EVENT_TYPE_COUNT] = {
    "Downlink", "Manoeuvre", "Telemetry", "Maintenance", "Command", "Warning"
};

inline const char* orbitName(Orbit o) {
    switch (o) {
    case Orbit::LEO: return "LEO";
    case Orbit::SSO: return "SSO";
    case Orbit::MEO: return "MEO";
    case Orbit::GEO: return "GEO";
    case Orbit::Lunar: return "Lunar";
    }
    return "?";
}

inline const char* statusName(SatStatus s) {
    switch (s) {
    case SatStatus::Active: return "Active";
    case SatStatus::Standby: return "Standby";
    case SatStatus::Decommissioned: return "Decommissioned";
    }
    return "?";
}

inline const char* shiftName(Shift s) {
    switch (s) {
    case Shift::Morning: return "Morning";
    case Shift::Evening: return "Evening";
    case Shift::Night: return "Night";
    }
    return "?";
}
