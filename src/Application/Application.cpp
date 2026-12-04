//
// Created by Administrator on 08.08.2026.
//

#include "Application.h"

#include <algorithm>
#include <exception>
#include <set>
#include <filesystem>
#include <nlohmann/json.hpp>

Application::Application() : graphRenderer_(settings_), uiManager_(),
                             window_(settings_) {
    settings_ = Settings();
    uiManager_.create(window_.getGUI(), settings_);
    graphRenderer_.setCanvasRect(window_.getGraphAreaRect(), window_.getSize());
    configureUIManager();
}

void Application::configureUIManager() {
    uiManager_.setDefaultDirectory(settings_.pathToGraphsDirectory);

    uiManager_.onStartAnimation = [this]() {
        uiManager_.setWarningText("");
        startAnimation();
    };
    uiManager_.onCenterGraph = [this]() {
        graphRenderer_.centerGraph();
        uiManager_.addLogMessage("Область графа отцентрирована.");
    };
    uiManager_.onDeleteSelected = [this]() {
        if (graphRenderer_.deleteSelected()) uiManager_.setWarningText("");
        else uiManager_.addLogMessage("Удаление не выполнено: элемент не выбран.", "Предупреждение");
    };
    uiManager_.onModeChanged = [this](const GraphRenderer::EditMode mode) {
        graphRenderer_.setEditMode(mode);
        uiManager_.addLogMessage(mode == GraphRenderer::EditMode::Select ? "Режим выбора включён." :
            mode == GraphRenderer::EditMode::AddVertex ? "Режим добавления вершин включён." :
            "Режим добавления рёбер включён.");
    };
    uiManager_.onDirectedChanged = [this](const bool directed) {
        // Изменяем именно модель, затем пересобираем отображение, не требуя повторной загрузки.
        const auto positions = graphRenderer_.getVertexPositions();
        currentGraph_.setOriented(directed);
        rebuildRendererEdges(positions);
        uiManager_.addLogMessage(directed ? "Граф переключён в ориентированный режим." :
                                             "Граф переключён в неориентированный режим.");
    };
    uiManager_.onLoadGraphFile = [this](const std::string& path) { loadGraphFile(path); };
    uiManager_.onSaveGraphFile = [this](const std::string& path) { saveGraphFile(path); };
    uiManager_.onDirectoryChanged = [this](const std::string& path) {
        settings_.pathToGraphsDirectory = path;
        settings_.writeSettings();
    };

    graphRenderer_.onContextMenu = [this](const GraphRenderer::ContextTarget target,
                                          const std::string& code, const sf::Vector2f position) {
        uiManager_.showContextMenu(target, code, position);
    };
    uiManager_.onContextAction = [this](const std::string& action, const sf::Vector2f position) {
        const auto separator = action.find(':');
        const std::string command = action.substr(0, separator);
        const std::string code = separator == std::string::npos ? "" : action.substr(separator + 1);

        if (command == "create_vertex") {
            const unsigned int id = currentGraph_.addVertex();
            graphRenderer_.addVertex(position, std::to_string(id));
            uiManager_.addLogMessage("Добавлена вершина " + std::to_string(id) + ".");
        } else if (command == "delete_vertex") {
            const unsigned int id = static_cast<unsigned int>(std::stoul(code));
            if (graphRenderer_.findVertexByCode(code)) {
                graphRenderer_.deleteVertex(code);
                currentGraph_.removeVertex(id);
                uiManager_.addLogMessage("Удалена вершина " + std::to_string(id) +
                                         " и все связанные с ней рёбра.");
            }
        } else if (command == "delete_edge") {
            const auto arrow = code.find("->");
            if (arrow != std::string::npos) {
                const unsigned int from = static_cast<unsigned int>(std::stoul(code.substr(0, arrow)));
                const unsigned int to = static_cast<unsigned int>(std::stoul(code.substr(arrow + 2)));
                graphRenderer_.deleteEdge(code);
                currentGraph_.removeEdge(from, to);
                uiManager_.addLogMessage("Ребро удалено.");
            }
        } else if (command == "add_edge") {
            graphRenderer_.beginEdgeFrom(code);
            uiManager_.setEditMode(GraphRenderer::EditMode::AddEdge);
        }
    };

    graphRenderer_.onVertexAdded = [this](const unsigned int id) {
        const unsigned int actualId = currentGraph_.addVertex();
        if (actualId != id) {
            uiManager_.addLogMessage("Несовпадение идентификаторов модели и отображения.", "Ошибка");
        }
        uiManager_.addLogMessage("Добавлена вершина " + std::to_string(id) + ".");
    };
    graphRenderer_.onVertexRemoved = [this](const unsigned int id) {
        currentGraph_.removeVertex(id);
        uiManager_.addLogMessage("Удалена вершина " + std::to_string(id) + " вместе со связанными рёбрами.");
    };
    graphRenderer_.onEdgeAdded = [this](const unsigned int from, const unsigned int to) {
        if (currentGraph_.addEdge(from, to)) {
            uiManager_.addLogMessage("Добавлено ребро " + std::to_string(from) +
                (currentGraph_.isOriented() ? " → " : " — ") + std::to_string(to) + ".");
        }
    };
    graphRenderer_.onEdgeRemoved = [this](const unsigned int from, const unsigned int to) {
        if (currentGraph_.removeEdge(from, to)) {
            uiManager_.addLogMessage("Удалено ребро " + std::to_string(from) + " — " +
                                     std::to_string(to) + ".");
        }
    };
}

