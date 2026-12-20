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

## Core network model

- Create nodes and links through Network. Invalid additions return NO_ID. Router and device IDs
  are separate and dense. Name and IP lookups include both types. Transit IPs resolve to routers.
- addRouter(name) and addDevice(name, type, gateway) allocate addresses automatically.
  Explicit addresses follow the GUI subnet rules. changeGateway renews the device lease.
- addLink(a, b, LinkSettings{distanceM, bandwidthMbps}) stores physical settings and derives
  a fractional cost. The numeric overload accepts a legacy routing cost without physical settings.
- Each link creates one outgoing FIFO per endpoint. Router::setQueueCapacity accepts 1 to 10000
  packets per FIFO and rejects shrinking below occupancy. enqueueForLink returns false on overflow.
- Call recomputeRoutingTables after topology or link-state changes. The table contains a zero-cost
  self route and a next hop for each reachable router. lookup returns false for unreachable IDs.

## Link failures and recovery

- NetworkService::failLink and restoreLink synchronize routing, active traffic and the event log.
  FailureManager can also operate directly on a network without a running simulation.
- ReachabilityReport lists unordered router pairs once, with the lower ID first. Only changes
  since the previous state count. Switching to a backup route preserves reachability.
- Repeating a transition returns changed=false without logging. An invalid link ID throws
  std::out_of_range before modifying the network.

## Packet simulation

- sendPackets accepts a PacketRequest and returns the first ID, or NO_ID for an invalid batch.
  Up to 10000 packets can be active, including scheduled injections. Step processes one timestamp.
  Transmission completions precede arrivals and injections, with packet IDs breaking ties.
- The indexed heap schedules events in picoseconds. Delivery time starts at injection.
  Each direction has a transmitter and a bounded FIFO of waiting packets. Serialization takes
  sizeBytes * 8 / (bandwidthMbps * 1000) ms. Cost-only links default to 100 Mbps.
  Propagation adds 5 ms after serialization and leaves the transmitter free.
- TTL is the allowed number of inter-router hops. A packet may reach its destination with zero
  remaining hops. Devices on the same gateway deliver immediately. Processing delay is zero.
- Use setLinkUp during simulation. A failure drops packets transmitting or propagating on the
  link, then reroutes waiting packets. Other topology edits reset the GUI simulation.
- Reset clears simulation time, packets, queues, statistics and core event history. The GUI
  displays the first 50 events per update plus an overflow count. EventLog retains the full run.

## Cabling comparison

Prim and Kruskal use active router links. Configured links contribute meters and legacy
cost-only edges contribute their numeric weight. MstResult::totalCost is a double.
Components include isolated routers. Ties may yield different link IDs.

Each run measures elapsed milliseconds with a steady clock, excluding GUI setup and rendering.
Prim counts adjacency inspections and heap pushes, decreases and pops. Kruskal counts link
inspections, merge sort comparisons and union attempts. These counts describe different
kinds of work. The comparison displays both runs and highlights Prim's selection.

## Topology file format
Use **File > Open topology** (Ctrl+O) and **Save topology** (Ctrl+S) for UTF-8 text files.
Each section count must match its rows. Omit DEVICES for a router-only network.
Blank lines and comments beginning with # are ignored. Double-quote names containing spaces.

    ROUTERS 2
    West 192.168.1.1 0 0 50
    East 192.168.2.1 300 0 50
    DEVICES 1
    "Office PC" 192.168.1.2 PC West 0 100
    LINKS 1
    West East 300 100 UP

Router rows end with optional x, y and queue capacity. Device rows specify type
(PC, MOBILE or SERVER), gateway name and optional x, y. Missing positions are
assigned automatically. Links specify distance in metres, bandwidth in Mbps
and optional UP or DOWN state. A single numeric field represents a legacy cost.

Opening a file starts a fresh simulation. Internal IDs and WAN addresses are
generated in file order. Invalid files leave the current network intact.

In the data folder, try sample_with_devices.txt for packet delivery, sample_medium.txt
for MST comparisons, sample_disconnected.txt for link recovery and sample_small.txt
for legacy costs.

## IPv4 addressing and route display

- Each router has a LAN1 gateway at 192.168.N.1/24. Automatic leases use .10 through .254.
  Devices on one LAN share an implicit switch. A move reserves a new IP before replacing the cable.
- Link ID k owns WAN(k+1) at both ends and the /30 starting at 10.0.0.0 plus 4k.
  The first endpoint gets host 1 and the second gets host 2. Failed links retain their addresses.
- NetworkService::prefixRoutes takes dense router indices and stable link IDs. It returns LAN
  destinations and connected transit prefixes. Down links are excluded from Dijkstra.
  Graph weights, shortest distances and routing costs use double precision.
- Link propagation stays fixed at 5 ms. Routing uses 10000 / bandwidth in Mbps.

## Packet scenarios

Open a topology first. **File > Load packet scenario** (Ctrl+Shift+O) pauses
playback and schedules the entire file alongside existing traffic. Use Step
or Play to process it. Reset before loading for an independent run.

Each row starts at the current simulation time. The interval applies between
packets within that row. Use exact device names or device IPs (IP matches
take priority). Quote names containing spaces. Blank lines and comments
starting with # are ignored.

    # Source Destination Bytes Count IntervalMs TTL
    PC1 Server1 1500 5 10 16
    Phone1 PC2 512 4 5 16

Use distinct devices, 1–65,535 bytes, 1–10,000 packets, 0–10,000 ms and
TTL 1–255. The entire batch plus active traffic must fit 10,000 packets.
A bad row cancels the whole import. Disconnected destinations are valid
so the simulator can demonstrate routing failures.

**File > Save packet scenario** (Ctrl+Shift+S) writes the latest batch of
requests, including manual sends and imports made without stepping between
them. It stays available after playback until another send or import starts
a new batch, the simulation resets or the topology is replaced.

| Scenario in data/ | Topology | Expected result after a fresh run |
| --- | --- | --- |
| packets_demo.txt | sample_with_devices.txt | 11 deliveries |
| packets_congestion.txt | sample_with_devices.txt | 60 deliveries with queueing |
| packets_overflow.txt | sample_with_devices.txt | 49 drops from a burst of 100 |
| packets_failure.txt | sample_disconnected.txt | 3 drops, 2 deliveries. Restore R3–R4 and replay for 5 deliveries |

## Simulation statistics

The Statistics tab updates after scheduling, stepping, playback events and link
changes. Reset or replace the topology to start a new measurement. Loading
more traffic accumulates results in the same run.

- Active includes scheduled, queued, transmitting and propagating packets.
  Peak queued is the largest simultaneous waiting count across all routers.
- Delivery and loss percentages use completed packets (delivered plus dropped).
  The panel shows a dash until at least one packet finishes.
- Throughput in Mbps is delivered bytes times 0.008 divided by simulated
  milliseconds since reset. It is undefined at time zero.
- Delay and hop statistics cover delivered packets only. A hop crosses one
  router link. Delay starts at injection, excluding the scheduled wait.
- A failed link interrupts transmission or propagation. A packet that cannot
  find a route after a failure counts as a no-route drop.

## Cabling benchmarks

The first Prim, Kruskal or Compare action measures both algorithms on the
current network. Switching plans, clearing highlights or replaying packets
reuses that pair of results. Topology edits and link failures or restorations
clear the results. **Benchmark again** takes a fresh pair of measurements.

The ms column reports elapsed computer time for one run of each algorithm.
It can vary between benchmarks due to scheduling and timer precision.
Use the Ops column to compare repeatable operation counts on the same input.
