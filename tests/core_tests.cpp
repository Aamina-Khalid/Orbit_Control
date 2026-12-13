// core_tests.cpp - console tests for every data structure and the controller rules.
// No Qt needed. Build with sanitizers to catch leaks and bad pointers:
//   g++ -std=c++17 -g -fsanitize=address,undefined -I.. core_tests.cpp ../controller/FleetController.cpp -o core_tests
#include <cstdio>
#include <string>

#include "../core/SinglyLinkedList.h"
#include "../core/DoublyLinkedList.h"
#include "../core/CircularLinkedList.h"
#include "../core/QueueStack.h"
#include "../core/AVLTree.h"
#include "../core/HashTable.h"
#include "../core/MinHeap.h"
#include "../core/Graph.h"
#include "../controller/FleetController.h"

static int passed = 0, failed = 0;
#define CHECK(cond) do { if (cond) ++passed; else { ++failed; std::printf("  FAIL line %d: %s\n", __LINE__, #cond); } } while (0)
#define SECTION(name) std::printf("[%s]\n", name)

static std::string joinSingly(const SinglyLinkedList<int>& l) {
    std::string s;
    l.forEach([&](int v) { s += std::to_string(v) + " "; });
    return s;
}

static void testSingly() {
    SECTION("Singly linked list: delete head, middle, tail; insertAt; merge sort");
    SinglyLinkedList<int> l;
    for (int i = 1; i <= 5; ++i) l.pushBack(i);
    CHECK(joinSingly(l) == "1 2 3 4 5 ");
    CHECK(l.removeIf([](int v) { return v == 1; }));          // head
    CHECK(l.removeIf([](int v) { return v == 3; }));          // middle
    CHECK(l.removeIf([](int v) { return v == 5; }));          // tail
    CHECK(joinSingly(l) == "2 4 ");
    l.pushBack(9);                                            // tail pointer must be right
    CHECK(joinSingly(l) == "2 4 9 ");
    CHECK(!l.removeIf([](int v) { return v == 42; }));        // not found
    l.insertAt(0, 1);
    l.insertAt(2, 3);
    l.insertAt(99, 10);
    CHECK(joinSingly(l) == "1 2 3 4 9 10 ");
    l.mergeSort([](int a, int b) { return a > b; });          // descending
    CHECK(joinSingly(l) == "10 9 4 3 2 1 ");
    l.pushBack(0);                                            // tail fixed after sort
    CHECK(joinSingly(l) == "10 9 4 3 2 1 0 ");
    while (!l.empty()) l.removeIf([](int) { return true; });
    CHECK(l.size() == 0);
    l.pushBack(7);
    CHECK(joinSingly(l) == "7 ");
}

static void testDoubly() {
    SECTION("Doubly linked list: one entry, insert middle, reverse walk, delete current to empty");
    DoublyLinkedList<int> d;
    CHECK(!d.moveNext() && !d.movePrev() && !d.removeCurrent() && d.current() == nullptr);
    d.pushBack(1);
    CHECK(!d.movePrev() && !d.moveNext() && *d.current() == 1);  // one entry
    d.pushBack(3);
    d.moveFirst();
    d.insertAfterCurrent(2);                                     // middle
    std::string fwd, rev;
    d.forEach([&](int v) { fwd += std::to_string(v); });
    d.forEachReverse([&](int v) { rev += std::to_string(v); });
    CHECK(fwd == "123" && rev == "321");
    d.moveLast();
    d.insertAfterCurrent(4);                                     // after tail
    rev.clear();
    d.forEachReverse([&](int v) { rev += std::to_string(v); });
    CHECK(rev == "4321");
    d.moveLast();
    CHECK(d.removeCurrent() && *d.current() == 3);               // tail deleted -> previous
    d.moveFirst();
    CHECK(d.removeCurrent() && *d.current() == 2);               // head deleted -> next
    int n = 0;
    while (d.removeCurrent()) ++n;
    CHECK(n == 2 && d.empty() && d.current() == nullptr);
}

