// FleetController.cpp - validation, cross-module rules and all data-structure calls.
#include "FleetController.h"

#include <cctype>
#include <ctime>

namespace {

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool parseInt(const std::string& text, int& out) {
    std::string t = trim(text);
    if (t.empty() || t.size() > 9) return false;
    for (char c : t)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    out = std::stoi(t);
    return true;
}

bool validId(const std::string& id) {
    if (id.size() < 3 || id.size() > 10) return false;
    for (char c : id) {
        bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-';
        if (!ok) return false;
    }
    return true;
}

bool containsCI(const std::string& hay, const std::string& needle) {
    return lower(hay).find(lower(needle)) != std::string::npos;
}

bool validEventType(const std::string& t) {
    for (int i = 0; i < EVENT_TYPE_COUNT; ++i)
        if (t == EVENT_TYPES[i]) return true;
    return false;
}

const std::string EMPTY_LIST = "The list is empty.";
const std::string NOT_FOUND = "No record found.";
const std::string NO_SAT = "No such satellite in the registry.";

} // namespace

// ============================================================ helpers

std::string FleetController::nowUtc() {
    std::time_t t = std::time(nullptr);
    std::tm* g = std::gmtime(&t);
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M UTC", g);
    return buf;
}

int FleetController::currentYear() {
    std::time_t t = std::time(nullptr);
    return std::gmtime(&t)->tm_year + 1900;
}

bool FleetController::isBlocked(const std::string& name) const {
    Satellite** s = idIndex.find(name);
    return s && (*s)->status == SatStatus::Decommissioned;
}

// ============================================================ sample data

void FleetController::loadSampleData() {
    addStation("Islamabad-GS");
    addStation("Lahore-GS");

    addSatellite("PRSS-1", "Pakistan Remote Sensing Satellite", Orbit::SSO, "2018", SatStatus::Active);
    addSatellite("PAKTES-1A", "Pakistan Technology Evaluation Satellite", Orbit::SSO, "2018", SatStatus::Active);
    addSatellite("PAKSAT-MM1", "PakSat Multi-Mission Satellite", Orbit::GEO, "2024", SatStatus::Active);
    addSatellite("ICUBE-Q", "iCube-Qamar Lunar CubeSat", Orbit::Lunar, "2024", SatStatus::Standby);
    addSatellite("PAKSAT-1R", "PakSat-1R Communications Satellite", Orbit::GEO, "2011", SatStatus::Active);
    addSatellite("BADR-B", "Badr-B Technology Demonstrator", Orbit::LEO, "2001", SatStatus::Decommissioned);
    addSatellite("BADR-1", "Badr-1 Experimental Satellite", Orbit::LEO, "1990", SatStatus::Decommissioned);
    undoStack.clear();   // sample data is not undoable

    addLink("Islamabad-GS", "Lahore-GS", "8");
    addLink("Islamabad-GS", "PRSS-1", "42");
    addLink("Islamabad-GS", "PAKTES-1A", "45");
    addLink("Islamabad-GS", "PAKSAT-MM1", "125");
    addLink("Lahore-GS", "PRSS-1", "38");
    addLink("Lahore-GS", "PAKSAT-1R", "122");
    addLink("PAKSAT-MM1", "PAKSAT-1R", "60");
    addLink("PAKSAT-MM1", "ICUBE-Q", "1290");
    addLink("Lahore-GS", "BADR-B", "30");
    clearNetworkHighlight();

    auto preload = [this](const char* sat, const char* type, const char* when, const char* note) {
        LogEntry e;
        e.logNo = nextLogNo++;
        e.satId = sat;
        e.type = type;
        e.timestamp = when;
        e.note = note;
        missionLog.pushBack(e);
    };
    preload("PRSS-1", "Downlink", "2026-12-08 05:40 UTC", "Image downlink over Islamabad pass, 2.1 GB received");
    preload("PAKSAT-MM1", "Command", "2026-12-08 11:02 UTC",
            "Upload station-keeping burn plan \u00b7 sent by Bilal Ahmed via Islamabad-GS \u2192 PAKSAT-MM1 (125 ms)");
    preload("PAKSAT-MM1", "Manoeuvre", "2026-12-08 11:15 UTC", "North-south station-keeping burn completed");
    preload("PAKTES-1A", "Telemetry", "2026-12-09 02:30 UTC", "Routine health check, all subsystems nominal");
    preload("ICUBE-Q", "Warning", "2026-12-09 14:05 UTC", "Low battery: bus voltage below threshold");
    preload("PRSS-1", "Maintenance", "2026-12-09 20:50 UTC", "Star tracker recalibration scheduled");

    addOperator("Ayesha Khan", "Islamabad-GS", Shift::Morning);
    addOperator("Bilal Ahmed", "Islamabad-GS", Shift::Evening);
    addOperator("Sana Malik", "Lahore-GS", Shift::Night);
    addOperator("Usman Tariq", "Lahore-GS", Shift::Morning);

    queueCommand("PRSS-1", "Capture image: Islamabad, 0.5 m mode");
    queueCommand("ICUBE-Q", "Switch to safe mode and send beacon");
}

