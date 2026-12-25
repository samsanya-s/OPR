//
// Created by Administrator on 06.12.2025.
//

#ifndef OPR_SETTINGS_H
#define OPR_SETTINGS_H
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <thread>
#include <mutex>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <setjmp.h>
#include <nlohmann/json.hpp>
#include <SFML/Graphics.hpp>
#include <utility>

struct GraphFileData {
    bool directed{};
    std::vector<sf::Vector2f> vertices;
    std::vector<std::pair<unsigned int, unsigned int>> edges;
};

class Settings {
private:
    std::string pathToFileSettings = "../resources/settings.json";
    std::string pathToFileFont = "../resources/fonts/arial.ttf";
    bool checkHaveSettings(std::byte typeSettings, std::string settingsName);
    std::string stringWindowTitle_ = "Эйлеров цикл на графах";

public:
    std::string pathToGraphsDirectory = "../graphs/";
    Settings();
    void readSettings();
    void writeSettings();
    void setFontFile(const std::string& path);
    sf::Color vertexColor;
    sf::Color selectedVertexColor;
    sf::Color edgeColor;
    sf::Color selectedEdgeColor;
    sf::Color outlineColor;
    sf::Color vertexTextColor;

    // Цвета для интерактивных состояний редактора (не связаны с цветами анимации).
    sf::Color hoveredVertexColor{sf::Color(70, 190, 255)};
    sf::Color selectedStateVertexColor{sf::Color(255, 155, 55)};
    sf::Color hoveredEdgeColor{sf::Color(70, 190, 255)};
    sf::Color selectedStateEdgeColor{sf::Color(255, 155, 55)};

    float thicknessOutline{};
    float radiusVertex{};
    float arrowLength{};
    float speedAnimation{};
    unsigned int sizeVertexText{};
    std::size_t simultaneousAnimations;
    sf::Font defaultFont;
    sf::String windowTitle;

    // Для окна настроек для цветовых кнопок
    int hoveredScale = 20;
    int downScale = 40;

    static sf::Color LerpColor(float animation, const sf::Color& color1, const sf::Color& color2);
    static std::string colorToString(const sf::Color& color);
    static sf::Color stringToColor(const std::string& str);
    // Читает и проверяет версионируемый формат проекта .egraph.
    static GraphFileData readGraphDocument(const std::string& filename);
    // Сохраняет граф вместе с координатами вершин.
    static void writeGraphDocument(const std::string& filename, const GraphFileData& graph);
    static std::vector<std::vector<unsigned int>> readGraphFromFile(const std::string& filename);
};


#endif //OPR_SETTINGS_H