static void testCircular() {
    SECTION("Circular linked list: one node rotate, delete on-duty, last, head, clear");
    CircularLinkedList<int> c;
    CHECK(!c.rotate() && c.current() == nullptr);
    c.add(1);
    CHECK(c.rotate() && *c.current() == 1);                      // one node points to itself
    c.add(2); c.add(3); c.add(4);
    c.rotate(); c.rotate(); c.rotate();
    CHECK(*c.current() == 4);
    c.rotate();
    CHECK(*c.current() == 1);                                    // wraps last -> head
    std::string order;
    c.rotate();                                                  // on duty: 2
    c.forEachFromCurrent([&](int v) { order += std::to_string(v); });
    CHECK(order == "2341");
    CHECK(c.removeIf([](int v) { return v == 2; }));             // on duty removed
    CHECK(*c.current() == 3);
    CHECK(c.removeIf([](int v) { return v == 4; }));             // last removed
    order.clear();
    c.forEach([&](int v) { order += std::to_string(v); });
    CHECK(order == "13");
    CHECK(c.removeIf([](int v) { return v == 1; }));             // head removed
    order.clear();
    c.forEach([&](int v) { order += std::to_string(v); });
    CHECK(order == "3");
    CHECK(c.removeIf([](int v) { return v == 3; }) && c.empty() && c.current() == nullptr);
    c.add(5); c.add(6);
    c.clear();
    CHECK(c.empty());
}

static void testQueueStack() {
    SECTION("Queue FIFO and Stack LIFO, including empty pops");
    Queue<int> q;
    int out = 0;
    CHECK(!q.dequeue(out));
    q.enqueue(1); q.enqueue(2); q.enqueue(3);
    CHECK(q.dequeue(out) && out == 1);
    q.enqueue(4);
    CHECK(q.dequeue(out) && out == 2 && q.dequeue(out) && out == 3 && q.dequeue(out) && out == 4);
    CHECK(q.empty() && !q.dequeue(out));
    q.enqueue(5);
    CHECK(q.dequeue(out) && out == 5);                           // rear reset correctly
    Stack<int> s;
    CHECK(!s.pop(out));
    s.push(1); s.push(2); s.push(3);
    CHECK(s.pop(out) && out == 3 && s.pop(out) && out == 2 && s.size() == 1);
}

// Checks the AVL rule at every node and that in-order is sorted.
static bool avlValid(const AVLTree<int, int>& t) {
    bool ok = true;
    t.layout([&](int, int, int, int, int, int, int bal) { if (bal < -1 || bal > 1) ok = false; });
    int prev = -1;
    t.inOrder([&](int k, int) { if (k <= prev) ok = false; prev = k; });
    return ok;
}

static void testAVL() {
    SECTION("AVL tree: rotations, balance after every insert/delete, search, sorted in-order");
    AVLTree<int, int> t;
    for (int i = 1; i <= 7; ++i) t.insert(i, i * 10);         // sorted input: a plain BST would be a chain
    CHECK(t.height() == 3 && avlValid(t));                     // AVL keeps it at log2(7)+1
    CHECK(!t.insert(4, 0));                                    // duplicate
    int cmp = 0;
    CHECK(t.find(7, &cmp) && *t.find(7) == 70 && cmp <= 3);
    CHECK(t.find(99) == nullptr);
    CHECK(t.remove(4) && !t.remove(4) && avlValid(t));        // root with two children

    // Random stress test: 4000 inserts/deletes, AVL rule checked as we go.
    unsigned seed = 12345;
    bool allValid = true;
    for (int step = 0; step < 4000; ++step) {
        seed = seed * 1103515245u + 12345u;
        int k = static_cast<int>((seed >> 8) % 200);
        if ((seed >> 20) & 1) t.insert(k, k);
        else t.remove(k);
        if (step % 50 == 0 && !avlValid(t)) allValid = false;
    }
    int counted = 0;
    t.inOrder([&](int, int) { ++counted; });
    CHECK(allValid && avlValid(t));
    CHECK(counted == t.size());
    int log2n = 0;
    for (int n = t.size() + 1; n > 1; n /= 2) ++log2n;
    CHECK(t.height() <= 2 * log2n);                            // height stays logarithmic
    t.clear();
    CHECK(t.empty() && t.height() == 0);
}

static void testHash() {
    SECTION("Hash table: insert, duplicate, find, remove, rehash");
    HashTable<int> h(3);
    for (int i = 0; i < 40; ++i) CHECK(h.insert("op" + std::to_string(i), i));
    CHECK(!h.insert("op5", 0));
    CHECK(h.buckets_() > 3);                                   // rehashed
    CHECK(h.find("op17") && *h.find("op17") == 17);
    CHECK(h.remove("op17") && !h.find("op17") && !h.remove("op17"));
    CHECK(h.size() == 39);
}

