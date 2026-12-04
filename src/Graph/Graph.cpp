//
// Created by Administrator on 28.09.2025.
//

#include "Graph.h"

Graph::Graph() = default;

void Graph::setAdjacencyList(const std::vector<std::vector<unsigned int> > &adjacencyList) {
    isEmpty_ = false;
    vertexes_.clear();
    this->adjacencyListGraph_ = adjacencyList;
    for (unsigned int i = 0; i < adjacencyListGraph_.size(); ++i) {
        vertexes_.push_back(i);
    }
    correctGraph();
}

void Graph::setOriented(bool isOriented) {
    this->isOriented_ = isOriented;
}

bool Graph::isEmpty() const {
    return isEmpty_;
}

std::vector<std::vector<unsigned int>> Graph::getAdjacencyList() {
    return adjacencyListGraph_;
}

unsigned int Graph::getNumberNeighborsVertex(const unsigned int vertex) const {
    return adjacencyListGraph_[vertex].size();
}

unsigned int Graph::getFirstVertex() const {
    return vertexes_[0];
}

unsigned int Graph::getVertexByNumber(unsigned int numberVertex) const {
    return vertexes_[numberVertex];
}

unsigned int Graph::getFirstNeighbor(const unsigned int vertex) const {
    return adjacencyListGraph_[vertex].front();
}

std::vector<unsigned int> Graph::getNeighborsVertexes(const unsigned int vertex) const {
    return adjacencyListGraph_[vertex];
}

void Graph::removeEdge(const unsigned int vertex1, const unsigned int vertex2) {
    adjacencyListGraph_[vertex1].erase(std::remove(adjacencyListGraph_[vertex1].begin(),
        adjacencyListGraph_[vertex1].end(), vertex2), adjacencyListGraph_[vertex1].end());

    adjacencyListGraph_[vertex2].erase(std::remove(adjacencyListGraph_[vertex2].begin(),
        adjacencyListGraph_[vertex2].end(), vertex1), adjacencyListGraph_[vertex2].end());
}

void Graph::printGraph() const {
    for (unsigned int i = 0; i < adjacencyListGraph_.size(); ++i) {
        std::cout << i << ": ";
        for (unsigned int j : adjacencyListGraph_[i]) {
            std::cout << j << " ";
        }
        std::cout << std::endl;
    }
}

bool Graph::isNoneConnectionVertexes() {
    std::vector<bool> visited(vertexes_.size(), false);

    // 1. Ищем стартовую вершину среди всех вершин (не только с рёбрами),
    //    чтобы корректно обработать изолированные вершины.
    int start = -1;
    for (unsigned int i = 0; i < vertexes_.size(); ++i) {
        if (!adjacencyListGraph_[i].empty()) {
            start = i;
            break;
        }
    }

    // 2. Если рёбер нет вообще:
    //    - 0 или 1 вершина  -> несоединённых нет (true)
    //    - >= 2 вершин      -> все изолированы, есть несоединённые (false)
    if (start == -1) {
        return vertexes_.size() <= 1;
    }

    dfs(static_cast<unsigned int>(start), visited);

    // 3. Проверяем ВСЕ вершины, включая изолированные.
    //    Любая непосещённая вершина — несоединённая.
    for (unsigned int i = 0; i < vertexes_.size(); ++i) {
        if (!visited[i]) {
            return false;
        }
    }
    return true;
}

void Graph::dfs(unsigned int v, std::vector<bool>& visited) {
    visited[v] = true;
    for (unsigned int to : adjacencyListGraph_[v]) {
        if (!visited[to]) dfs(to, visited);
    }
    // для слабой связности ориентированного графа:
    for (unsigned int from = 0; from < vertexes_.size(); ++from) {
        for (unsigned int to : adjacencyListGraph_[from]) {
            if (to == v && !visited[from]) dfs(from, visited);
        }
    }
}

unsigned int Graph::getCountVertex() const {
    return vertexes_.size();
}

std::vector<unsigned int> Graph::getVertexes() const {
    return vertexes_;
}

void Graph::correctGraph() {
    // std::cout << 1 <<std::endl;
    if (isOriented()) {
        return;
    }
    for (auto vertex : vertexes_) {
        for (auto u : adjacencyListGraph_[vertex]) {
            if (std::find(adjacencyListGraph_[u].begin(), adjacencyListGraph_[u].end(), vertex) == adjacencyListGraph_[u].end()) {
                adjacencyListGraph_[u].push_back(vertex);
                // std::cout << u << " " << vertex << std::endl;
            }
        }
    }
}

bool Graph::isOriented() const {
    return isOriented_;
}

unsigned int Graph::getCountInputs(const unsigned int vertex) const {
    unsigned int count = 0;
    for (unsigned int u : vertexes_) {
        if (std::find(adjacencyListGraph_[u].begin(), adjacencyListGraph_[u].end(), vertex) != adjacencyListGraph_[u].end()) {
            count++;
        }
    }
    return count;
}

unsigned int Graph::getCountOutputs(const unsigned int vertex) const {
    return adjacencyListGraph_[vertex].size();
}
