// FleetController.h - the middle layer.
// Owns every data structure, validates input, applies the rules between modules,
// and returns {ok, message}. The GUI never sees a node: data flows out through
// std::function callbacks while the controller walks its own structures.
#pragma once
#include <functional>
#include <string>

#include "../core/Models.h"
#include "../core/SinglyLinkedList.h"
#include "../core/DoublyLinkedList.h"
#include "../core/CircularLinkedList.h"
#include "../core/QueueStack.h"
#include "../core/AVLTree.h"
#include "../core/HashTable.h"
#include "../core/Graph.h"

struct Result {
    bool ok;
    std::string message;
};

class FleetController {
public:
    FleetController() = default;
    FleetController(const FleetController&) = delete;
    FleetController& operator=(const FleetController&) = delete;

    void loadSampleData();

    // ---------- Satellite Registry: singly linked list + AVL index + undo stack
    Result addSatellite(const std::string& id, const std::string& name, Orbit orbit,
                        const std::string& yearText, SatStatus status);
    Result updateSatellite(const std::string& id, const std::string& name, Orbit orbit,
                           const std::string& yearText, SatStatus status);
    Result deleteSatellite(const std::string& id);
    Result undo();
    bool canUndo() const { return !undoStack.empty(); }
    std::string undoLabel() const;
    Result sortRegistry(int key);  // 0 ID, 1 Name, 2 Launch year, 3 Orbit, 4 Status

    bool satelliteExists(const std::string& id) const;
    bool getSatellite(const std::string& id, Satellite& out) const;
    int satelliteCount() const { return registry.size(); }
    int countByStatus(SatStatus s) const;
    int countByOrbit(Orbit o) const;
    int logCountFor(const std::string& id) const;
    int pendingCommandsFor(const std::string& id) const;
    int linkCountFor(const std::string& id) const;
    void forEachSatellite(const std::function<void(const Satellite&)>& fn) const;
    int searchSatellites(const std::string& query,
                         const std::function<void(const Satellite&)>& fn) const;

    // ---------- Satellite ID Index: AVL tree
    Result findInIndex(const std::string& id, Satellite& out, int& comparisons) const;
    int indexSize() const { return idIndex.size(); }
    int indexHeight() const { return idIndex.height(); }
    int indexRotations() const { return idIndex.rotationCount(); }
    // fn(id, status, depth, x, leftX, rightX, balance)
    void forEachIndexNode(const std::function<void(const std::string&, SatStatus, int, int, int, int, int)>& fn) const;
    void forEachIndexPath(const std::string& id, const std::function<void(const std::string&)>& fn) const;
    void forEachIndexInOrder(const std::function<void(const std::string&)>& fn) const;
    void forEachIndexPreOrder(const std::function<void(const std::string&)>& fn) const;

    // ---------- Mission Log: doubly linked list
    Result appendLog(const std::string& satId, const std::string& type, const std::string& note);
    Result insertLogAfterCurrent(const std::string& satId, const std::string& type, const std::string& note);
    Result editCurrentNote(const std::string& note);
    Result deleteCurrentLog();
    Result logFirst();
    Result logPrev();
    Result logNext();
    Result logLast();
    bool selectLog(int logNo);
    bool currentLog(LogEntry& out) const;
    int logSize() const { return missionLog.size(); }
    int countByEventType(const std::string& type) const;
    void forEachLog(bool newestFirst, const std::string& satFilter,
                    const std::function<void(const LogEntry&)>& fn) const;
    void forEachRecentLog(int limit, const std::function<void(const LogEntry&)>& fn) const;

    // ---------- Duty Roster: circular linked list + hash table index
    Result addOperator(const std::string& name, const std::string& station, Shift shift);
    Result updateOperator(const std::string& name, const std::string& station, Shift shift);
    Result removeOperator(const std::string& name);
    Result rotateShift();
    bool onDuty(Operator& out) const;
    bool getOperator(const std::string& name, Operator& out) const;
    int operatorCount() const { return roster.size(); }
    int countByShift(Shift s) const;
    void forEachOperatorFromDuty(const std::function<void(const Operator&)>& fn) const;
    void forEachOperatorFromHead(const std::function<void(const Operator&)>& fn) const;
    int hashBucketCount() const { return operatorIndex.buckets_(); }
    int hashUsedBuckets() const { return operatorIndex.usedBuckets(); }
    int hashLongestChain() const { return operatorIndex.longestChain(); }
    int hashBucketOf(const std::string& name) const;

    // ---------- Command Queue: queue (FIFO)
    Result queueCommand(const std::string& satId, const std::string& text);
    Result sendNextCommand();
    bool peekCommand(Command& out) const;
    int pendingCommands() const { return commands.size(); }
    void forEachCommand(const std::function<void(const Command&)>& fn) const;
    std::string lastUplink() const { return lastUplinkText; }
    // Route the front command would take right now (read-only Dijkstra run).
    bool planUplink(std::string& station, std::string& route, int& ms) const;

    // ---------- Communications Network: graph
    Result addStation(const std::string& name);
    Result removeStation(const std::string& name);
    Result addLink(const std::string& a, const std::string& b, const std::string& latencyText);
    Result removeLink(const std::string& a, const std::string& b);
    Result findRoute(const std::string& from, const std::string& to);       // Dijkstra
    Result traverse(const std::string& from, bool depthFirst);              // BFS / DFS
    void clearNetworkHighlight();
    int vertexCount() const { return network.vertexCount(); }
    int linkCount() const { return network.edgeCount(); }
    int stationCount() const;
    // fn(name, isStation, degree, blocked)
    void forEachNode(const std::function<void(const std::string&, bool, int, bool)>& fn) const;
    void forEachLink(const std::function<void(const std::string&, const std::string&, int)>& fn) const;
    void forEachStation(const std::function<void(const std::string&)>& fn) const;
    void forEachNeighbour(const std::string& name, const std::function<void(const std::string&, int)>& fn) const;
    // Highlight produced by the last findRoute / traverse.
    // mode: 0 none, 1 route, 2 BFS, 3 DFS. fn(name, value) value = cumulative ms or level/order
    int highlightMode() const { return hlMode; }
    void forEachHighlight(const std::function<void(const std::string&, int)>& fn) const;

    static std::string nowUtc();
    static int currentYear();

private:
    struct UndoAction {
        enum Kind { Added, Deleted, Updated } kind = Added;
        Satellite sat;    // added record, deleted record, or values before an update
        int index = 0;    // position the deleted record had
        std::string links;  // deleted satellite's links, "name<TAB>ms<NEWLINE>" per link
    };
    struct Visit {
        std::string name;
        int value = 0;
    };

    SinglyLinkedList<Satellite> registry;
    AVLTree<std::string, Satellite*> idIndex;   // points into registry nodes
    Stack<UndoAction> undoStack;
    DoublyLinkedList<LogEntry> missionLog;
    CircularLinkedList<Operator> roster;
    HashTable<Operator*> operatorIndex;         // lowercase name -> roster node data
    Queue<Command> commands;
    Graph network;
    SinglyLinkedList<Visit> highlight;          // last route / traversal (for drawing)
    int hlMode = 0;

    int nextLogNo = 1;
    int nextCmdNo = 1;
    std::string lastUplinkText;

    Result validateSatellite(const std::string& id, const std::string& name,
                             const std::string& yearText, int& yearOut) const;
    Result makeLog(const std::string& satId, const std::string& type,
                   const std::string& note, LogEntry& out);
    void restoreSatellite(const Satellite& s, int index);
    void eraseSatellite(const std::string& id);
    bool isBlocked(const std::string& name) const;
};
