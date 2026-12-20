// Shared small types and constants used by the whole core (ids, INF, TTL, NodeRef).
#pragma once
#include <climits>
#include <limits>

constexpr int NO_ID = -1;              // "no router / device / link"
// Keep the legacy input bound separate from accumulated multi-hop distances.
constexpr int LEGACY_COST_LIMIT = INT_MAX / 2;
constexpr double INF_COST = std::numeric_limits<double>::infinity();
constexpr int DEFAULT_TTL = 16;        // hops a packet may take before it is dropped

enum class NodeKind { Router, Device };
struct NodeRef {                       // result of an IP lookup
    NodeKind kind;
    int id;
};
