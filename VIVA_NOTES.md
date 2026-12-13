# Viva and demo notes (team only)

The app is written as a real product, so the screens use plain words like "Mission log" and "Hand over to next shift". These notes map every screen to the data structure behind it, give a demo script, list the screenshots, and prepare the viva answers.

## 1. Where each structure lives

| Structure | File | Screen and actions that use it | Key controller functions |
|---|---|---|---|
| Singly linked list (head, tail) | `core/SinglyLinkedList.h` | Satellites list; Add (tail), Delete (head/middle/tail), Sort | `addSatellite`, `deleteSatellite`, `sortRegistry`, `searchSatellites` |
| Merge sort | `SinglyLinkedList::mergeSort` | Sort menu on the Satellites page | `sortRegistry` |
| AVL tree | `core/AVLTree.h` | "Find a satellite by ID" box; every ID check; Ctrl+I inspector | `findInIndex`, `satelliteExists`, `getSatellite` |
| Stack | `core/QueueStack.h` | Undo button and the Undo in toasts; also DFS and route rebuilding | `undo`, `Graph::dfs`, `Graph::shortestPath` |
| Doubly linked list (cursor) | `core/DoublyLinkedList.h` | Mission log: step buttons, Insert after, Edit note, Delete entry, Newest first | `appendLog`, `insertLogAfterCurrent`, `deleteCurrentLog`, `logPrev`… |
| Circular linked list | `core/CircularLinkedList.h` | Duty roster: Hand over, rotation wheel, team order | `rotateShift`, `removeOperator`, `forEachOperatorFromDuty` |
| Hash table | `core/HashTable.h` | Duplicate-name check and Edit/Remove lookups on the Duty roster | `addOperator`, `updateOperator`, `getOperator` |
| Queue | `core/QueueStack.h` | Commands: Schedule (enqueue) and Send now (dequeue); BFS | `queueCommand`, `sendNextCommand`, `Graph::bfs` |
| Graph (adjacency list) | `core/Graph.h` | Network map, Connections table, Add/Remove link and station | `addLink`, `removeLink`, `addStation`, `removeStation` |
| Min-heap | `core/MinHeap.h` | Inside Dijkstra: Fastest route, and the route of every Send now | `findRoute`, `sendNextCommand`, `planUplink` |

**The GUI never stores data.** Tables are cleared and refilled by walking the structures in `refreshAll()`. The painted views (constellation, map, wheel, charts, timelines) get a callback and walk the structures every time they repaint.

## 2. Demo video script (about 6 minutes)

1. **Overview (30 s).** Show the key figures and the live constellation, which reads the fleet list through a callback. Then show the operator on duty and the recent activity, which walks the log backwards from the tail.
2. **Satellites (90 s).**
   - Open *Add satellite* and try a duplicate ID (PRSS-1), the invalid ID `A!`, an empty name and the year 1800. Each error appears inside the dialog.
   - Add `NEW-1`, then point at the toast with Undo.
   - Search `zzz` to show "No record found".
   - Click PRSS-1 and press Delete; the warning shows the counts. Then delete ICUBE-Q (middle) and the last row (tail).
   - Press Undo three times, then Sort by launch year.
3. **Find by ID (20 s).** Type `icube-q` in the header box and press Enter. Then type `ZZZ-9` to show "No record found.".
4. **Index inspector (30 s).** Press Ctrl+I and find ICUBE-Q: 3 steps in the tree against 4 by scanning the list. Point out the balance values and the sorted ID order.
5. **Mission log (60 s).**
   - New entry for GHOST-1: "No such satellite in the registry.".
   - First, then Previous: "Already at the first entry.".
   - Insert after, then tick Newest first.
   - Last, then Next: "Already at the last entry.".
   - Delete until the log is empty, then press Edit note and Delete entry: "The list is empty.".
6. **Duty roster (45 s).**
   - Hand over twice and watch the wheel.
   - Remove the operator on duty; the warning says who takes over.
   - Remove down to one operator and hand over: it stays with that operator.
   - Try to add a duplicate name.
7. **Commands (45 s).**
   - Schedule a command for BADR-B: refused, because the satellite is retired.
   - Send now twice. The ICUBE-Q command goes through the PAKSAT-MM1 relay; show the route and the new log entry.
   - Send now on the empty queue: "The list is empty.".
8. **Network (60 s).**
   - The last uplink route is already lit on the map.
   - Run Fastest route, Reachability (hop badges) and Link trace (order badges).
   - Add a Karachi-GS station and a 12 ms link, and route from it. Remove the link and show "No communication path".

## 3. Screenshot checklist (files in `screenshots/`)

