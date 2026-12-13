<!-- Who owns which module + the agreed public headers. Headers are FROZEN: ask before changing one. -->
# Interfaces and ownership

## Rules
- Everything in `src/core/` compiles without Qt.
- Include style: `#include "ds/Graph.h"`, `#include "model/Network.h"` (paths relative to `src/core/`).
- The GUI includes only `NetworkService.h`, `model/*` and result/log structs (`MstResult.h`, `EventLog.h`). It never calls `ds/` or `algo/` functions directly.
- Devices are leaf nodes: one gateway router, never in the Graph, never forward packets.
- Graph nodes = router ids. Links connect routers only.
- A header change = small PR on its own, announced to the team.
- New `.cpp` file? Add it to the `CMakeLists.txt` list of its folder.

## Ownership (fill in names)
| Module | Files | Owner | Needs first |
| --- | --- | --- | --- |
| Data structures | ds/MinHeap, ds/Queue, ds/HashTable, ds/DisjointSet, algo/Sorting | | nothing |
| Graph + model + IO | ds/Graph, model/*, io/TopologyIO | | HashTable, Queue |
| Routing + simulation | algo/Dijkstra, sim/Simulator, sim/FailureManager, sim/EventLog | | Graph, MinHeap, Network |
| MST + facade + GUI | algo/Prim, Kruskal, MstCompare, NetworkService, gui/* | | Graph, MinHeap, DisjointSet |

## Packet flow
`Device --(gateway)--> Router --> ... --> Router --(gateway)--> Device`
Routing tables are router-to-router only. The simulator looks up the destination device's gateway router, then follows `RoutingTable` entries hop by hop.

## Topology file format
See the comment in `src/core/io/TopologyIO.h`. Example: `data/sample_with_devices.txt`.
