//
// Created by Administrator on 28.09.2025.
//

#include "Graph.h"

Graph::Graph() = default;

void Graph::setAdjacencyList(const std::vector<std::vector<unsigned int>>& adjacencyList) {
    isEmpty_ = adjacencyList.empty();
    vertexes_.clear();
    adjacencyListGraph_ = adjacencyList;

    for (unsigned int i = 0; i < adjacencyListGraph_.size(); ++i) {
        vertexes_.push_back(i);
    }

    correctGraph();
}

void Graph::setOriented(const bool isOriented) {
    isOriented_ = isOriented;

    // При переключении в неориентированный режим дополняем отсутствующие обратные связи.
    // При обратном переключении существующие пары сохраняются как две направленные дуги.
    if (!isOriented_) {
        correctGraph();
    }
}

bool Graph::isEmpty() const {
    return isEmpty_;
}

std::vector<std::vector<unsigned int>> Graph::getAdjacencyList() {
    return adjacencyListGraph_;
}

unsigned int Graph::getNumberNeighborsVertex(const unsigned int vertex) const {
    return adjacencyListGraph_.at(vertex).size();
}

unsigned int Graph::getFirstVertex() const {
    return vertexes_.at(0);
}

unsigned int Graph::getVertexByNumber(const unsigned int numberVertex) const {
    return vertexes_.at(numberVertex);
}

unsigned int Graph::getFirstNeighbor(const unsigned int vertex) const {
    return adjacencyListGraph_.at(vertex).front();
}

std::vector<unsigned int> Graph::getNeighborsVertexes(const unsigned int vertex) const {
    return adjacencyListGraph_.at(vertex);
}

bool Graph::addEdge(const unsigned int from, const unsigned int to) {
    // Не допускаем некорректные индексы и петли: для них в проекте пока нет отдельной визуализации.
    if (from >= adjacencyListGraph_.size() || to >= adjacencyListGraph_.size() || from == to) {
        return false;
    }

    auto& outgoing = adjacencyListGraph_[from];
    if (std::find(outgoing.begin(), outgoing.end(), to) != outgoing.end()) {
        return false;
    }

    outgoing.push_back(to);

    // В неориентированном графе одно ребро хранится в списках обеих вершин.
    if (!isOriented_) {
        adjacencyListGraph_[to].push_back(from);
    }

    isEmpty_ = false;
    return true;
}

bool Graph::removeEdge(const unsigned int from, const unsigned int to) {
    if (from >= adjacencyListGraph_.size() || to >= adjacencyListGraph_.size()) {
        return false;
    }

    auto& outgoing = adjacencyListGraph_[from];
    const auto oldSize = outgoing.size();
    outgoing.erase(std::remove(outgoing.begin(), outgoing.end(), to), outgoing.end());
    const bool removed = outgoing.size() != oldSize;

    // Обратную запись удаляем только у неориентированного графа.
    if (!isOriented_) {
        auto& incoming = adjacencyListGraph_[to];
        incoming.erase(std::remove(incoming.begin(), incoming.end(), from), incoming.end());
    }

    return removed;
}

unsigned int Graph::addVertex() {
    const auto newVertex = static_cast<unsigned int>(adjacencyListGraph_.size());
    adjacencyListGraph_.emplace_back();
    vertexes_.push_back(newVertex);
    isEmpty_ = false;
    return newVertex;
}

bool Graph::removeVertex(const unsigned int vertex) {
    if (vertex >= adjacencyListGraph_.size()) {
        return false;
    }

    // Удаляем строку вершины, а затем убираем её номер из соседей остальных вершин.
    adjacencyListGraph_.erase(adjacencyListGraph_.begin() + vertex);
    for (auto& neighbors : adjacencyListGraph_) {
        neighbors.erase(std::remove(neighbors.begin(), neighbors.end(), vertex), neighbors.end());

        // После удаления вершины все индексы справа от неё сдвигаются на единицу.
        for (auto& neighbor : neighbors) {
            if (neighbor > vertex) {
                --neighbor;
            }
        }
    }

    vertexes_.clear();
    for (unsigned int i = 0; i < adjacencyListGraph_.size(); ++i) {
        vertexes_.push_back(i);
    }

    isEmpty_ = adjacencyListGraph_.empty();
    return true;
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

    // Ищем стартовую вершину среди вершин, у которых есть хотя бы одно ребро.
    int start = -1;
    for (unsigned int i = 0; i < vertexes_.size(); ++i) {
        if (!adjacencyListGraph_[i].empty()) {
            start = static_cast<int>(i);
            break;
        }
    }

    // Граф без рёбер связен только тогда, когда в нём не больше одной вершины.
    if (start == -1) {
        return vertexes_.size() <= 1;
    }

    dfs(static_cast<unsigned int>(start), visited);

    for (unsigned int i = 0; i < vertexes_.size(); ++i) {
        if (!visited[i]) {
            return false;
        }
    }
    return true;
}

void Graph::dfs(const unsigned int v, std::vector<bool>& visited) {
    visited[v] = true;

    for (const unsigned int to : adjacencyListGraph_[v]) {
        if (!visited[to]) {
            dfs(to, visited);
        }
    }

    // Для ориентированного графа проверяем также входящие рёбра,
    // так как здесь требуется слабая связность.
    for (unsigned int from = 0; from < vertexes_.size(); ++from) {
        for (const unsigned int to : adjacencyListGraph_[from]) {
            if (to == v && !visited[from]) {
                dfs(from, visited);
            }
        }
    }
}

unsigned int Graph::getCountVertex() const {
    return static_cast<unsigned int>(vertexes_.size());
}

std::vector<unsigned int> Graph::getVertexes() const {
    return vertexes_;
}

void Graph::correctGraph() {
    if (isOriented_) {
        return;
    }

    for (const auto vertex : vertexes_) {
        for (const auto neighbor : adjacencyListGraph_[vertex]) {
            if (std::find(adjacencyListGraph_[neighbor].begin(),
                          adjacencyListGraph_[neighbor].end(), vertex) ==
                adjacencyListGraph_[neighbor].end()) {
                adjacencyListGraph_[neighbor].push_back(vertex);
            }
        }
    }
}

bool Graph::isOriented() const {
    return isOriented_;
}

unsigned int Graph::getCountInputs(const unsigned int vertex) const {
    unsigned int count = 0;
    for (const unsigned int from : vertexes_) {
        if (std::find(adjacencyListGraph_[from].begin(), adjacencyListGraph_[from].end(), vertex) !=
            adjacencyListGraph_[from].end()) {
            ++count;
        }
    }
    return count;
}

unsigned int Graph::getCountOutputs(const unsigned int vertex) const {
    return static_cast<unsigned int>(adjacencyListGraph_.at(vertex).size());
}