| Brief requirement | File |
|---|---|
| Every page | `01_overview` … `06_network` |
| Duplicate / invalid ID, empty name, bad year | `10_add_satellite_error` (one shown; the demo shows all four) |
| Add with Undo | `11_added_with_undo_toast` |
| Search with no result | `12_search_no_result` |
| Delete warning with counts | `14_delete_confirm` |
| Satellite detail | `13_satellite_detail` |
| Log entry for an unknown satellite | `15_log_entry_error` |
| Insert in the middle + newest first | `16_log_newest_first` |
| Delete current until empty | `17_log_empty` |
| Delete the operator on duty | `18_remove_on_duty_confirm` |
| Circular list with one operator | `19_roster_one_operator` |
| Commands sent (queue + log) | `20_commands_sent` |
| Dijkstra / BFS | `21_network_last_uplink`, `22_network_fastest_route`, `23_network_reachability` |
| Tree index | `24_index_inspector` |

These were rendered on Linux. Retake them on Windows with `OrbitControl --screenshots shots` for the pages; for dialogs and states, use Win+Shift+S during the demo run.

## 4. Viva answers

**Why a singly linked list for the fleet?**
Satellites are added at the end and listed front to back. Because a `tail` pointer is kept, adding is O(1).

**What happens when the head is deleted?**
`head = head->next`. If the list had one node, `tail` also becomes `nullptr`. Then the node is freed. See `removeIf`, which handles the head, middle and tail cases.

**What is the search complexity?**
A name or partial search scans the list, so it is O(n). Find by ID uses the AVL tree, so it is O(log n).

**Why both a list and a tree?**
The list keeps the user's order and can be sorted. The tree gives fast lookup and sorted order. The tree stores a *pointer* to the record inside the list node, so the data is not duplicated.

**How does the AVL tree stay balanced?**
For every node, the heights of its two subtrees differ by at most 1. After each insert or delete we walk back up the path, and any node that has become 2 out of balance is fixed with a rotation:

- Left-Left case: rotate right.
- Right-Right case: rotate left.
- Left-Right case: rotate the child left, then the node right.
- Right-Left case: rotate the child right, then the node left.

**How do you delete a tree node that has two children?**
Copy its in-order successor (the smallest node in its right subtree) into it, delete the successor from the right subtree, then rebalance on the way up.

**Why a doubly linked list for the log?**
Operators step forwards and backwards and insert or delete in the middle. The `prev` pointers make Previous O(1), make deleting at the cursor O(1), and allow the newest-first walk from the tail.

**How is the end of the circular list detected?**
There is no `nullptr`. Traversal stops when it comes back to the node it started from (`do … while (p != start)`). Only `last` is stored, because `last->next` is the head.

**What happens when the operator on duty is removed?**
Before the node is freed, `cur = cur->next`, so duty passes on. If it was the only node, `last` and `cur` become `nullptr`. If it was `last`, `last` moves back one node.

**Why a hash table for operator names?**
It makes the duplicate check and the lookups O(1) on average, instead of walking the circle. Collisions are handled by **chaining**, where each bucket holds a small linked list. In the sample data, "bilal ahmed" and "sana malik" land in the same bucket (8 of 11). When the table passes a load of 0.75 it grows and rehashes every entry.

**Why a queue for commands?**
Commands must go out in the order they were scheduled: FIFO. Keeping `front` and `rear` makes enqueue and dequeue both O(1).

**How does Undo work?**
Every add, delete and update pushes an action onto a stack, and Undo pops the last one:

- An add is reversed by deleting the satellite.
- A delete is reversed by re-inserting the saved record at its old position, with its saved links.
- An update is reversed by restoring the old values.

**Why an adjacency list for the network?**
The network is sparse. An adjacency list uses O(V+E) memory, and the algorithms visit only real neighbours. A matrix would need O(V²).

**What is the difference between BFS and DFS?**
BFS uses a queue and visits the graph level by level, so it finds the fewest hops; this is the Reachability mode. DFS uses a stack and goes deep first; this is the Link trace mode. Both are O(V+E).

**How does Dijkstra work, and why use a min-heap?**
The min-heap always returns the closest unfinished node in O(log n). Each step relaxes that node's edges: if `dist[u] + w < dist[v]`, update `dist[v]` and `prev[v]`. Stale heap entries are skipped. To get the path, follow `prev[]` back from the target, pushing each node onto a stack; popping the stack gives the path from source to target. Dijkstra needs non-negative weights, and latencies are always at least 1 ms. The total cost is O((V+E) log V).

**Why is merge sort used on the list?**
A linked list has no random access. Merge sort splits the list with slow/fast pointers, then merges by relinking nodes. It is O(n log n), stable, and needs no extra array.

**Does the table store the data?**
No. It is cleared and refilled from the structures after every change.

**Why are the copy constructors deleted?**
A default copy would copy only the head pointer, so two objects would free the same nodes. Deleting the copy constructor turns that bug into a compile error.

## 5. Suggested split for the individual viva

- **Member A:** singly list, merge sort, Undo stack, AVL tree (Satellites, Find by ID, inspector).
- **Member B:** doubly list, circular list, hash table (Mission log, Duty roster).
- **Member C:** queue, graph, BFS/DFS, Dijkstra, min-heap (Commands, Network).
