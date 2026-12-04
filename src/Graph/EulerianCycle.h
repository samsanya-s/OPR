//
// Created by Administrator on 28.09.2025.
//

#ifndef OPR_EULERIANСYCLE_H
#define OPR_EULERIANСYCLE_H
#include "Graph.h"


class EulerianCycle {
private:
    Graph  graph_;
public:
    bool hasEulerianCycle();
    explicit EulerianCycle(Graph graph);
    std::vector<unsigned int> mainCycle();
};


#endif //OPR_EULERIANСYCLE_H