//
// Created by Administrator on 08.08.2026.
//

#ifndef OPR_APPLICATION_H
#define OPR_APPLICATION_H
#include "../Graph/EulerianCycle.h"
#include "Settings.h"
#include "../UI/Window.h"


class Application {
private:
    Settings settings_;
    Window window_;
    GraphRenderer graphRenderer_;
    UIManager uiManager_;
    Graph currentGraph_;
    void loadGraph();
    void loadGraphFile(const std::string& path);
    void saveGraphFile(const std::string& path);
    void rebuildRendererEdges(const std::vector<sf::Vector2f>& positions);
    void startAnimation();
    void autoPlacementVertex();
    void configureUIManager();
    static sf::Vector2f getVertexPosition(const sf::Vector2f& center, float radius, int count, int index);
public:
    Application();
    void run();
};


#endif //OPR_APPLICATION_H