// ============================================================ Satellite Registry

Result FleetController::validateSatellite(const std::string& id, const std::string& name,
                                          const std::string& yearText, int& yearOut) const {
    if (id.empty()) return {false, "Satellite ID cannot be empty."};
    if (!validId(id)) return {false, "ID must be 3 to 10 letters, numbers or dashes."};
    if (trim(name).empty()) return {false, "Name cannot be empty."};
    if (!parseInt(yearText, yearOut) || yearOut < 1957 || yearOut > currentYear())
        return {false, "Enter a valid launch year."};
    return {true, ""};
}

Result FleetController::addSatellite(const std::string& idText, const std::string& name, Orbit orbit,
                                     const std::string& yearText, SatStatus status) {
    std::string id = upper(trim(idText));
    int year = 0;
    Result v = validateSatellite(id, name, yearText, year);
    if (!v.ok) return v;
    if (idIndex.find(id)) return {false, "ID already exists."};               // O(log n) check
    if (network.hasVertex(id)) return {false, "That name is already used by a ground station."};

    Satellite s{id, trim(name), orbit, year, status};
    Satellite* stored = registry.pushBack(s);          // singly list: add at tail
    idIndex.insert(id, stored);                        // AVL index
    network.addVertex(id, VertexKind::Satellite);      // graph vertex
    undoStack.push({UndoAction::Added, s, registry.size() - 1, ""});
    return {true, id + " added to the fleet."};
}

Result FleetController::updateSatellite(const std::string& idText, const std::string& name, Orbit orbit,
                                        const std::string& yearText, SatStatus status) {
    std::string id = upper(trim(idText));
    if (registry.empty()) return {false, EMPTY_LIST};
    int year = 0;
    Result v = validateSatellite(id, name, yearText, year);
    if (!v.ok) return v;
    Satellite** found = idIndex.find(id);
    if (!found) return {false, NOT_FOUND};
    Satellite* s = *found;
    undoStack.push({UndoAction::Updated, *s, 0, ""});
    s->name = trim(name);
    s->orbit = orbit;
    s->launchYear = year;
    s->status = status;
    std::string msg = id + " updated.";
    int pending = pendingCommandsFor(id);
    if (status == SatStatus::Decommissioned && pending > 0)
        msg += " " + std::to_string(pending) + " queued command(s) will be cancelled when they reach the front.";
    return {true, msg};
}

void FleetController::eraseSatellite(const std::string& id) {
    idIndex.remove(id);
    registry.removeIf([&](const Satellite& s) { return s.id == id; });
    network.removeVertex(id);
    clearNetworkHighlight();
}

void FleetController::restoreSatellite(const Satellite& s, int index) {
    Satellite* stored = registry.insertAt(index, s);
    idIndex.insert(s.id, stored);
    network.addVertex(s.id, VertexKind::Satellite);
}

