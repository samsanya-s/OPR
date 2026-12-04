//
// Created by Administrator on 28.09.2025.
//

#ifndef OPR_GRAPH_H
#define OPR_GRAPH_H
#include <vector>
#include <iostream>
#include <algorithm>

class Graph {
private:
    std::vector<std::vector<unsigned int>> adjacencyListGraph_;
    std::vector<unsigned int> vertexes_;
    void correctGraph();
    bool isOriented_{};
    bool isEmpty_ = true;
public:
    explicit Graph();
    std::vector<std::vector<unsigned int>> getAdjacencyList();
    [[nodiscard]] unsigned int getCountVertex() const;
    [[nodiscard]] unsigned int getNumberNeighborsVertex(unsigned int vertex) const;
    [[nodiscard]] unsigned int getFirstVertex() const;
    [[nodiscard]] unsigned int getVertexByNumber(unsigned int numberVertex) const;
    [[nodiscard]] unsigned int getFirstNeighbor(unsigned int vertex) const;
    [[nodiscard]] unsigned int getCountInputs(unsigned int vertex) const;
    [[nodiscard]] unsigned int getCountOutputs(unsigned int vertex) const;
    [[nodiscard]] bool isNoneConnectionVertexes();
    [[nodiscard]] bool isOriented() const;
    [[nodiscard]] bool isEmpty() const;
    [[nodiscard]] std::vector<unsigned int> getVertexes() const;
    [[nodiscard]] std::vector<unsigned int> getNeighborsVertexes(unsigned int vertex) const;

    void setAdjacencyList(const std::vector<std::vector<unsigned int>>& adjacencyList);
    void setOriented(bool isOriented);

    // Добавляет новую вершину и возвращает её номер.
    unsigned int addVertex();

    // Удаляет вершину и перенумеровывает все вершины с большими номерами.
    bool removeVertex(unsigned int vertex);

    // Добавляет ребро. Для неориентированного графа создаётся обратная запись.
    bool addEdge(unsigned int from, unsigned int to);

    // Удаляет ребро с учётом направленности графа.
    bool removeEdge(unsigned int from, unsigned int to);

    void printGraph() const;
    void dfs(unsigned int v, std::vector<bool>& visited);
};


#endif //OPR_GRAPH_H
