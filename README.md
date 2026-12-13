# Orbit Control

A desktop mission-operations console for a small satellite fleet. It tracks the spacecraft, keeps the mission log, runs the operator duty roster, queues uplink commands, and plans routes across the ground-station network.

Built with C++17 and Qt 6 Widgets.

![Overview](screenshots/01_overview.png)

## Features

- **Overview:** key figures for the fleet, and a live constellation view with every satellite moving on its orbit. Also shows who is on duty and the latest activity.
- **Satellites:**
  - add, edit and delete satellites, with checks on every field;
  - instant search, and sorting by ID, name, launch year, orbit or status;
  - a detail panel for the selected satellite;
  - one-click Undo for the last change.
- **Find by ID:** the search box in the header jumps straight to any satellite.
- **Mission log:**
  - a timeline of events, filtered by satellite, oldest or newest first;
  - step through the entries one by one;
  - insert an entry after the selected one, edit its note, or delete it.
- **Duty roster:** the operator on duty, a hand-over wheel showing who comes next, and a team list. Duty passes from the last operator back to the first.
- **Commands:** commands go out first come, first served. Each uplink is sent over the fastest route from the duty operator's station, and is recorded in the mission log.
- **Network:**
  - a map of ground stations and satellites, grouped by altitude, with link latencies;
  - a route planner with three modes: fastest route, reachability, and link trace.

### Rules the app enforces

- Log entries and commands can only refer to satellites in the fleet.
- Retired (decommissioned) satellites cannot receive commands, and routes never pass through them.
- Deleting a satellite shows how many log entries, waiting commands and links it has. Undo restores the satellite and its links.
- An operator's station must exist in the network, and a station cannot be removed while operators work there.

## Building

**Qt Creator (Windows, MinGW)**

1. Open `CMakeLists.txt` with **File → Open File or Project…**.
2. Choose the **Desktop Qt 6.x MinGW 64-bit** kit, then **Configure Project**.
3. Pick the **OrbitControl** target and press **Run**.
4. Pick the **core_tests** target and press Run to run the 189 console checks.

**Command line**

```
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/Qt/6.x.x/mingw_64
cmake --build build
build\OrbitControl.exe
```

Run `OrbitControl --screenshots shots` to save a PNG of every page into `shots/`. The app closes when it is done. Qt 6.4 or newer is required.

## Project layout

```
OrbitControl/
  main.cpp                 start-up, palette, screenshot mode
  mainwindow.h/.cpp        pages, panels, dialogs
  spacewidgets.h/.cpp      custom painted views (constellation, map, rotation wheel, charts, timeline)
  uikit.h/.cpp             cards, status pills, toasts, dialogs, icons
  theme.h                  stylesheet
  controller/              FleetController: validation and the rules between modules
  core/                    the data structures (pure C++, no Qt)
  tests/core_tests.cpp     console tests for the core and the controller
  screenshots/             screenshots of every page, state and dialog
```

## Architecture

The code is split into three layers:

- **Core** (`core/`) is plain C++. It holds hand-written containers, each with its own node types and pointers. No standard-library or Qt container stores the application data.
- **Controller** (`controller/`) owns every container, validates input, and applies the rules above. Every action returns a success flag and a message.
- **GUI** never touches a node. It calls the controller, then rebuilds each table by walking the containers through callbacks. The painted views do the same each time they repaint, so the screen never holds a second copy of the data.

| Feature | Container |
|---|---|
| Fleet list (keeps your order; sortable) | Singly linked list with head and tail, merge sort |
| Find by ID, sorted ID order | Self-balancing binary search tree (AVL) |
| Undo | Stack |
| Mission log (step both ways, insert and delete in place) | Doubly linked list with a cursor |
| Duty rotation | Circular linked list |
| Operator name lookup | Hash table with separate chaining |
| Command line-up | Queue |
| Ground network | Weighted graph (adjacency lists) |
| Fastest route | Dijkstra's algorithm with a binary min-heap |
| Reachability / link trace | Breadth-first search (queue) / depth-first search (stack) |

A developer view of the ID index tree opens with **Ctrl+I**.

## Sample data

The app starts with:

- two ground stations and seven satellites (PRSS-1, PAKTES-1A, PAKSAT-MM1, ICUBE-Q, PAKSAT-1R, BADR-B, BADR-1);
- nine links, six log entries, four operators and two waiting commands.

Launch years and orbit types follow published sources. Statuses and latencies are illustrative.