Result FleetController::deleteSatellite(const std::string& idText) {
    std::string id = upper(trim(idText));
    if (registry.empty()) return {false, EMPTY_LIST};
    if (!idIndex.find(id)) return {false, NOT_FOUND};
    std::string links;                       // remember links so Undo can rebuild them
    network.forEachNeighbour(id, [&](const std::string& other, int ms) {
        links += other + "\t" + std::to_string(ms) + "\n";
    });
    idIndex.remove(id);
    Satellite removed;
    int index = 0;
    registry.removeIf([&](const Satellite& s) { return s.id == id; }, &removed, &index);
    network.removeVertex(id);
    clearNetworkHighlight();
    undoStack.push({UndoAction::Deleted, removed, index, links});
    return {true, id + " deleted."};
}

std::string FleetController::undoLabel() const {
    const UndoAction* a = undoStack.peek();
    if (!a) return "Nothing to undo";
    switch (a->kind) {
    case UndoAction::Added: return "Undo add of " + a->sat.id;
    case UndoAction::Deleted: return "Undo delete of " + a->sat.id;
    case UndoAction::Updated: return "Undo update of " + a->sat.id;
    }
    return "";
}

Result FleetController::undo() {
    UndoAction a;
    if (!undoStack.pop(a)) return {false, "Nothing to undo."};
    switch (a.kind) {
    case UndoAction::Added:
        if (!idIndex.find(a.sat.id)) return {false, "Cannot undo: " + a.sat.id + " no longer exists."};
        eraseSatellite(a.sat.id);
        return {true, "Undid adding " + a.sat.id + "."};
    case UndoAction::Deleted:
        if (idIndex.find(a.sat.id) || network.hasVertex(a.sat.id))
            return {false, "Cannot undo: the ID " + a.sat.id + " is in use again."};
        restoreSatellite(a.sat, a.index);
        {
            int relinked = 0;
            size_t pos = 0;
            while (pos < a.links.size()) {         // rebuild links whose other end still exists
                size_t tab = a.links.find('\t', pos), nl = a.links.find('\n', pos);
                if (tab == std::string::npos || nl == std::string::npos) break;
                std::string other = a.links.substr(pos, tab - pos);
                int ms = std::stoi(a.links.substr(tab + 1, nl - tab - 1));
                if (network.addEdge(a.sat.id, other, ms)) ++relinked;
                pos = nl + 1;
            }
            return {true, "Restored " + a.sat.id + (relinked > 0 ? " with " + std::to_string(relinked) +
                          " network link" + (relinked == 1 ? "" : "s") : std::string()) + "."};
        }
    case UndoAction::Updated: {
        Satellite** s = idIndex.find(a.sat.id);
        if (!s) return {false, "Cannot undo: " + a.sat.id + " no longer exists."};
        **s = a.sat;
        return {true, "Reverted changes to " + a.sat.id + "."};
    }
    }
    return {false, "Nothing to undo."};
}

Result FleetController::sortRegistry(int key) {
    if (registry.empty()) return {false, EMPTY_LIST};
    const char* names[] = {"ID", "name", "launch year", "orbit", "status"};   // merge sort relinks the nodes
    if (key < 0 || key > 4) key = 0;
    switch (key) {
    case 0: registry.mergeSort([](const Satellite& a, const Satellite& b) { return a.id < b.id; }); break;
    case 1: registry.mergeSort([](const Satellite& a, const Satellite& b) { return lower(a.name) < lower(b.name); }); break;
    case 2: registry.mergeSort([](const Satellite& a, const Satellite& b) { return a.launchYear < b.launchYear; }); break;
    case 3: registry.mergeSort([](const Satellite& a, const Satellite& b) { return a.orbit < b.orbit; }); break;
    case 4: registry.mergeSort([](const Satellite& a, const Satellite& b) { return a.status < b.status; }); break;
    }
    return {true, "Sorted by " + std::string(names[key]) + "."};
}

bool FleetController::satelliteExists(const std::string& id) const {
    return idIndex.find(upper(trim(id))) != nullptr;
}

bool FleetController::getSatellite(const std::string& id, Satellite& out) const {
    Satellite** s = idIndex.find(upper(trim(id)));
    if (!s) return false;
    out = **s;
    return true;
}

int FleetController::countByStatus(SatStatus st) const {
    return registry.countIf([&](const Satellite& s) { return s.status == st; });
}

