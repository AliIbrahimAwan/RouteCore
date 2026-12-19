// Weighted undirected graph of ROUTERS (adjacency list); each link has a cost and up/down status.
#pragma once
#include <vector>
#include "model/Link.h"

struct Adj {            // one adjacency entry: neighbor + which link leads there
    int to;
    int linkId;
};

class Graph {
public:
    explicit Graph(int nodeCount = 0);

    int addNode();                         // returns the new node id (0,1,2,...)
    int nodeCount() const;
    int addEdge(int a, int b, double cost);   // returns the new link id
    int addEdge(int a, int b, LinkSettings settings);
    int edgeCount() const;

    const Link& link(int linkId) const;
    const std::vector<Link>& links() const;
    void setLinkUp(int linkId, bool up);

    // Includes DOWN links too. Algorithms must skip entries where link(linkId).up == false.
    const std::vector<Adj>& neighbors(int node) const;

    void clear();

private:
    std::vector<std::vector<Adj>> adj_;
    std::vector<Link> links_;
};
