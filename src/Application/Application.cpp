//
// Created by Administrator on 08.08.2026.
//

#include "Application.h"

Application::Application() : graphRenderer_(settings_), uiManager_(),
                                                     window_(settings_) {
    settings_ = Settings();
    uiManager_.create(window_.getGUI());
    configureUIManager();
}

void Application::configureUIManager() {
    uiManager_.onStartAnimation = [this]() {
        uiManager_.setWarningText("");
        startAnimation();
    };
    uiManager_.onLoadGraph = [this]() {
        uiManager_.setWarningText("");
        loadGraph();
    };
    std::vector<std::string> graphFiles;
    for (const auto& entry : std::filesystem::directory_iterator(settings_.pathToGraphsDirectory))
    {
        if (entry.is_regular_file())
        {
            graphFiles.push_back(entry.path().filename().string());
        }
    }
    uiManager_.setSelectGraphs(graphFiles);
}

void Application::run() {
    while (window_.isOpen())
    {
        window_.processEvents();
        float dt = window_.getDt();
        graphRenderer_.update(dt);
        // std::cout << dt << std::endl;
        window_.render(graphRenderer_);
    }
    settings_.writeSettings();
}

void Application::loadGraph() {
    graphRenderer_.Clear();
    currentGraph_.setOriented(uiManager_.isDirectGraph());
    std::vector<std::vector<unsigned int>> temp = Settings::readGraphFromFile("graphs/" + uiManager_.getSelectedGraph());
    currentGraph_.setAdjacencyList(temp);
    autoPlacementVertex();
}
void Application::startAnimation() {

    if (currentGraph_.isEmpty()) {
        uiManager_.setWarningText("Выбранный граф пуст");
        // Пустой граф также не может запустить анимацию эйлерова цикла.
        uiManager_.addLogMessage("Эйлеров цикл не найден: выбранный граф пуст.");
        return;
    }
    EulerianCycle ec = EulerianCycle(currentGraph_);
    if (ec.hasEulerianCycle()) {
        // Записываем событие только после успешной проверки существования цикла.
        uiManager_.addLogMessage("Эйлеров цикл найден. Запускается анимация.");
        graphRenderer_.startAnimation(ec.mainCycle());
    }
    else {
        uiManager_.setWarningText("Эйлеров цикл не найден в данном графе");
        // Фиксируем отрицательный результат алгоритма в системном журнале.
        uiManager_.addLogMessage("Эйлеров цикл не найден.");
    }
}

void Application::autoPlacementVertex() {
    if (currentGraph_.isEmpty()) {
        std::cout << "Not enough graphs for autoPlacementVertex()" << std::endl;
        return;
    }
    std::map<unsigned int, sf::Vector2f> vertexesPosition;
    const unsigned int countVertex = currentGraph_.getCountVertex();
    sf::Vector2f centerWindow = window_.getWindowCenter();
    centerWindow.x += 100;
    for (int i = 0; i < countVertex; i++) {
        const sf::Vector2f vertexPosition  = getVertexPosition(centerWindow, settings_.radiusVertex , countVertex, i);
        const unsigned int vertexName = currentGraph_.getVertexByNumber(i);
        vertexesPosition[vertexName] = vertexPosition;
        graphRenderer_.addVertex(vertexPosition, std::to_string(vertexName));
    }

    if (currentGraph_.isOriented()) {
        for (auto v1 : currentGraph_.getVertexes()) {
            for (auto v2 : currentGraph_.getNeighborsVertexes(v1)) {
                graphRenderer_.addEdge( vertexesPosition[v1], vertexesPosition[v2], std::to_string(v1) + "->" + std::to_string(v2), true);
            }
        }
    }
    else {

        std::vector<std::string> usedEdges;
        for (auto v1 : currentGraph_.getVertexes()) {

            for (auto v2 : currentGraph_.getNeighborsVertexes(v1)) {
                if (std::find(usedEdges.begin(), usedEdges.end(), std::to_string(v2) + "->" + std::to_string(v1)) == usedEdges.end()) {
                    const std::string edgeName = std::to_string(v1) + "->" + std::to_string(v2);
                    graphRenderer_.addEdge( vertexesPosition[v1], vertexesPosition[v2], edgeName, false);
                    usedEdges.push_back(edgeName);
                }
            }
        }
    }
}


sf::Vector2f Application::getVertexPosition(const sf::Vector2f& center, const float radius, const int count, const int index) {
    if (count <= 0)
        return center;

    constexpr float PI = 3.14159265358979323846f;

    const float angle = 2.0f * PI * index / count;

    return {
        center.x + std::cos(angle) * radius * count,
        center.y + std::sin(angle) * radius * count
    };
}
