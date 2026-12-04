//
// Created by Administrator on 06.08.2026.
//
#include "../Application/Settings.h"

#ifndef OPR_GRAPHRENDERERTYPES_H
#define OPR_GRAPHRENDERERTYPES_H

struct GraphElement {
    explicit GraphElement(std::string code) {
        this->code = std::move(code);
        this->animation = 0;
        this->animationDirection = 1;
    }
    std::string code;
    float animation = 0.0f;
    int animationDirection = 1;
    bool animationActive = false;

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
            // animationDirection = 1;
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
        animation = 0;
        // animationDirection = 1;
    }
};

struct Vertex : GraphElement {
    Vertex(const sf::Vector2f position, const std::string &code) : GraphElement(code) {
        this->position = position;
    }

    sf::Vector2f position;
};
struct Edge : GraphElement {
    Edge(const sf::Vector2f startPosition, const sf::Vector2f endPosition, const std::string &code, const bool isDirected) : GraphElement(code) {
        this->startPosition = startPosition;
        this->endPosition = endPosition;
        this->isDirected = isDirected;
    }
    bool isDirected;
    sf::Vector2f startPosition;
    sf::Vector2f endPosition;
};
#endif //OPR_GRAPHRENDERERTYPES_H