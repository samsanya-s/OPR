//
// Created by Administrator on 08.08.2026.
//

#include "Application.h"

#include <algorithm>
#include <exception>
#include <set>

Application::Application() : graphRenderer_(settings_), uiManager_(),
                             window_(settings_) {
    settings_ = Settings();
    uiManager_.create(window_.getGUI());
    graphRenderer_.setCanvasRect(window_.getGraphAreaRect(), window_.getSize());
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

    uiManager_.onSelectMode = [this]() {
        graphRenderer_.setEditMode(GraphRenderer::EditMode::Select);
        uiManager_.addLogMessage("Включён режим выбора и перемещения.");
    };

    uiManager_.onAddVertexMode = [this]() {
        graphRenderer_.setEditMode(GraphRenderer::EditMode::AddVertex);
        uiManager_.addLogMessage("Режим добавления вершин: нажмите на свободное место холста.");
    };

    uiManager_.onAddEdgeMode = [this]() {
        graphRenderer_.setEditMode(GraphRenderer::EditMode::AddEdge);
        uiManager_.addLogMessage("Режим добавления ребра: выберите начальную и конечную вершины.");
    };

    uiManager_.onDeleteSelected = [this]() {
        if (graphRenderer_.deleteSelected()) {
            // Подробное сообщение об удалённой вершине или ребре добавляется колбэком модели.
            uiManager_.setWarningText("");
        } else {
            uiManager_.setWarningText("Сначала выберите вершину или ребро");
            uiManager_.addLogMessage("Удаление не выполнено: элемент не выбран.");
        }
    };

    uiManager_.onCenterGraph = [this]() {
        graphRenderer_.centerGraph();
        uiManager_.addLogMessage("Область графа отцентрирована.");
    };

    // Синхронизируем интерактивные изменения рендерера с моделью,
    // которая используется алгоритмом поиска эйлерова цикла.
    graphRenderer_.onVertexAdded = [this](const unsigned int id) {
        const unsigned int actualId = currentGraph_.addVertex();
        if (actualId != id) {
            uiManager_.addLogMessage("Предупреждение: номера вершин модели и отображения различаются.");
        }
        uiManager_.addLogMessage("Добавлена вершина " + std::to_string(id) + ".");
    };

    graphRenderer_.onVertexRemoved = [this](const unsigned int id) {
        currentGraph_.removeVertex(id);
        uiManager_.addLogMessage("Удалена вершина " + std::to_string(id) + ".");
    };

    graphRenderer_.onEdgeAdded = [this](const unsigned int from, const unsigned int to) {
        if (currentGraph_.addEdge(from, to)) {
            uiManager_.addLogMessage("Добавлено ребро " + std::to_string(from) +
                                     (currentGraph_.isOriented() ? " -> " : " — ") +
                                     std::to_string(to) + ".");
        }
    };

    graphRenderer_.onEdgeRemoved = [this](const unsigned int from, const unsigned int to) {
        if (currentGraph_.removeEdge(from, to)) {
            uiManager_.addLogMessage("Удалено ребро " + std::to_string(from) +
                                     (currentGraph_.isOriented() ? " -> " : " — ") +
                                     std::to_string(to) + ".");
        }
    };

    std::vector<std::string> graphFiles;
    for (const auto& entry : std::filesystem::directory_iterator(settings_.pathToGraphsDirectory)) {
        if (entry.is_regular_file()) {
            graphFiles.push_back(entry.path().filename().string());
        }
    }
    std::sort(graphFiles.begin(), graphFiles.end());
    uiManager_.setSelectGraphs(graphFiles);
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