int FleetController::countByOrbit(Orbit o) const {
    return registry.countIf([&](const Satellite& s) { return s.orbit == o; });
}

int FleetController::logCountFor(const std::string& id) const {
    std::string key = upper(trim(id));
    return missionLog.countIf([&](const LogEntry& e) { return e.satId == key; });
}

int FleetController::pendingCommandsFor(const std::string& id) const {
    std::string key = upper(trim(id));
    return commands.countIf([&](const Command& c) { return c.satId == key; });
}

int FleetController::linkCountFor(const std::string& id) const {
    int d = network.degree(upper(trim(id)));
    return d < 0 ? 0 : d;
}

void FleetController::forEachSatellite(const std::function<void(const Satellite&)>& fn) const {
    registry.forEach(fn);
}

int FleetController::searchSatellites(const std::string& query,
                                      const std::function<void(const Satellite&)>& fn) const {
    std::string q = trim(query);
    int matches = 0;
    registry.forEach([&](const Satellite& s) {                 // O(n) partial match
        if (q.empty() || containsCI(s.id, q) || containsCI(s.name, q)) {
            fn(s);
            ++matches;
        }
    });
    return matches;
}

// ============================================================ AVL index

Result FleetController::findInIndex(const std::string& idText, Satellite& out, int& comparisons) const {
    std::string id = upper(trim(idText));
    comparisons = 0;
    if (id.empty()) return {false, "Satellite ID cannot be empty."};
    if (idIndex.empty()) return {false, EMPTY_LIST};
    Satellite** s = idIndex.find(id, &comparisons);
    if (!s) return {false, NOT_FOUND};
    out = **s;
    return {true, "Found " + id + " after " + std::to_string(comparisons) + " comparison(s); tree height is "
                  + std::to_string(idIndex.height()) + "."};
}

void FleetController::forEachIndexNode(
    const std::function<void(const std::string&, SatStatus, int, int, int, int, int)>& fn) const {
    idIndex.layout([&](const std::string& key, Satellite* s, int depth, int x, int lx, int rx, int bal) {
        fn(key, s->status, depth, x, lx, rx, bal);
    });
}

void FleetController::forEachIndexPath(const std::string& id,
                                       const std::function<void(const std::string&)>& fn) const {
    idIndex.searchPath(upper(trim(id)), fn);
}

void FleetController::forEachIndexInOrder(const std::function<void(const std::string&)>& fn) const {
    idIndex.inOrder([&](const std::string& key, Satellite*) { fn(key); });
}

void FleetController::forEachIndexPreOrder(const std::function<void(const std::string&)>& fn) const {
    idIndex.preOrder([&](const std::string& key, Satellite*) { fn(key); });
}

// ============================================================ Mission Log

Result FleetController::makeLog(const std::string& satIdText, const std::string& type,
                                const std::string& note, LogEntry& out) {
    std::string satId = upper(trim(satIdText));
    if (satId.empty()) return {false, "Choose a satellite."};
    if (!idIndex.find(satId)) return {false, NO_SAT};
    if (!validEventType(type)) return {false, "Choose a valid event type."};
    if (trim(note).empty()) return {false, "Note cannot be empty."};
    out.logNo = nextLogNo++;
    out.satId = satId;
    out.type = type;
    out.note = trim(note);
    out.timestamp = nowUtc();
    return {true, ""};
}

Result FleetController::appendLog(const std::string& satId, const std::string& type, const std::string& note) {
    LogEntry e;
    Result r = makeLog(satId, type, note, e);
    if (!r.ok) return r;
    missionLog.pushBack(e);
    return {true, "Entry #" + std::to_string(e.logNo) + " added."};
}

Result FleetController::insertLogAfterCurrent(const std::string& satId, const std::string& type,
                                              const std::string& note) {
    LogEntry e;
    Result r = makeLog(satId, type, note, e);
    if (!r.ok) return r;
    if (missionLog.empty()) {
        missionLog.pushBack(e);
        return {true, "Entry #" + std::to_string(e.logNo) + " added."};
    }
    int after = missionLog.current()->logNo;
    missionLog.insertAfterCurrent(e);
    return {true, "Entry #" + std::to_string(e.logNo) + " inserted after #" + std::to_string(after) + "."};
}

