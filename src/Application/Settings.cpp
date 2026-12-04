//
// Created by Administrator on 06.12.2025.
//

#include "Settings.h"

#include <set>
#include <algorithm>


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

void Settings::setFontFile(const std::string& path) {
    // Загружаем выбранный шрифт в существующий ресурс и сохраняем путь для следующих запусков.
    if (!defaultFont.openFromFile(path)) {
        throw std::runtime_error("Не удалось открыть файл шрифта: " + path);
    }
    pathToFileFont = path;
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
        if (j.contains("pathToGraphsDirectory")) pathToGraphsDirectory = j.at("pathToGraphsDirectory").get<std::string>();
        if (j.contains("pathToFileFont")) pathToFileFont = j.at("pathToFileFont").get<std::string>();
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
    j["pathToGraphsDirectory"] = pathToGraphsDirectory;
    j["pathToFileFont"] = pathToFileFont;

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

GraphFileData Settings::readGraphDocument(const std::string& filename) {
    // Парсим документ целиком во временную структуру: частично загруженный граф не попадёт в приложение.
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("Не удалось открыть файл: " + filename);
    }

    nlohmann::json document;
    file >> document;

    if (document.value("format", std::string{}) != "egraph") {
        throw std::runtime_error("Файл не является документом .egraph.");
    }
    if (document.value("version", 0) != 1) {
        throw std::runtime_error("Неподдерживаемая версия формата .egraph.");
    }
    if (!document.contains("vertices") || !document["vertices"].is_array() ||
        !document.contains("edges") || !document["edges"].is_array()) {
        throw std::runtime_error("В документе отсутствует список вершин или рёбер.");
    }

    GraphFileData graph;
    graph.directed = document.value("directed", false);
    std::vector<bool> ids(document["vertices"].size(), false);

    for (const auto& vertex : document["vertices"]) {
        const unsigned int id = vertex.at("id").get<unsigned int>();
        if (id >= ids.size() || ids[id]) {
            throw std::runtime_error("Идентификаторы вершин должны быть уникальными и начинаться с нуля.");
        }
        ids[id] = true;
        graph.vertices.resize(ids.size());
        graph.vertices[id] = {
            vertex.at("x").get<float>(),
            vertex.at("y").get<float>()
        };
    }

    if (std::find(ids.begin(), ids.end(), false) != ids.end()) {
        throw std::runtime_error("Нумерация вершин должна быть непрерывной.");
    }

    std::set<std::pair<unsigned int, unsigned int>> uniqueEdges;
    for (const auto& edge : document["edges"]) {
        const unsigned int from = edge.at("from").get<unsigned int>();
        const unsigned int to = edge.at("to").get<unsigned int>();
        if (from >= graph.vertices.size() || to >= graph.vertices.size() || from == to) {
            throw std::runtime_error("Ребро содержит некорректный идентификатор вершины.");
        }
        auto key = std::make_pair(from, to);
        if (!graph.directed && key.first > key.second) std::swap(key.first, key.second);
        if (!uniqueEdges.insert(key).second) {
            throw std::runtime_error("В документе обнаружены повторяющиеся рёбра.");
        }
        graph.edges.emplace_back(from, to);
    }

    return graph;
}

void Settings::writeGraphDocument(const std::string& filename, const GraphFileData& graph) {
    // Неориентированное ребро записывается один раз, даже если в модели есть две дуги.
    nlohmann::json document;
    document["format"] = "egraph";
    document["version"] = 1;
    document["directed"] = graph.directed;
    document["vertices"] = nlohmann::json::array();
    document["edges"] = nlohmann::json::array();

    for (std::size_t id = 0; id < graph.vertices.size(); ++id) {
        document["vertices"].push_back({
            {"id", id},
            {"x", graph.vertices[id].x},
            {"y", graph.vertices[id].y}
        });
    }

    std::set<std::pair<unsigned int, unsigned int>> written;
    for (const auto& edge : graph.edges) {
        auto key = edge;
        if (!graph.directed && key.first > key.second) {
            std::swap(key.first, key.second);
        }
        if (written.insert(key).second) {
            document["edges"].push_back({{"from", edge.first}, {"to", edge.second}});
        }
    }

    std::ofstream file(filename);
    if (!file) {
        throw std::runtime_error("Не удалось создать файл: " + filename);
    }
    file << document.dump(4);
    if (!file) {
        throw std::runtime_error("Ошибка записи файла: " + filename);
    }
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