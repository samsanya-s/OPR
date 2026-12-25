//
// Created by Administrator on 05.08.2026.
//
#pragma once

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "GraphRendererTypes.h"

#ifndef OPR_GRAPHRENDERER_H
#define OPR_GRAPHRENDERER_H

class GraphRenderer {
public:
    // AddEdge is a temporary interaction state entered from the context menu.
    enum class EditMode {
        Select,
        AddEdge
    };

    explicit GraphRenderer(Settings& settings);

    void addVertex(sf::Vector2f position, std::string code);
    void addEdge(sf::Vector2f startPosition, sf::Vector2f endPosition, std::string code, bool isDirected);
    void deleteVertex(const std::string& code);
    void deleteEdge(const std::string& code);
    void createVertexAt(sf::Vector2f position);
    void createVertexAtCursor();

    // Колбэки синхронизируют графическую модель с логической моделью Graph.
    std::function<void(unsigned int)> onVertexAdded;
    std::function<void(unsigned int)> onVertexRemoved;
    std::function<void(unsigned int, unsigned int)> onEdgeAdded;
    std::function<void(unsigned int, unsigned int)> onEdgeRemoved;

    void setEditMode(EditMode mode);
    [[nodiscard]] EditMode getEditMode() const;
    void setDirectedGraph(bool isDirected);
    bool deleteSelected();
    void beginEdgeFrom(const std::string& vertexCode);
    [[nodiscard]] std::vector<sf::Vector2f> getVertexPositions() const;

    enum class ContextTarget { Empty, Vertex, Edge };
    std::function<void(ContextTarget, const std::string&, sf::Vector2f)> onContextMenu;

    // Область графа имеет собственную SFML-камеру и не пересекается с UI и нижним журналом.
    void setCanvasRect(const sf::FloatRect& rect, const sf::Vector2u& windowSize);
    void centerGraph();
    void handleEvent(const sf::Event& event, sf::RenderWindow& window);

    void render(sf::RenderWindow& window);
    void startAnimation(const std::vector<unsigned int>& animation);
    void update(float dt);
    void stopAnimation();
    void Clear();

private:
    Settings& settings_;
    std::vector<Vertex> vertexes_;
    std::vector<Edge> edges_;
    std::vector<GraphElement*> animation_;

    bool isAnimated_{};
    std::size_t nextAnimation_ = 0;
    float nextAnimationPhase_ = 0.0f;
    std::vector<std::size_t> activeAnimations_;
    std::vector<bool> reachedEnd_;

    sf::View graphView_;
    sf::FloatRect canvasRect_{{250.f, 0.f}, {1150.f, 675.f}};
    bool viewInitialized_{};

    EditMode editMode_{EditMode::Select};
    bool isDraggingVertex_{};
    bool isPanning_{};
    bool panMoved_{};
    sf::Mouse::Button panButton_{sf::Mouse::Button::Middle};
    sf::Vector2i lastMousePixel_{};
    sf::Vector2f dragOffset_{};
    std::string draggedVertexCode_;
    std::string pendingEdgeStart_;
    sf::Vector2f currentMouseWorld_{};
    bool hasMouseWorldPosition_{};
    bool isDirectedGraph_{};

    void updateAnimation(float dt);
    void drawVertex(const Vertex& vertex, sf::RenderWindow& window) const;
    void drawEdge(const Edge& edge, sf::RenderWindow& window) const;

    [[nodiscard]] bool isInsideCanvas(sf::Vector2i pixel) const;
    [[nodiscard]] Vertex* findVertexAt(sf::Vector2f worldPosition);
    [[nodiscard]] Edge* findEdgeAt(sf::Vector2f worldPosition);
    [[nodiscard]] Vertex* findVertexByCode(const std::string& code);
    void updateHover(sf::Vector2i pixel, sf::RenderWindow& window);
    void clearSelection();
    void updateConnectedEdges(const std::string& vertexCode);
    void moveVertex(const std::string& code, sf::Vector2f position);
    [[nodiscard]] bool hasEdgeBetween(const std::string& from, const std::string& to) const;
    bool createEdgeBetween(const std::string& from, const std::string& to);
    void renumberAfterVertexRemoval(unsigned int removedVertex);
    static float distanceToSegment(sf::Vector2f point, sf::Vector2f start, sf::Vector2f end);
};

#endif //OPR_GRAPHRENDERER_H