Result FleetController::editCurrentNote(const std::string& note) {
    LogEntry* e = missionLog.current();
    if (!e) return {false, EMPTY_LIST};
    if (trim(note).empty()) return {false, "Note cannot be empty."};
    e->note = trim(note);
    return {true, "Entry #" + std::to_string(e->logNo) + " updated."};
}

Result FleetController::deleteCurrentLog() {
    LogEntry* e = missionLog.current();
    if (!e) return {false, EMPTY_LIST};
    int no = e->logNo;
    missionLog.removeCurrent();
    return {true, "Entry #" + std::to_string(no) + " deleted."};
}

Result FleetController::logFirst() {
    if (!missionLog.moveFirst()) return {false, EMPTY_LIST};
    return {true, "Moved to the first entry."};
}

Result FleetController::logLast() {
    if (!missionLog.moveLast()) return {false, EMPTY_LIST};
    return {true, "Moved to the last entry."};
}

Result FleetController::logPrev() {
    if (missionLog.empty()) return {false, EMPTY_LIST};
    if (!missionLog.movePrev()) return {false, "Already at the first entry."};
    return {true, "Moved to the previous entry."};
}

Result FleetController::logNext() {
    if (missionLog.empty()) return {false, EMPTY_LIST};
    if (!missionLog.moveNext()) return {false, "Already at the last entry."};
    return {true, "Moved to the next entry."};
}

bool FleetController::selectLog(int logNo) {
    return missionLog.selectIf([&](const LogEntry& e) { return e.logNo == logNo; });
}

bool FleetController::currentLog(LogEntry& out) const {
    const LogEntry* e = missionLog.current();
    if (!e) return false;
    out = *e;
    return true;
}

int FleetController::countByEventType(const std::string& type) const {
    return missionLog.countIf([&](const LogEntry& e) { return e.type == type; });
}

void FleetController::forEachLog(bool newestFirst, const std::string& satFilter,
                                 const std::function<void(const LogEntry&)>& fn) const {
    std::string f = upper(trim(satFilter));
    auto visit = [&](const LogEntry& e) {
        if (f.empty() || e.satId.find(f) != std::string::npos) fn(e);
    };
    if (newestFirst) missionLog.forEachReverse(visit);   // walk prev pointers from the tail
    else missionLog.forEach(visit);
}

void FleetController::forEachRecentLog(int limit, const std::function<void(const LogEntry&)>& fn) const {
    int n = 0;
    missionLog.forEachReverse([&](const LogEntry& e) {
        if (n++ < limit) fn(e);
    });
}

// ============================================================ Duty Roster

Result FleetController::addOperator(const std::string& nameText, const std::string& stationText, Shift shift) {
    std::string name = trim(nameText), station = trim(stationText);
    if (name.empty()) return {false, "Operator name cannot be empty."};
    if (station.empty()) return {false, "Station cannot be empty."};
    VertexKind k;
    if (!network.kindOf(station, k) || k != VertexKind::Station)
        return {false, "No such ground station in the network."};
    std::string key = lower(name);
    if (operatorIndex.find(key)) return {false, "An operator with that name already exists."};   // O(1)
    bool wasEmpty = roster.empty();
    Operator* stored = roster.add({name, station, shift});   // circular list
    operatorIndex.insert(key, stored);                        // hash index
    return {true, name + (wasEmpty ? " added and is now on duty." : " added to the rotation.")};
}

Result FleetController::updateOperator(const std::string& nameText, const std::string& stationText, Shift shift) {
    std::string name = trim(nameText), station = trim(stationText);
    if (roster.empty()) return {false, EMPTY_LIST};
    if (name.empty()) return {false, "Operator name cannot be empty."};
    if (station.empty()) return {false, "Station cannot be empty."};
    VertexKind k;
    if (!network.kindOf(station, k) || k != VertexKind::Station)
        return {false, "No such ground station in the network."};
    Operator** op = operatorIndex.find(lower(name));
    if (!op) return {false, NOT_FOUND};
    (*op)->station = station;
    (*op)->shift = shift;
    return {true, (*op)->name + " updated."};
}

