//
// Created by Administrator on 06.08.2026.
//
#include "../Application/Settings.h"

#ifndef OPR_GRAPHRENDERERTYPES_H
#define OPR_GRAPHRENDERERTYPES_H

struct GraphElement {
    explicit GraphElement(std::string code) : code(std::move(code)) {
        animation = 0.0f;
        animationDirection = 1;
    }

    std::string code;
    float animation = 0.0f;
    int animationDirection = 1;
    bool animationActive = false;

    // Флаги взаимодействия хранятся отдельно от анимации.
    bool hovered = false;
    bool selected = false;

    int progressAnimation(float step)
    {
        if (!animationActive)
            return static_cast<int>(animation);

        animation += step * animationDirection;

        if (animation >= 100.0f)
        {
            animation = 100.0f;
            animationDirection = -1;
        }
        else if (animation <= 0.0f)
        {
            animation = 0.0f;
            animationActive = false;
        }

        return static_cast<int>(animation);
    }

    void startAnimation()
    {
        animation = 0.0f;
        animationDirection = 1;
        animationActive = true;
    }

    void resetAnimation()
    {
        animation = 0.0f;
        animationDirection = 1;
        animationActive = false;
    }

    void animationClear() {
        animation = 0.0f;
    }
};

struct Vertex : GraphElement {
    Vertex(const sf::Vector2f position, const std::string& code) : GraphElement(code) {
        this->position = position;
    }

    sf::Vector2f position;
};

struct Edge : GraphElement {
    Edge(const sf::Vector2f startPosition, const sf::Vector2f endPosition,
         const std::string& code, const bool isDirected) : GraphElement(code) {
        this->startPosition = startPosition;
        this->endPosition = endPosition;
        this->isDirected = isDirected;

        // Сохраняем идентификаторы концов, чтобы обновлять геометрию ребра при перемещении вершины.
        const std::size_t separator = code.find("->");
        if (separator != std::string::npos) {
            startVertexCode = code.substr(0, separator);
            endVertexCode = code.substr(separator + 2);
        }
    }

    bool isDirected{};
    sf::Vector2f startPosition;
    sf::Vector2f endPosition;
    std::string startVertexCode;
    std::string endVertexCode;
};

#endif //OPR_GRAPHRENDERERTYPES_H
