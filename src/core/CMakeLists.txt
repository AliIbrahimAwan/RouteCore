# Static library 'routercore': pure C++, no Qt. Linked by tests and GUI.
# Add every new .cpp file to this list.
add_library(routercore STATIC
    NetworkService.cpp
    ds/Graph.cpp
    ds/DisjointSet.cpp
    algo/Dijkstra.cpp
    algo/Prim.cpp
    algo/Kruskal.cpp
    algo/MstCompare.cpp
    model/Router.cpp
    model/Device.cpp
    model/RoutingTable.cpp
    model/Network.cpp
    sim/Simulator.cpp
    sim/EventLog.cpp
    sim/FailureManager.cpp
    io/TopologyIO.cpp
    io/PacketIO.cpp
)

# Lets everyone write #include "ds/Graph.h", "model/Network.h", etc.
target_include_directories(routercore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
