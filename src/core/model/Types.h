// Shared small types and constants used by the whole core (ids, INF, TTL, NodeRef).
#pragma once
#include <climits>

constexpr int NO_ID = -1;              // "no router / device / link"
constexpr int INF_COST = INT_MAX / 2;  // "unreachable" distance (safe to add two of them)
constexpr int DEFAULT_TTL = 16;        // hops a packet may take before it is dropped

enum class NodeKind { Router, Device };
struct NodeRef {                       // result of an IP lookup
    NodeKind kind;
    int id;
};