Result FleetController::removeOperator(const std::string& nameText) {
    std::string key = lower(trim(nameText));
    if (roster.empty()) return {false, EMPTY_LIST};
    if (key.empty()) return {false, "Operator name cannot be empty."};
    if (!operatorIndex.find(key)) return {false, NOT_FOUND};
    const Operator* duty = roster.current();
    bool wasOnDuty = duty && lower(duty->name) == key;
    Operator removed;
    roster.removeIf([&](const Operator& o) { return lower(o.name) == key; }, &removed);
    operatorIndex.remove(key);
    std::string msg = removed.name + " removed.";
    if (wasOnDuty) {
        const Operator* next = roster.current();
        msg += next ? " Duty passed to " + next->name + "." : " Nobody is on duty now.";
    }
    return {true, msg};
}

Result FleetController::rotateShift() {
    if (roster.empty()) return {false, EMPTY_LIST};
    if (roster.size() == 1) {
        roster.rotate();   // cur->next is itself
        return {true, "Only one operator: " + roster.current()->name + " stays on duty."};
    }
    roster.rotate();
    const Operator* o = roster.current();
    return {true, "Duty passed to " + o->name + " (" + shiftName(o->shift) + ", " + o->station + ")."};
}

bool FleetController::onDuty(Operator& out) const {
    const Operator* o = roster.current();
    if (!o) return false;
    out = *o;
    return true;
}

bool FleetController::getOperator(const std::string& name, Operator& out) const {
    Operator** o = operatorIndex.find(lower(trim(name)));
    if (!o) return false;
    out = **o;
    return true;
}

int FleetController::countByShift(Shift s) const {
    return roster.countIf([&](const Operator& o) { return o.shift == s; });
}

void FleetController::forEachOperatorFromDuty(const std::function<void(const Operator&)>& fn) const {
    roster.forEachFromCurrent(fn);
}

void FleetController::forEachOperatorFromHead(const std::function<void(const Operator&)>& fn) const {
    roster.forEach(fn);
}

int FleetController::hashBucketOf(const std::string& name) const {
    return operatorIndex.indexOf(lower(trim(name)));
}

// ============================================================ Command Queue

Result FleetController::queueCommand(const std::string& satIdText, const std::string& text) {
    std::string satId = upper(trim(satIdText));
    if (satId.empty()) return {false, "Choose a satellite."};
    Satellite** s = idIndex.find(satId);
    if (!s) return {false, NO_SAT};
    if ((*s)->status == SatStatus::Decommissioned)
        return {false, "Commands cannot be sent to a decommissioned satellite."};
    if (trim(text).empty()) return {false, "Command text cannot be empty."};
    Command c{nextCmdNo++, satId, trim(text), nowUtc()};
    commands.enqueue(c);
    return {true, "Command #" + std::to_string(c.cmdNo) + " scheduled (position " +
                  std::to_string(commands.size()) + " in line)."};
}

