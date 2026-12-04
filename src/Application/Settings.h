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
#include <string>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <setjmp.h>
#include <nlohmann/json.hpp>
#include <SFML/Graphics.hpp>

class Settings {
private:
    std::string pathToFileSettings = "../resources/settings.json";
    std::string pathToFileFont = "../resources/fonts/arial.ttf";
    bool checkHaveSettings(std::byte typeSettings, std::string settingsName);
public:
    std::string pathToGraphsDirectory = "../graphs/";
    Settings();
    void readSettings();
    void writeSettings();
    sf::Color vertexColor; // black
    sf::Color selectedVertexColor; // Yellow
    sf::Color edgeColor; // Black
    sf::Color selectedEdgeColor; // Yellow
    sf::Color outlineColor; // Black
    sf::Color vertexTextColor; // Black
    float thicknessOutline{}; // 2
    float radiusVertex{}; // 20
    float arrowLength{}; // 5
    float speedAnimation{};
    unsigned int sizeVertexText{}; // 20
    std::size_t simultaneousAnimations; // 3
    sf::Font defaultFont;

    static sf::Color LerpColor(float animation, const sf::Color& color1, const sf::Color& color2);
    static std::string colorToString(const sf::Color& color);
    static sf::Color stringToColor(const std::string& str);
    static std::vector<std::vector<unsigned int>> readGraphFromFile(const std::string& filename);
};


#endif //OPR_SETTINGS_H