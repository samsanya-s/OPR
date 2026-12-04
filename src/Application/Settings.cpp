//
// Created by Administrator on 06.12.2025.
//

#include "Settings.h"


Settings::Settings() {
    readSettings();
    defaultFont = sf::Font(pathToFileFont);
    // vertexColor = sf::Color::White; // black
    // selectedVertexColor = sf::Color::Yellow; // Yellow
    // edgeColor = sf::Color::Black; // Black
    // selectedEdgeColor = sf::Color::Yellow; // Yellow
    // outlineColor = sf::Color::Black; // Black
    // vertexTextColor = sf::Color::Black; // Black
}

void Settings::readSettings() {
    std::ifstream file(pathToFileSettings);

    if (!file.is_open()) {
        std::cerr << "JSON error: can't open file while read" << std::endl;
    }

    nlohmann::json j;
    file >> j;

    try
    {
        radiusVertex = j.at("radiusVertex").get<float>();
        thicknessOutline = j.at("thicknessOutline").get<float>();
        arrowLength = j.at("arrowLength").get<float>();
        speedAnimation = j.at("speedAnimation").get<float>();
        sizeVertexText = j.at("sizeVertexText").get<unsigned int>();
        vertexColor = stringToColor(j.at("vertexColor").get<std::string>());
        selectedVertexColor = stringToColor(j.at("selectedVertexColor").get<std::string>());
        edgeColor = stringToColor(j.at("edgeColor").get<std::string>());
        selectedEdgeColor = stringToColor(j.at("selectedEdgeColor").get<std::string>());
        outlineColor = stringToColor(j.at("outlineColor").get<std::string>());
        vertexTextColor = stringToColor(j.at("vertexTextColor").get<std::string>());

        // Старые файлы настроек могут не содержать новые цвета редактора.
        if (j.contains("hoveredVertexColor"))
            hoveredVertexColor = stringToColor(j.at("hoveredVertexColor").get<std::string>());
        if (j.contains("selectedStateVertexColor"))
            selectedStateVertexColor = stringToColor(j.at("selectedStateVertexColor").get<std::string>());
        if (j.contains("hoveredEdgeColor"))
            hoveredEdgeColor = stringToColor(j.at("hoveredEdgeColor").get<std::string>());
        if (j.contains("selectedStateEdgeColor"))
            selectedStateEdgeColor = stringToColor(j.at("selectedStateEdgeColor").get<std::string>());

        simultaneousAnimations = j.at("simultaneousAnimations").get<std::size_t>();
    }
    catch (const std::exception& e)
    {
        std::cerr << "JSON error: " << e.what() << std::endl;
    }

}

void Settings::writeSettings() {
    nlohmann::json j;

    j["radiusVertex"] = radiusVertex;
    j["thicknessOutline"] = thicknessOutline;
    j["arrowLength"] = arrowLength;
    j["speedAnimation"] = speedAnimation;
    j["sizeVertexText"] = sizeVertexText;
    j["vertexColor"] = colorToString(vertexColor);
    j["selectedVertexColor"] = colorToString(selectedVertexColor);
    j["edgeColor"] = colorToString(edgeColor);
    j["selectedEdgeColor"] = colorToString(selectedEdgeColor);
    j["outlineColor"] = colorToString(outlineColor);
    j["vertexTextColor"] = colorToString(vertexTextColor);
    j["hoveredVertexColor"] = colorToString(hoveredVertexColor);
    j["selectedStateVertexColor"] = colorToString(selectedStateVertexColor);
    j["hoveredEdgeColor"] = colorToString(hoveredEdgeColor);
    j["selectedStateEdgeColor"] = colorToString(selectedStateEdgeColor);
    j["simultaneousAnimations"] = simultaneousAnimations;

    std::ofstream file(pathToFileSettings);

    if (!file.is_open())
        std::cerr << "JSON error: can't open file while write" << std::endl;

    file << j.dump(4);
}

sf::Color Settings::LerpColor(float animation, const sf::Color& color1, const sf::Color& color2)
{

    // t меняется от 0 до 1 и обратно
    float t = animation / 100.f;

    auto lerp = [&](uint8_t a, uint8_t b)
    {
        return static_cast<uint8_t>(a + (b - a) * t);
    };

    return {
        lerp(color1.r, color2.r),
        lerp(color1.g, color2.g),
        lerp(color1.b, color2.b),
        lerp(color1.a, color2.a)
    };
}

std::string Settings::colorToString(const sf::Color& color)
{
    std::stringstream ss;

    ss << "#"
       << std::uppercase
       << std::setfill('0')
       << std::setw(2) << std::hex << static_cast<int>(color.r)
       << std::setw(2) << std::hex << static_cast<int>(color.g)
       << std::setw(2) << std::hex << static_cast<int>(color.b)
       << std::setw(2) << std::hex << static_cast<int>(color.a);

    return ss.str();
}

sf::Color Settings::stringToColor(const std::string& str)
{
    if (str.size() != 9 || str[0] != '#')
        return sf::Color::White;

    unsigned int r, g, b, a;

    std::stringstream ss;

    ss << std::hex << str.substr(1, 2);
    ss >> r;

    ss.clear();
    ss.str("");
    ss << std::hex << str.substr(3, 2);
    ss >> g;

    ss.clear();
    ss.str("");
    ss << std::hex << str.substr(5, 2);
    ss >> b;

    ss.clear();
    ss.str("");
    ss << std::hex << str.substr(7, 2);
    ss >> a;

    return {static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b), static_cast<std::uint8_t>(a) };
}

std::vector<std::vector<unsigned int>> Settings::readGraphFromFile(const std::string& filename) {
    std::ifstream infile(filename);
    if (!infile.is_open()) {
        throw std::runtime_error("Cannot open file " + filename);
    }

    int n;
    infile >> n;  // число вершин
    infile.ignore(); // убрать перевод строки после числа

    std::vector<std::vector<unsigned int>> graph(n);

    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        int u;
        char colon;
        ss >> u >> colon; // читаем "номер вершины:"

        int v;
        while (ss >> v) {
            graph[u].push_back(v);
        }
    }

    return graph;
}