Result FleetController::sendNextCommand() {
    Command* front = commands.peek();
    if (!front) return {false, EMPTY_LIST};

    Satellite** sp = idIndex.find(front->satId);
    if (!sp) {
        Command dropped;
        commands.dequeue(dropped);
        return {false, "Command #" + std::to_string(dropped.cmdNo) + " discarded: " + dropped.satId +
                       " is no longer in the registry."};
    }
    if ((*sp)->status == SatStatus::Decommissioned) {
        Command dropped;
        commands.dequeue(dropped);
        LogEntry w;
        w.logNo = nextLogNo++;
        w.satId = dropped.satId;
        w.type = "Warning";
        w.timestamp = nowUtc();
        w.note = "Command #" + std::to_string(dropped.cmdNo) + " cancelled: satellite is decommissioned";
        missionLog.pushBack(w);
        return {false, "Command #" + std::to_string(dropped.cmdNo) +
                       " cancelled: the satellite is decommissioned. A warning was logged."};
    }

    Operator op;
    if (!onDuty(op)) return {false, "No operator is on duty. Add one on the Duty Roster page."};

    // Route the uplink through the network: Dijkstra from the operator's station.
    std::string route;
    SinglyLinkedList<Visit> hops;
    int ms = network.shortestPath(op.station, front->satId,
        [this](const std::string& n) { return isBlocked(n); },
        [&](const std::string& n, int cum) {
            if (!route.empty()) route += " → ";
            route += n;
            hops.pushBack({n, cum});
        });
    if (ms < 0)
        return {false, "No communication path from " + op.station + " to " + front->satId +
                       ". Add a link on the Comms Network page."};

    Command sent;
    commands.dequeue(sent);
    LogEntry e;
    e.logNo = nextLogNo++;
    e.satId = sent.satId;
    e.type = "Command";
    e.timestamp = nowUtc();
    e.note = sent.text + " \u00b7 sent by " + op.name + " via " + route + " (" + std::to_string(ms) + " ms)";
    missionLog.pushBack(e);

    highlight.clear();
    hops.forEach([&](const Visit& v) { highlight.pushBack(v); });
    hlMode = 1;
    lastUplinkText = "#" + std::to_string(sent.cmdNo) + " to " + sent.satId + ": " + route + " (" +
                     std::to_string(ms) + " ms)";
    return {true, "Command #" + std::to_string(sent.cmdNo) + " sent to " + sent.satId + " via " + route +
                  " (" + std::to_string(ms) + " ms)."};
}

bool FleetController::planUplink(std::string& station, std::string& route, int& ms) const {
    const Command* c = commands.peek();
    Operator op;
    route.clear();
    ms = -1;
    if (!c || !onDuty(op)) return false;
    station = op.station;
    ms = network.shortestPath(op.station, c->satId,
        [this](const std::string& n) { return isBlocked(n); },
        [&](const std::string& n, int) {
            if (!route.empty()) route += " \u2192 ";
            route += n;
        });
    return ms >= 0;
}

bool FleetController::peekCommand(Command& out) const {
    const Command* c = commands.peek();
    if (!c) return false;
    out = *c;
    return true;
}

void FleetController::forEachCommand(const std::function<void(const Command&)>& fn) const {
    commands.forEach(fn);
}

// ============================================================ Communications Network

Result FleetController::addStation(const std::string& nameText) {
    std::string name = trim(nameText);
    if (name.empty()) return {false, "Station name cannot be empty."};
    if (name.size() < 2 || name.size() > 20) return {false, "Station name must be 2 to 20 characters."};
    if (network.hasVertex(name) || idIndex.find(upper(name)))
        return {false, "A node with that name already exists."};
    network.addVertex(name, VertexKind::Station);
    clearNetworkHighlight();
    return {true, "Ground station " + name + " added to the network."};
}

Result FleetController::removeStation(const std::string& nameText) {
    std::string name = trim(nameText);
    if (network.vertexCount() == 0) return {false, EMPTY_LIST};
    VertexKind k;
    if (!network.kindOf(name, k)) return {false, NOT_FOUND};
    if (k != VertexKind::Station)
        return {false, "Satellites leave the network when they are deleted from the registry."};
    int staff = roster.countIf([&](const Operator& o) { return o.station == name; });
    if (staff > 0)
        return {false, std::to_string(staff) + " operator(s) work at " + name +
                       ". Move them to another station first."};
    network.removeVertex(name);
    clearNetworkHighlight();
    return {true, "Ground station " + name + " and its links removed."};
}

Result FleetController::addLink(const std::string& aText, const std::string& bText, const std::string& latencyText) {
    std::string a = trim(aText), b = trim(bText);
    if (!network.hasVertex(a) || !network.hasVertex(b)) return {false, "No such node in the network."};
    if (a == b) return {false, "A link needs two different nodes."};
    int ms = 0;
    if (!parseInt(latencyText, ms) || ms < 1 || ms > 100000)
        return {false, "Latency must be a whole number from 1 to 100000 ms."};
    if (network.hasEdge(a, b)) return {false, "Those nodes are already linked."};
    network.addEdge(a, b, ms);
    clearNetworkHighlight();
    return {true, "Link " + a + " ↔ " + b + " (" + std::to_string(ms) + " ms) added."};
}

