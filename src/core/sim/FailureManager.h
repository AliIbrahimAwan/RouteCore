// Fail/restore a link, recompute all routing tables, report which router pairs lost/regained connectivity.
#pragma once
#include <utility>
#include <vector>
#include "model/Network.h"
#include "sim/EventLog.h"

struct ReachabilityReport {
    std::vector<std::pair<int, int>> lostPairs;      // router pairs connected before, not now
    std::vector<std::pair<int, int>> regainedPairs;  // router pairs not connected before, connected now
};

class FailureManager {
public:
    FailureManager(Network& net, EventLog& log);
    ReachabilityReport failLink(int linkId);       // marks link down + recompute + log
    ReachabilityReport restoreLink(int linkId);    // marks link up + recompute + log

private:
    Network& net_;
    EventLog& log_;
};
