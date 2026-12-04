#pragma once

#include <SFML/Graphics.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

#include "UIManager.h"

class Window {
public:
    explicit Window(Settings& settings);
    ~Window();

    sf::Vector2f getWindowCenter() const;
    sf::Vector2u getSize() const;
    sf::Vector2f getGraphAreaCenter() const;
    sf::FloatRect getGraphAreaRect() const;
    tgui::Gui& getGUI();
    bool isOpen() const;
    void render(GraphRenderer& graphRenderer);
    void processEvents(GraphRenderer& graphRenderer);
    float getDt();

private:
    sf::RenderWindow m_window;
    tgui::Gui m_gui;
    Settings& settings_;
    sf::Clock clock_;
};