static void testHeap() {
    SECTION("Min-heap: pops in ascending order, grows past capacity");
    MinHeap<int> m(2);
    int vals[] = {9, 4, 7, 1, 8, 2, 6, 3, 5, 0};
    for (int v : vals) m.push(v);
    int out = -1, last = -1;
    bool sorted = true;
    int n = 0;
    while (m.pop(out)) { if (out < last) sorted = false; last = out; ++n; }
    CHECK(sorted && n == 10);
}

static void testGraph() {
    SECTION("Graph: adjacency list, Dijkstra, BFS levels, DFS, blocked nodes, vertex removal");
    Graph g;
    g.addVertex("A", VertexKind::Station);
    g.addVertex("B", VertexKind::Satellite);
    g.addVertex("C", VertexKind::Satellite);
    g.addVertex("D", VertexKind::Satellite);
    CHECK(g.addEdge("A", "B", 10) && g.addEdge("B", "C", 10) && g.addEdge("A", "C", 50) && g.addEdge("C", "D", 5));
    CHECK(!g.addEdge("A", "B", 1) && !g.addEdge("A", "A", 1) && !g.addEdge("A", "Z", 1));
    CHECK(g.edgeCount() == 4);
    std::string path;
    auto none = [](const std::string&) { return false; };
    int ms = g.shortestPath("A", "D", none, [&](const std::string& n, int) { path += n; });
    CHECK(ms == 25 && path == "ABCD");                         // 10+10+5 beats 50+5
    path.clear();
    ms = g.shortestPath("A", "D", [](const std::string& n) { return n == "B"; },
                        [&](const std::string& n, int) { path += n; });
    CHECK(ms == 55 && path == "ACD");                          // B blocked
    std::string bfs;
    int levelD = -1;
    g.bfs("A", none, [&](const std::string& n, int lvl) { bfs += n; if (n == "D") levelD = lvl; });
    CHECK(bfs.size() == 4 && bfs[0] == 'A' && levelD == 2);
    int dfsCount = g.dfs("A", none, [](const std::string&, int) {});
    CHECK(dfsCount == 4);
    CHECK(g.removeVertex("C") && g.edgeCount() == 1 && g.degree("D") == 0);
    ms = g.shortestPath("A", "D", none, [](const std::string&, int) {});
    CHECK(ms == -1);                                           // unreachable
    CHECK(g.removeEdge("A", "B") && g.edgeCount() == 0 && !g.removeEdge("A", "B"));
}

