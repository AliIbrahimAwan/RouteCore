<!-- Who owns which module + the agreed public headers (fill in during week 1). -->
# Interfaces and ownership

| Module | Files | Owner | Status |
| --- | --- | --- | --- |
| Data structures | src/core/ds/ | | |
| Dijkstra / routing tables | src/core/algo/Dijkstra, model/RoutingTable | | |
| MST (Prim, Kruskal, compare) | src/core/algo/ | | |
| Model + devices | src/core/model/ | | |
| Simulator + failures | src/core/sim/ | | |
| IO + NetworkService | src/core/io/, NetworkService | | |
| GUI | src/gui/ | | |

Rules:
- Everything in `core/` compiles without Qt.
- The GUI includes only `NetworkService.h` and `model/` headers, never `ds/` or `algo/`.
- Devices are leaf nodes: they connect to one gateway router and never forward packets.