void Application::run() {
    while (window_.isOpen()) {
        window_.processEvents(graphRenderer_);
        const float dt = window_.getDt();
        graphRenderer_.update(dt);
        window_.render(graphRenderer_);
    }
    settings_.writeSettings();
}

void Application::loadGraph() {
    const std::string selectedGraph = uiManager_.getSelectedGraph();
    if (selectedGraph.empty()) {
        uiManager_.setWarningText("Сначала выберите файл графа");
        uiManager_.addLogMessage("Загрузка отменена: файл графа не выбран.");
        return;
    }

    try {
        // Сначала читаем файл во временную переменную: при ошибке загрузки
        // текущий граф и его визуальное представление останутся нетронутыми.
        const auto adjacencyList = Settings::readGraphFromFile("graphs/" + selectedGraph);

        graphRenderer_.Clear();
        currentGraph_.setOriented(uiManager_.isDirectGraph());
        graphRenderer_.setDirectedGraph(uiManager_.isDirectGraph());
        currentGraph_.setAdjacencyList(adjacencyList);
        autoPlacementVertex();

        uiManager_.addLogMessage("Граф «" + selectedGraph + "» загружен.");
    } catch (const std::exception& error) {
        uiManager_.setWarningText("Не удалось загрузить граф");
        uiManager_.addLogMessage("Ошибка загрузки графа: " + std::string(error.what()));
    }
}

void Application::loadGraphFile(const std::string& path) {
    try {
        // Читаем и валидируем документ до очистки текущего графа.
        const GraphFileData document = Settings::readGraphDocument(path);
        std::vector<std::vector<unsigned int>> adjacency(document.vertices.size());
        for (const auto& edge : document.edges) adjacency.at(edge.first).push_back(edge.second);

        currentGraph_.setOriented(document.directed);
        currentGraph_.setAdjacencyList(adjacency);
        rebuildRendererEdges(document.vertices);
        graphRenderer_.centerGraph();
        uiManager_.setDirectedGraph(document.directed);
        uiManager_.setWarningText("");
        uiManager_.addLogMessage("Граф загружен из файла «" +
            std::filesystem::path(path).filename().string() + "».");
    } catch (const std::exception& error) {
        uiManager_.addLogMessage("Не удалось загрузить граф: " + std::string(error.what()), "Ошибка");
        uiManager_.setWarningText("Ошибка загрузки файла");
    }
}

void Application::saveGraphFile(const std::string& path) {
    try {
        GraphFileData document;
        document.directed = currentGraph_.isOriented();
        document.vertices = graphRenderer_.getVertexPositions();
        const auto adjacency = currentGraph_.getAdjacencyList();
        for (unsigned int from = 0; from < adjacency.size(); ++from) {
            for (const unsigned int to : adjacency[from]) {
                if (document.directed || from < to) document.edges.emplace_back(from, to);
            }
        }
        Settings::writeGraphDocument(path, document);
        uiManager_.addLogMessage("Граф сохранён в «" +
            std::filesystem::path(path).filename().string() + "».");
    } catch (const std::exception& error) {
        uiManager_.addLogMessage("Не удалось сохранить граф: " + std::string(error.what()), "Ошибка");
    }
}