Result FleetController::removeLink(const std::string& aText, const std::string& bText) {
    std::string a = trim(aText), b = trim(bText);
    if (network.edgeCount() == 0) return {false, EMPTY_LIST};
    if (!network.removeEdge(a, b)) return {false, "No link between those nodes."};
    clearNetworkHighlight();
    return {true, "Link " + a + " ↔ " + b + " removed."};
}

Result FleetController::findRoute(const std::string& fromText, const std::string& toText) {
    std::string from = trim(fromText), to = trim(toText);
    if (network.vertexCount() == 0) return {false, EMPTY_LIST};
    if (!network.hasVertex(from) || !network.hasVertex(to)) return {false, "No such node in the network."};
    if (from == to) return {false, "Choose two different nodes."};
    if (isBlocked(from)) return {false, from + " is decommissioned and cannot carry traffic."};
    if (isBlocked(to)) return {false, to + " is decommissioned and cannot carry traffic."};
    highlight.clear();
    std::string route;
    int ms = network.shortestPath(from, to,
        [this](const std::string& n) { return isBlocked(n); },
        [&](const std::string& n, int cum) {
            if (!route.empty()) route += " → ";
            route += n;
            highlight.pushBack({n, cum});
        });
    if (ms < 0) {
        hlMode = 0;
        return {false, "No communication path from " + from + " to " + to + "."};
    }
    hlMode = 1;
    return {true, "Fastest route: " + route + " (" + std::to_string(ms) + " ms)."};
}

Result FleetController::traverse(const std::string& fromText, bool depthFirst) {
    std::string from = trim(fromText);
    if (network.vertexCount() == 0) return {false, EMPTY_LIST};
    if (!network.hasVertex(from)) return {false, "No such node in the network."};
    if (isBlocked(from)) return {false, from + " is decommissioned and cannot carry traffic."};
    highlight.clear();
    std::string order;
    int maxLevel = 0;
    auto blocked = [this](const std::string& n) { return isBlocked(n); };
    auto visit = [&](const std::string& n, int v) {
        if (!order.empty()) order += ", ";
        order += n;
        highlight.pushBack({n, v});
        if (v > maxLevel) maxLevel = v;
    };
    int reached = depthFirst ? network.dfs(from, blocked, visit) : network.bfs(from, blocked, visit);
    hlMode = depthFirst ? 3 : 2;
    if (depthFirst)
        return {true, "Link trace from " + from + " visited " + std::to_string(reached) + " nodes."};
    return {true, std::to_string(reached) + " of " + std::to_string(network.vertexCount()) + " nodes reachable from " +
                  from + ", up to " + std::to_string(maxLevel) + " hop" + (maxLevel == 1 ? "" : "s") + " away."};
}

void FleetController::clearNetworkHighlight() {
    highlight.clear();
    hlMode = 0;
}

int FleetController::stationCount() const {
    int c = 0;
    network.forEachVertex([&](const std::string&, VertexKind k, int) { if (k == VertexKind::Station) ++c; });
    return c;
}

void FleetController::forEachNode(const std::function<void(const std::string&, bool, int, bool)>& fn) const {
    network.forEachVertex([&](const std::string& n, VertexKind k, int degree) {
        fn(n, k == VertexKind::Station, degree, isBlocked(n));
    });
}

void FleetController::forEachLink(const std::function<void(const std::string&, const std::string&, int)>& fn) const {
    network.forEachEdge(fn);
}

void FleetController::forEachStation(const std::function<void(const std::string&)>& fn) const {
    network.forEachVertex([&](const std::string& n, VertexKind k, int) {
        if (k == VertexKind::Station) fn(n);
    });
}

void FleetController::forEachHighlight(const std::function<void(const std::string&, int)>& fn) const {
    highlight.forEach([&](const Visit& v) { fn(v.name, v.value); });
}

void FleetController::forEachNeighbour(const std::string& name,
                                       const std::function<void(const std::string&, int)>& fn) const {
    network.forEachNeighbour(name, fn);
}
