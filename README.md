<!-- Project front page: what it is, how to build, who is on the team. -->
# P28 - Computer Network Router Simulator

DSA lab project. C++17 core (own data structures and algorithms) + Qt 6 GUI.

## Features
- Network of routers, links with costs, and end devices (PC / mobile / server)
- Routing tables per router (Dijkstra + own min-heap)
- Hop-by-hop packet forwarding with per-router queues, hash-table IP lookup
- Minimum cabling plan: Prim vs Kruskal comparison
- Link failure handling with reachability report

## Build
```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build
./build/src/gui/RouterSimulator
```
Core + tests only (no Qt): add `-DBUILD_GUI=OFF` to the first command.

Setup help: see `docs/SETUP.md`. Git help: see `docs/GIT_CHEATSHEET.md`.

## Team
- (add names and roles here)