void Application::rebuildRendererEdges(const std::vector<sf::Vector2f>& positions) {
    graphRenderer_.Clear();
    graphRenderer_.setDirectedGraph(currentGraph_.isOriented());

    for (unsigned int id = 0; id < positions.size(); ++id) {
        graphRenderer_.addVertex(positions[id], std::to_string(id));
    }

    const auto adjacency = currentGraph_.getAdjacencyList();
    for (unsigned int from = 0; from < adjacency.size(); ++from) {
        for (const unsigned int to : adjacency[from]) {
            if (!currentGraph_.isOriented() && from > to) continue;
            graphRenderer_.addEdge(positions.at(from), positions.at(to),
                std::to_string(from) + "->" + std::to_string(to), currentGraph_.isOriented());
        }
    }
}

void Application::startAnimation() {
    if (currentGraph_.isEmpty()) {
        uiManager_.setWarningText("Выбранный граф пуст");
        uiManager_.addLogMessage("Эйлеров цикл не найден: выбранный граф пуст.");
        return;
    }

    EulerianCycle ec(currentGraph_);
    if (ec.hasEulerianCycle()) {
        uiManager_.addLogMessage("Эйлеров цикл найден. Запускается анимация.");
        graphRenderer_.startAnimation(ec.mainCycle());
    } else {
        uiManager_.setWarningText("Эйлеров цикл не найден в данном графе");
        uiManager_.addLogMessage("Эйлеров цикл не найден.");
    }
}

void Application::autoPlacementVertex() {
    if (currentGraph_.isEmpty()) {
        return;
    }

    std::map<unsigned int, sf::Vector2f> vertexesPosition;
    const unsigned int countVertex = currentGraph_.getCountVertex();
    const sf::Vector2f center = window_.getGraphAreaCenter();
    const sf::FloatRect graphArea = window_.getGraphAreaRect();

    // Располагаем вершины внутри фактической области холста, а не всего окна.
    const float layoutRadius = std::min(graphArea.size.x, graphArea.size.y) * 0.32f;

    for (unsigned int i = 0; i < countVertex; ++i) {
        const sf::Vector2f position = getVertexPosition(
            center, layoutRadius, static_cast<int>(countVertex), static_cast<int>(i)
        );

        const unsigned int vertexName = currentGraph_.getVertexByNumber(i);
        vertexesPosition[vertexName] = position;
        graphRenderer_.addVertex(position, std::to_string(vertexName));
    }

    if (currentGraph_.isOriented()) {
        for (const auto from : currentGraph_.getVertexes()) {
            for (const auto to : currentGraph_.getNeighborsVertexes(from)) {
                graphRenderer_.addEdge(
                    vertexesPosition[from], vertexesPosition[to],
                    std::to_string(from) + "->" + std::to_string(to), true
                );
            }
        }
    } else {
        std::set<std::string> addedEdges;
        for (const auto from : currentGraph_.getVertexes()) {
            for (const auto to : currentGraph_.getNeighborsVertexes(from)) {
                const std::string forward = std::to_string(from) + "->" + std::to_string(to);
                const std::string backward = std::to_string(to) + "->" + std::to_string(from);

                if (addedEdges.find(backward) == addedEdges.end() &&
                    addedEdges.find(forward) == addedEdges.end()) {
                    graphRenderer_.addEdge(
                        vertexesPosition[from], vertexesPosition[to], forward, false
                    );
                    addedEdges.insert(forward);
                }
            }
        }
    }

    // Центрируем камеру после расстановки, чтобы новый граф сразу оказался в центре холста.
    graphRenderer_.centerGraph();
}

sf::Vector2f Application::getVertexPosition(const sf::Vector2f& center,
                                            const float radius,
                                            const int count,
                                            const int index) {
    if (count <= 0) {
        return center;
    }

    constexpr float PI = 3.14159265358979323846f;
    const float angle = 2.0f * PI * static_cast<float>(index) / static_cast<float>(count);

    // Радиус уже вычислен исходя из размеров рабочей области; не умножаем его повторно на число вершин.
    return {
        center.x + std::cos(angle) * radius,
        center.y + std::sin(angle) * radius
    };
}