static void testController() {
    SECTION("Controller: validation messages and rules between modules");
    FleetController fc;
    // every action on empty lists
    CHECK(fc.deleteSatellite("ABC").message == "The list is empty.");
    CHECK(fc.logNext().message == "The list is empty.");
    CHECK(fc.deleteCurrentLog().message == "The list is empty.");
    CHECK(fc.editCurrentNote("x").message == "The list is empty.");
    CHECK(fc.rotateShift().message == "The list is empty.");
    CHECK(fc.removeOperator("x").message == "The list is empty.");
    CHECK(fc.sendNextCommand().message == "The list is empty.");
    CHECK(fc.undo().message == "Nothing to undo.");
    CHECK(fc.sortRegistry(0).message == "The list is empty.");

    fc.loadSampleData();
    CHECK(fc.satelliteCount() == 7 && fc.indexSize() == 7);
    CHECK(fc.indexHeight() <= 4);
    CHECK(!fc.canUndo());

    // registry validation
    CHECK(fc.addSatellite("prss-1", "Dup", Orbit::LEO, "2020", SatStatus::Active).message == "ID already exists.");
    CHECK(fc.addSatellite("A!", "X", Orbit::LEO, "2020", SatStatus::Active).message == "ID must be 3 to 10 letters, numbers or dashes.");
    CHECK(fc.addSatellite("ABCDEFGHIJK", "X", Orbit::LEO, "2020", SatStatus::Active).message == "ID must be 3 to 10 letters, numbers or dashes.");
    CHECK(fc.addSatellite("NEW-1", "   ", Orbit::LEO, "2020", SatStatus::Active).message == "Name cannot be empty.");
    CHECK(fc.addSatellite("NEW-1", "X", Orbit::LEO, "1956", SatStatus::Active).message == "Enter a valid launch year.");
    CHECK(fc.addSatellite("NEW-1", "X", Orbit::LEO, "20x0", SatStatus::Active).message == "Enter a valid launch year.");
    CHECK(fc.addSatellite("NEW-1", "X", Orbit::LEO, "3000", SatStatus::Active).message == "Enter a valid launch year.");
    CHECK(fc.addSatellite("islamabad-gs", "X", Orbit::LEO, "2020", SatStatus::Active).ok == false);

    // search
    int hits = fc.searchSatellites("nothing-like-this", [](const Satellite&) {});
    CHECK(hits == 0);
    hits = fc.searchSatellites("paksat", [](const Satellite&) {});
    CHECK(hits == 2);
    Satellite s;
    int cmp = 0;
    CHECK(fc.findInIndex("ZZZ-9", s, cmp).message == "No record found.");
    CHECK(fc.findInIndex("icube-q", s, cmp).ok && s.orbit == Orbit::Lunar);

    // add, undo add
    CHECK(fc.addSatellite("new-1", "New Sat", Orbit::MEO, "2025", SatStatus::Standby).ok);
    CHECK(fc.satelliteExists("NEW-1") && fc.canUndo());
    CHECK(fc.undo().ok && !fc.satelliteExists("NEW-1") && fc.satelliteCount() == 7);

    // delete head, middle, tail + undo delete puts it back in place
    std::string firstId, lastId;
    fc.forEachSatellite([&](const Satellite& x) { if (firstId.empty()) firstId = x.id; lastId = x.id; });
    CHECK(fc.deleteSatellite(firstId).ok);
    CHECK(fc.deleteSatellite("ICUBE-Q").ok);
    CHECK(fc.deleteSatellite(lastId).ok);
    CHECK(fc.satelliteCount() == 4 && fc.indexSize() == 4);
    CHECK(fc.undo().ok && fc.undo().ok && fc.undo().ok);
    std::string order;
    fc.forEachSatellite([&](const Satellite& x) { order += x.id + ","; });
    CHECK(order == "PRSS-1,PAKTES-1A,PAKSAT-MM1,ICUBE-Q,PAKSAT-1R,BADR-B,BADR-1,");
    CHECK(fc.deleteSatellite("NOPE-1").message == "No record found.");

    // update + undo update
    CHECK(fc.updateSatellite("PRSS-1", "Renamed", Orbit::SSO, "2018", SatStatus::Standby).ok);
    CHECK(fc.getSatellite("PRSS-1", s) && s.name == "Renamed");
    CHECK(fc.undo().ok && fc.getSatellite("PRSS-1", s) && s.status == SatStatus::Active);

    // sort
    CHECK(fc.sortRegistry(2).ok);
    std::string years;
    fc.forEachSatellite([&](const Satellite& x) { years += std::to_string(x.launchYear) + ","; });
    CHECK(years == "1990,2001,2011,2018,2018,2024,2024,");
    CHECK(fc.indexSize() == 7);

    // mission log rules
    CHECK(fc.appendLog("GHOST-1", "Telemetry", "x").message == "No such satellite in the registry.");
    CHECK(fc.appendLog("PRSS-1", "Telemetry", "  ").message == "Note cannot be empty.");
    int before = fc.logSize();
    CHECK(fc.logFirst().ok);
    CHECK(fc.logPrev().message == "Already at the first entry.");
    CHECK(fc.insertLogAfterCurrent("PRSS-1", "Telemetry", "inserted").ok);
    LogEntry cur;
    CHECK(fc.currentLog(cur) && cur.note == "inserted");
    std::string newest;
    fc.forEachLog(true, "", [&](const LogEntry& e) { if (newest.empty()) newest = e.note; });
    CHECK(fc.logSize() == before + 1);
    CHECK(fc.logLast().ok && fc.logNext().message == "Already at the last entry.");
    int filtered = 0;
    fc.forEachLog(false, "prss", [&](const LogEntry&) { ++filtered; });
    CHECK(filtered == 3);
    while (fc.deleteCurrentLog().ok) {}
    CHECK(fc.logSize() == 0 && fc.logFirst().message == "The list is empty.");

    // roster: duplicate, unknown station, on-duty delete, single rotate
    CHECK(fc.addOperator("ayesha khan", "Islamabad-GS", Shift::Night).message == "An operator with that name already exists.");
    CHECK(fc.addOperator("New Person", "Mars-GS", Shift::Night).message == "No such ground station in the network.");
    CHECK(fc.addOperator("", "Islamabad-GS", Shift::Night).message == "Operator name cannot be empty.");
    Operator duty;
    CHECK(fc.onDuty(duty) && duty.name == "Ayesha Khan");
    Result r = fc.removeOperator("Ayesha Khan");
    CHECK(r.ok && fc.onDuty(duty) && duty.name == "Bilal Ahmed");
    CHECK(fc.removeStation("Lahore-GS").ok == false);           // operators work there
    fc.removeOperator("Sana Malik");
    fc.removeOperator("Usman Tariq");
    CHECK(fc.operatorCount() == 1);
    CHECK(fc.rotateShift().ok && fc.onDuty(duty) && duty.name == "Bilal Ahmed");
    CHECK(fc.updateOperator("bilal ahmed", "Lahore-GS", Shift::Night).ok);
    CHECK(fc.getOperator("BILAL AHMED", duty) && duty.station == "Lahore-GS");

    // commands: decommissioned, unknown, FIFO + route + log entry
    CHECK(fc.queueCommand("BADR-B", "ping").message == "Commands cannot be sent to a decommissioned satellite.");
    CHECK(fc.queueCommand("GHOST-1", "ping").message == "No such satellite in the registry.");
    CHECK(fc.queueCommand("PRSS-1", "").message == "Command text cannot be empty.");
    CHECK(fc.pendingCommands() == 2);
    r = fc.sendNextCommand();                                   // PRSS-1 from Lahore-GS: direct 38 ms
    CHECK(r.ok && fc.pendingCommands() == 1 && fc.logSize() == 1);
    CHECK(r.message.find("38 ms") != std::string::npos);
    r = fc.sendNextCommand();                                   // ICUBE-Q via relays
    CHECK(r.ok && fc.highlightMode() == 1);
    CHECK(r.message.find("PAKSAT-MM1") != std::string::npos);
    CHECK(fc.sendNextCommand().message == "The list is empty.");

    // command to a satellite decommissioned after queueing
    CHECK(fc.queueCommand("PAKTES-1A", "downlink").ok);
    fc.updateSatellite("PAKTES-1A", "Pakistan Technology Evaluation Satellite", Orbit::SSO, "2018", SatStatus::Decommissioned);
    r = fc.sendNextCommand();
    CHECK(!r.ok && fc.pendingCommands() == 0);

    // network
    CHECK(fc.addStation("Karachi-GS").ok);
    CHECK(fc.addStation("Karachi-GS").message == "A node with that name already exists.");
    CHECK(fc.addLink("Karachi-GS", "PRSS-1", "abc").message == "Latency must be a whole number from 1 to 100000 ms.");
    CHECK(fc.addLink("Karachi-GS", "Karachi-GS", "5").message == "A link needs two different nodes.");
    CHECK(fc.addLink("Karachi-GS", "Islamabad-GS", "12").ok);
    CHECK(fc.findRoute("Karachi-GS", "BADR-B").message == "BADR-B is decommissioned and cannot carry traffic.");
    CHECK(fc.findRoute("Karachi-GS", "PRSS-1").ok);
    CHECK(fc.traverse("Karachi-GS", false).ok && fc.highlightMode() == 2);
    CHECK(fc.traverse("Karachi-GS", true).ok && fc.highlightMode() == 3);
    CHECK(fc.removeLink("Karachi-GS", "Islamabad-GS").ok);
    CHECK(fc.findRoute("Karachi-GS", "PRSS-1").message == "No communication path from Karachi-GS to PRSS-1.");
    CHECK(fc.removeStation("PRSS-1").message == "Satellites leave the network when they are deleted from the registry.");
    CHECK(fc.removeStation("Karachi-GS").ok);
    int links = fc.linkCount();
    CHECK(fc.deleteSatellite("PAKSAT-MM1").ok && fc.linkCount() < links);   // its links go with it
}

int main() {
    testSingly();
    testDoubly();
    testCircular();
    testQueueStack();
    testAVL();
    testHash();
    testHeap();
    testGraph();
    testController();
    std::printf("\n%d checks passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
