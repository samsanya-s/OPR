//
// Created by Administrator on 28.09.2025.
//

#include "EulerianCycle.h"
#include <stack>

EulerianCycle::EulerianCycle(Graph graph) : graph_(std::move(graph)) {}

std::vector<unsigned int> EulerianCycle::mainCycle() {
    if (!hasEulerianCycle()) {
        // std::cout << "No eulerian cycle" << std::endl;
        return {};
    }

    std::stack<unsigned int> st;
    std::vector<unsigned int> cycle;

    st.push(graph_.getFirstVertex());

    while (!st.empty()) {
        unsigned int v = st.top();
        // std::cout << v << ": " << graph_.getNumberNeighborsVertex(v) << "\n";
        if (graph_.getNumberNeighborsVertex(v)) {
            const unsigned int u = graph_.getFirstNeighbor(v);
            graph_.removeEdge(v, u);
            st.push(u);
        }
        else {
            cycle.push_back(v);
            st.pop();
        }
    }

    std::reverse(cycle.begin(), cycle.end());
    return cycle;
}

bool EulerianCycle::hasEulerianCycle() {
    std::vector<unsigned int> countInputs;
    countInputs.reserve(graph_.getCountVertex());

    if (graph_.isOriented()) {
        for (int i = 0; i < graph_.getCountVertex(); i++) {
            if (graph_.getCountInputs(i) != graph_.getCountOutputs(i)) return false;
        }
    }
    else {

        for (int i = 0; i < graph_.getCountVertex(); i++) {
            if (graph_.getNumberNeighborsVertex(i) % 2 != 0) return false;
        }

    }
    if (graph_.isNoneConnectionVertexes()) {
        std::cout << "No none connection vertexes" << std::endl;
    }
    return graph_.isNoneConnectionVertexes();
}
