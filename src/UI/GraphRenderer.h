//
// Created by Administrator on 05.08.2026.
//
#pragma once

#include <utility>
#include <vector>
#include "GraphRendererTypes.h"
#ifndef OPR_GRAPHRENDERER_H
#define OPR_GRAPHRENDERER_H


class GraphRenderer {
public:
    explicit GraphRenderer(Settings& settings);
    void addVertex(sf::Vector2f position, std::string code);
    void addEdge(sf::Vector2f startPosition, sf::Vector2f endPosition, std::string code, bool isDirected);
    void deleteVertex(const std::string& code);
    void deleteEdge(const std::string& code);
    void render(sf::RenderWindow &window);
    void startAnimation(const std::vector<unsigned int>& animation);
    void update(float dt);
    void stopAnimation();
    void Clear();

private:
    Settings& settings_;
    std::vector<Vertex> vertexes_;
    std::vector<Edge> edges_;
    std::vector<GraphElement*> animation_;
    bool isAnimated_;
    std::size_t nextAnimation_ = 0;
    float nextAnimationPhase_ = 0.0f;
    std::vector<std::size_t> activeAnimations_;
    std::vector<bool> reachedEnd_;
    void updateAnimation(float dt);
    void drawVertex(const Vertex &vertex, sf::RenderWindow &window) const;
    void drawEdge(const Edge &edge, sf::RenderWindow &window) const;
};


#endif //OPR_GRAPHRENDERER_H