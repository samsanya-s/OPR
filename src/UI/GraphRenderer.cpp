//
// Created by Administrator on 05.08.2026.
//

#include "GraphRenderer.h"

#include <utility>

GraphRenderer::GraphRenderer(Settings& settings) : settings_(settings) {
    isAnimated_ = false;
}

void GraphRenderer::render(sf::RenderWindow &window) {

    for (auto vertex : vertexes_) {
        drawVertex(vertex, window);
    }
    for (auto edge : edges_) {
        drawEdge(edge, window);
    }
}
void GraphRenderer::updateAnimation(float dt)
{
    if (animation_.empty())
        return;
    const float step =
        dt * settings_.speedAnimation;

    const std::size_t waveSize =
        std::max<std::size_t>(
            1,
            settings_.simultaneousAnimations
        );

    const float phaseStep =
        100.0f / static_cast<float>(waveSize);

    for (auto& element : animation_)
    {
        if (element->animationActive)
        {
            element->progressAnimation(step);
        }
    }

    if (nextAnimation_ == 0)
    {
        animation_[0]->startAnimation();
        nextAnimation_ = 1;
    }

    while (nextAnimation_ < animation_.size())
    {
        const auto& previous =
            animation_[nextAnimation_ - 1];

        if (previous->animation >= phaseStep)
        {
            animation_[nextAnimation_]->startAnimation();
            ++nextAnimation_;
        }
        else
        {
            break;
        }
    }


    if (nextAnimation_ >= animation_.size())
    {
        bool active = false;

        for (const auto& element : animation_)
        {
            if (element->animationActive)
            {
                active = true;
                break;
            }
        }

        if (!active)
        {
            stopAnimation();
        }
    }
}

void GraphRenderer::addVertex(const sf::Vector2f position, std::string code ){
    const auto newVertex = Vertex(position, std::move(code));
    vertexes_.push_back(newVertex);
}
void GraphRenderer::addEdge(const sf::Vector2f startPosition, const sf::Vector2f endPosition, std::string code, const bool isDirected) {
    const auto newEdge = Edge(startPosition, endPosition, std::move(code), isDirected);
    edges_.push_back(newEdge);
}
void GraphRenderer::deleteEdge(const std::string& code) {
    for (auto it = edges_.begin(); it != edges_.end(); ++it) {
        if (it->code == code) {
            edges_.erase(it);
        }
    }
}
void GraphRenderer::deleteVertex(const std::string& code) {
    for (auto it = vertexes_.begin(); it != vertexes_.end(); ++it) {
        if (it->code == code) {
            vertexes_.erase(it);
        }
    }
}

void GraphRenderer::startAnimation(const std::vector<unsigned int>& animation) {
    stopAnimation();
    isAnimated_ = true;

    // Разбиваем строку
    std::vector<std::string> codes;
    size_t pos = 0;

    codes.reserve(animation.size());
for (auto el : animation) {
        // std::cout << el << std::endl;
        codes.push_back(std::to_string(el));
    }

    for (size_t i = 0; i < codes.size(); ++i) {

        // Добавляем вершину
        auto vertexIt = std::find_if(vertexes_.begin(), vertexes_.end(),
                                                              [&](const Vertex &v) {
                                                                  return v.code == codes[i];
                                                              });

        if (vertexIt != vertexes_.end())
            animation_.push_back(&*vertexIt);

        // Добавляем ребро к следующей вершине
        if (i + 1 < codes.size()) {

            auto edgeIt = std::find_if(edges_.begin(), edges_.end(),
                [&](const Edge& e)
                {
                    return e.code == codes[i] + "->" + codes[i + 1] || e.code == codes[i + 1] + "->" + codes[i];
                });

            if (edgeIt != edges_.end())
                animation_.push_back(&*edgeIt);
        }
    }
}

void GraphRenderer::stopAnimation() {
    isAnimated_ = false;
    animation_.clear();
    nextAnimation_ = 0;
    nextAnimationPhase_ = 0.0f;
    reachedEnd_.clear();
}

void GraphRenderer::drawVertex(const Vertex &vertex, sf::RenderWindow &window) const {
    sf::CircleShape circle(settings_.radiusVertex);

    circle.setOrigin(sf::Vector2f(settings_.radiusVertex, settings_.radiusVertex));
    circle.setPosition(vertex.position);

    sf::Color currentColor;
    if (vertex.animationDirection == 1) {
        currentColor = Settings::LerpColor(vertex.animation, settings_.vertexColor, settings_.selectedVertexColor);
    }
    else {
        currentColor = settings_.selectedVertexColor;
    }
    circle.setFillColor(currentColor);
    circle.setOutlineThickness(settings_.thicknessOutline);
    circle.setOutlineColor(settings_.outlineColor);

    window.draw(circle);

    sf::Text text(settings_.defaultFont);

    text.setString(vertex.code);
    text.setCharacterSize(settings_.sizeVertexText);
    text.setFillColor(settings_.vertexTextColor);

    const auto bounds = text.getLocalBounds();

    text.setOrigin(bounds.getCenter());

    text.setPosition(vertex.position);

    window.draw(text);
}

void GraphRenderer::drawEdge(const Edge &edge, sf::RenderWindow &window) const {
    sf::Vector2f dir = edge.endPosition - edge.startPosition;

    const float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);

    dir /= len;

    const sf::Vector2f start = edge.startPosition + dir * settings_.radiusVertex;

    const sf::Vector2f finish = edge.endPosition - dir * settings_.radiusVertex;

    const float angle = std::atan2(dir.y, dir.x);

    sf::Color currentEdgeColor;
    if (edge.animationDirection == 1) {
        currentEdgeColor = Settings::LerpColor(edge.animation, settings_.edgeColor, settings_.selectedEdgeColor);
    }
    else {
        currentEdgeColor = settings_.selectedEdgeColor;
    }
    const sf::Vertex line[]
    {
        {start, currentEdgeColor},
        {finish, currentEdgeColor}
    };
    window.draw(line, 2, sf::PrimitiveType::Lines);
    if (edge.isDirected) {
        sf::Vector2f left, right;
        left.x = finish.x + settings_.arrowLength * cos(angle + 2.6f);
        left.y = finish.y + settings_.arrowLength * sin(angle + 2.6f);

        right.x = finish.x + settings_.arrowLength * cos(angle - 2.6f);
        right.y = finish.y + settings_.arrowLength * sin(angle - 2.6f);

        sf::ConvexShape arrow;
        arrow.setFillColor(currentEdgeColor);
        arrow.setPointCount(3);
        arrow.setPoint(0, finish);
        arrow.setPoint(1, left);
        arrow.setPoint(2, right);

        window.draw(arrow);
    }


}

void GraphRenderer::update(const float dt) {
    if (isAnimated_) {
        updateAnimation(dt);
    }
}

void GraphRenderer::Clear() {
    stopAnimation();
    animation_.clear();
    vertexes_.clear();
    edges_.clear();
}