//
// Created by Administrator on 05.08.2026.
//

#include "GraphRenderer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

GraphRenderer::GraphRenderer(Settings& settings) : settings_(settings) {
    isAnimated_ = false;
}

void GraphRenderer::setCanvasRect(const sf::FloatRect& rect, const sf::Vector2u& windowSize) {
    // Пересчитываем нормализованную область камеры при изменении размера окна.
    canvasRect_ = rect;

    const float windowWidth = static_cast<float>(std::max(1u, windowSize.x));
    const float windowHeight = static_cast<float>(std::max(1u, windowSize.y));

    const sf::FloatRect viewport(
        {rect.position.x / windowWidth, rect.position.y / windowHeight},
        {rect.size.x / windowWidth, rect.size.y / windowHeight}
    );

    if (!viewInitialized_) {
        // Начальная камера показывает только рабочую область справа от меню и выше журнала.
        graphView_ = sf::View(rect);
        viewInitialized_ = true;
    } else {
        // При изменении размера окна сохраняем текущую точку обзора.
        graphView_.setSize(rect.size);
    }

    graphView_.setViewport(viewport);
}

void GraphRenderer::centerGraph() {
    if (!viewInitialized_) {
        return;
    }

    if (vertexes_.empty()) {
        // Пустой холст возвращается к центру доступной области рисования.
        graphView_.setCenter({
            canvasRect_.position.x + canvasRect_.size.x / 2.0f,
            canvasRect_.position.y + canvasRect_.size.y / 2.0f
        });
        return;
    }

    // Центрируем камеру относительно ограничивающего прямоугольника всех вершин.
    float minX = std::numeric_limits<float>::max();
    float minY = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float maxY = std::numeric_limits<float>::lowest();

    for (const auto& vertex : vertexes_) {
        minX = std::min(minX, vertex.position.x);
        minY = std::min(minY, vertex.position.y);
        maxX = std::max(maxX, vertex.position.x);
        maxY = std::max(maxY, vertex.position.y);
    }

    graphView_.setCenter({(minX + maxX) / 2.0f, (minY + maxY) / 2.0f});
}

void GraphRenderer::setEditMode(const EditMode mode) {
    editMode_ = mode;
    pendingEdgeStart_.clear();
    clearSelection();
}

GraphRenderer::EditMode GraphRenderer::getEditMode() const {
    return editMode_;
}

void GraphRenderer::setDirectedGraph(const bool isDirected) {
    isDirectedGraph_ = isDirected;
    // Направление стрелок обновляется сразу, без повторной загрузки графа.
    for (auto& edge : edges_) {
        edge.isDirected = isDirected;
    }
}

void GraphRenderer::beginEdgeFrom(const std::string& vertexCode) {
    if (findVertexByCode(vertexCode) == nullptr) return;
    editMode_ = EditMode::AddEdge;
    pendingEdgeStart_ = vertexCode;
    clearSelection();
    if (Vertex* start = findVertexByCode(vertexCode)) start->selected = true;
}

std::vector<sf::Vector2f> GraphRenderer::getVertexPositions() const {
    std::vector<sf::Vector2f> positions;
    positions.reserve(vertexes_.size());
    for (const auto& vertex : vertexes_) positions.push_back(vertex.position);
    return positions;
}

bool GraphRenderer::isInsideCanvas(const sf::Vector2i pixel) const {
    const float x = static_cast<float>(pixel.x);
    const float y = static_cast<float>(pixel.y);

    return x >= canvasRect_.position.x &&
           y >= canvasRect_.position.y &&
           x < canvasRect_.position.x + canvasRect_.size.x &&
           y < canvasRect_.position.y + canvasRect_.size.y;
}

Vertex* GraphRenderer::findVertexAt(const sf::Vector2f worldPosition) {
    // Вершины проверяются в обратном порядке, чтобы верхняя из перекрывающихся была доступна мышью.
    const float hitRadius = settings_.radiusVertex + 4.0f;
    const float hitRadiusSquared = hitRadius * hitRadius;

    for (auto it = vertexes_.rbegin(); it != vertexes_.rend(); ++it) {
        const sf::Vector2f delta = worldPosition - it->position;
        if (delta.x * delta.x + delta.y * delta.y <= hitRadiusSquared) {
            return &*it;
        }
    }
    return nullptr;
}

float GraphRenderer::distanceToSegment(const sf::Vector2f point,
                                       const sf::Vector2f start,
                                       const sf::Vector2f end) {
    const sf::Vector2f segment = end - start;
    const sf::Vector2f toPoint = point - start;
    const float lengthSquared = segment.x * segment.x + segment.y * segment.y;

    if (lengthSquared <= 0.0001f) {
        return std::sqrt(toPoint.x * toPoint.x + toPoint.y * toPoint.y);
    }

    const float projection = std::clamp(
        (toPoint.x * segment.x + toPoint.y * segment.y) / lengthSquared,
        0.0f, 1.0f
    );
    const sf::Vector2f nearest = start + segment * projection;
    const sf::Vector2f difference = point - nearest;
    return std::sqrt(difference.x * difference.x + difference.y * difference.y);
}

Edge* GraphRenderer::findEdgeAt(const sf::Vector2f worldPosition) {
    // Ребро выбирается по минимальному расстоянию от курсора до отрезка.
    constexpr float hitDistance = 8.0f;

    for (auto it = edges_.rbegin(); it != edges_.rend(); ++it) {
        if (distanceToSegment(worldPosition, it->startPosition, it->endPosition) <= hitDistance) {
            return &*it;
        }
    }
    return nullptr;
}

Vertex* GraphRenderer::findVertexByCode(const std::string& code) {
    const auto it = std::find_if(vertexes_.begin(), vertexes_.end(),
        [&](const Vertex& vertex) { return vertex.code == code; });
    return it == vertexes_.end() ? nullptr : &*it;
}

void GraphRenderer::clearSelection() {
    for (auto& vertex : vertexes_) {
        vertex.selected = false;
    }
    for (auto& edge : edges_) {
        edge.selected = false;
    }
}

void GraphRenderer::updateHover(const sf::Vector2i pixel, sf::RenderWindow& window) {
    for (auto& vertex : vertexes_) {
        vertex.hovered = false;
    }
    for (auto& edge : edges_) {
        edge.hovered = false;
    }

    if (!isInsideCanvas(pixel)) {
        return;
    }

    const sf::Vector2f worldPosition = window.mapPixelToCoords(pixel, graphView_);
    if (Vertex* vertex = findVertexAt(worldPosition)) {
        vertex->hovered = true;
    } else if (Edge* edge = findEdgeAt(worldPosition)) {
        edge->hovered = true;
    }
}

void GraphRenderer::updateConnectedEdges(const std::string& vertexCode) {
    const Vertex* vertex = findVertexByCode(vertexCode);
    if (vertex == nullptr) {
        return;
    }

    // Координаты концов рёбер берутся из вершин, поэтому линии следуют за перетаскиваемой вершиной.
    for (auto& edge : edges_) {
        if (edge.startVertexCode == vertexCode) {
            edge.startPosition = vertex->position;
        }
        if (edge.endVertexCode == vertexCode) {
            edge.endPosition = vertex->position;
        }
    }
}

void GraphRenderer::moveVertex(const std::string& code, const sf::Vector2f position) {
    if (Vertex* vertex = findVertexByCode(code)) {
        vertex->position = position;
        updateConnectedEdges(code);
    }
}

bool GraphRenderer::hasEdgeBetween(const std::string& from, const std::string& to) const {
    for (const auto& edge : edges_) {
        if (edge.startVertexCode == from && edge.endVertexCode == to) {
            return true;
        }
        if (!isDirectedGraph_ &&
            edge.startVertexCode == to && edge.endVertexCode == from) {
            return true;
        }
    }
    return false;
}

bool GraphRenderer::createEdgeBetween(const std::string& from, const std::string& to) {
    if (from == to || hasEdgeBetween(from, to)) {
        return false;
    }

    Vertex* start = findVertexByCode(from);
    Vertex* finish = findVertexByCode(to);
    if (start == nullptr || finish == nullptr) {
        return false;
    }

    addEdge(start->position, finish->position, from + "->" + to, isDirectedGraph_);

    // Идентификаторы вершин числовые и совпадают с индексами в логической модели Graph.
    if (onEdgeAdded) {
        onEdgeAdded(static_cast<unsigned int>(std::stoul(from)),
                    static_cast<unsigned int>(std::stoul(to)));
    }
    return true;
}

void GraphRenderer::handleEvent(const sf::Event& event, sf::RenderWindow& window) {
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        // Клавиши-стрелки сдвигают камеру, не изменяя координаты самих вершин.
        constexpr float cameraStep = 45.0f;
        switch (keyPressed->code) {
            case sf::Keyboard::Key::Left:
                graphView_.move({-cameraStep, 0.0f});
                break;
            case sf::Keyboard::Key::Right:
                graphView_.move({cameraStep, 0.0f});
                break;
            case sf::Keyboard::Key::Up:
                graphView_.move({0.0f, -cameraStep});
                break;
            case sf::Keyboard::Key::Down:
                graphView_.move({0.0f, cameraStep});
                break;
            case sf::Keyboard::Key::Escape:
                setEditMode(EditMode::Select);
                break;
            case sf::Keyboard::Key::V:
                createVertexAtCursor();
                break;
            case sf::Keyboard::Key::E: {
                // Starting an edge is unambiguous only when exactly one vertex is selected.
                std::string selectedCode;
                std::size_t selectedCount = 0;
                for (const auto& vertex : vertexes_) {
                    if (vertex.selected) {
                        selectedCode = vertex.code;
                        ++selectedCount;
                    }
                }
                if (selectedCount == 1) {
                    beginEdgeFrom(selectedCode);
                }
                break;
            }
            case sf::Keyboard::Key::Delete:
            case sf::Keyboard::Key::Backspace:
                deleteSelected();
                break;
            default:
                break;
        }
        return;
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        const sf::Vector2i pixel = mousePressed->position;
        if (!isInsideCanvas(pixel)) {
            return;
        }

        const sf::Vector2f worldPosition = window.mapPixelToCoords(pixel, graphView_);
        currentMouseWorld_ = worldPosition;
        hasMouseWorldPosition_ = true;

        // В режиме выбора правая кнопка открывает контекстные действия,
        // а средняя кнопка по-прежнему перемещает холст.
        if (mousePressed->button == sf::Mouse::Button::Right &&
            editMode_ == EditMode::Select) {
            if (Vertex* vertex = findVertexAt(worldPosition)) {
                if (onContextMenu) onContextMenu(ContextTarget::Vertex, vertex->code, worldPosition);
            } else if (Edge* edge = findEdgeAt(worldPosition)) {
                if (onContextMenu) onContextMenu(ContextTarget::Edge, edge->code, worldPosition);
            } else {
                if (onContextMenu) onContextMenu(ContextTarget::Empty, "", worldPosition);
            }
            return;
        }

        if (mousePressed->button == sf::Mouse::Button::Middle ||
            (mousePressed->button == sf::Mouse::Button::Right &&
             editMode_ != EditMode::Select)) {
            isPanning_ = true;
            panMoved_ = false;
            panButton_ = mousePressed->button;
            lastMousePixel_ = pixel;
            return;
        }

        if (mousePressed->button != sf::Mouse::Button::Left) {
            return;
        }

        Vertex* clickedVertex = findVertexAt(worldPosition);

        if (editMode_ == EditMode::AddEdge) {
            // В этом режиме два последовательных щелчка по вершинам создают ребро.
            if (clickedVertex == nullptr) {
                return;
            }

            if (pendingEdgeStart_.empty()) {
                clearSelection();
                pendingEdgeStart_ = clickedVertex->code;
                clickedVertex->selected = true;
                return;
            }

            if (pendingEdgeStart_ == clickedVertex->code) {
                return;
            }

            // Сохраняем коды концов до сброса режима выбора.
            const std::string startCode = pendingEdgeStart_;
            const std::string endCode = clickedVertex->code;
            const bool created = createEdgeBetween(startCode, endCode);

            clearSelection();
            if (created) {
                pendingEdgeStart_.clear();
                editMode_ = EditMode::Select;

                // Выделяем созданное ребро, чтобы его можно было сразу удалить.
                const std::string newEdgeCode = startCode + "->" + endCode;
                const auto edgeIt = std::find_if(edges_.begin(), edges_.end(),
                    [&](const Edge& edge) { return edge.code == newEdgeCode; });
                if (edgeIt != edges_.end()) {
                    edgeIt->selected = true;
                }
            } else {
                // Если ребро уже существует, выбранная вершина становится новым началом.
                pendingEdgeStart_ = endCode;
                if (Vertex* nextStart = findVertexByCode(endCode)) {
                    nextStart->selected = true;
                }
            }
            return;
        }
        bool shiftPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
        // В обычном режиме приоритет выбора у вершины, затем у ребра.
        if (clickedVertex != nullptr) {
            if (shiftPressed) {
                // Shift-click toggles membership without starting a drag.
                clickedVertex->selected = !clickedVertex->selected;
                return;
            }

            clearSelection();
            clickedVertex->selected = true;
            draggedVertexCode_ = clickedVertex->code;
            dragOffset_ = clickedVertex->position - worldPosition;
            isDraggingVertex_ = true;
            return;
        }

        if (Edge* clickedEdge = findEdgeAt(worldPosition)) {
            if (shiftPressed) {
                clickedEdge->selected = !clickedEdge->selected;
            } else {
                clearSelection();
                clickedEdge->selected = true;
            }
            return;
        }

        // Перетаскивание пустого места левой кнопкой также перемещает камеру.
        clearSelection();
        isPanning_ = true;
        panMoved_ = false;
        panButton_ = sf::Mouse::Button::Left;
        lastMousePixel_ = pixel;
        return;
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2i pixel = mouseMoved->position;
        if (isInsideCanvas(pixel)) {
            currentMouseWorld_ = window.mapPixelToCoords(pixel, graphView_);
            hasMouseWorldPosition_ = true;
        }

        if (isDraggingVertex_) {
            // Ограничиваем указатель холстом, чтобы вершину нельзя было спрятать под панелью.
            const int minX = static_cast<int>(canvasRect_.position.x);
            const int minY = static_cast<int>(canvasRect_.position.y);
            const int maxX = static_cast<int>(canvasRect_.position.x + canvasRect_.size.x - 1.0f);
            const int maxY = static_cast<int>(canvasRect_.position.y + canvasRect_.size.y - 1.0f);
            const sf::Vector2i clampedPixel{
                std::clamp(pixel.x, minX, maxX),
                std::clamp(pixel.y, minY, maxY)
            };

            moveVertex(draggedVertexCode_,
                       window.mapPixelToCoords(clampedPixel, graphView_) + dragOffset_);
            updateHover(pixel, window);
            return;
        }

        if (isPanning_) {
            const sf::Vector2i delta = pixel - lastMousePixel_;
            if (delta.x != 0 || delta.y != 0) {
                // Двигаем камеру в противоположную сторону движения курсора.
                graphView_.move({
                    -static_cast<float>(delta.x),
                    -static_cast<float>(delta.y)
                });
                panMoved_ = true;
                lastMousePixel_ = pixel;

                // Во время перемещения холста пересчитываем объект под курсором,
                // чтобы подсветка не оставалась на элементе из старого положения камеры.
                updateHover(pixel, window);
            }
            return;
        }

        updateHover(pixel, window);
        return;
    }

    if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (mouseReleased->button == sf::Mouse::Button::Left) {
            isDraggingVertex_ = false;
            draggedVertexCode_.clear();
        }

        if (isPanning_ && mouseReleased->button == panButton_) {
            isPanning_ = false;
        }

        if (!isDraggingVertex_ && !isPanning_) {
            updateHover(mouseReleased->position, window);
        }
    }
}

void GraphRenderer::render(sf::RenderWindow& window) {
    if (!viewInitialized_) {
        setCanvasRect(canvasRect_, window.getSize());
    }

    const sf::View previousView = window.getView();
    window.setView(graphView_);

    // Рёбра рисуются первыми, чтобы вершины визуально оставались поверх линий.
    for (const auto& edge : edges_) {
        drawEdge(edge, window);
    }
    for (const auto& vertex : vertexes_) {
        drawVertex(vertex, window);
    }

    // Пока выбирается вторая вершина, показываем ребро от первой вершины до курсора.
    if (editMode_ == EditMode::AddEdge && !pendingEdgeStart_.empty()) {
        if (const Vertex* startVertex = findVertexByCode(pendingEdgeStart_)) {
            sf::Vector2f direction = currentMouseWorld_ - startVertex->position;
            const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
            if (length > 1.0f) {
                direction /= length;
                const sf::Vector2f begin = startVertex->position + direction * settings_.radiusVertex;
                const sf::Vector2f finish = currentMouseWorld_;
                const sf::Color previewColor(100, 210, 255);
                const sf::Vertex preview[] = {{begin, previewColor}, {finish, previewColor}};
                window.draw(preview, 2, sf::PrimitiveType::Lines);

                if (isDirectedGraph_) {
                    const float angle = std::atan2(direction.y, direction.x);
                    sf::ConvexShape arrow;
                    arrow.setPointCount(3);
                    arrow.setPoint(0, finish);
                    arrow.setPoint(1, finish + sf::Vector2f{
                        settings_.arrowLength * std::cos(angle + 2.6f),
                        settings_.arrowLength * std::sin(angle + 2.6f)});
                    arrow.setPoint(2, finish + sf::Vector2f{
                        settings_.arrowLength * std::cos(angle - 2.6f),
                        settings_.arrowLength * std::sin(angle - 2.6f)});
                    arrow.setFillColor(previewColor);
                    window.draw(arrow);
                }
            }
        }
    }

    // Возвращаем исходную камеру перед отрисовкой TGUI.
    window.setView(previousView);
}

void GraphRenderer::updateAnimation(const float dt) {
    if (animation_.empty()) {
        return;
    }

    const float step = dt * settings_.speedAnimation;
    const std::size_t waveSize = std::max<std::size_t>(1, settings_.simultaneousAnimations);
    const float phaseStep = 100.0f / static_cast<float>(waveSize);

    for (auto& element : animation_) {
        if (element->animationActive) {
            element->progressAnimation(step);
        }
    }

    if (nextAnimation_ == 0) {
        animation_[0]->startAnimation();
        nextAnimation_ = 1;
    }

    while (nextAnimation_ < animation_.size()) {
        const auto& previous = animation_[nextAnimation_ - 1];
        if (previous->animation >= phaseStep) {
            animation_[nextAnimation_]->startAnimation();
            ++nextAnimation_;
        } else {
            break;
        }
    }

    if (nextAnimation_ >= animation_.size()) {
        const bool active = std::any_of(animation_.begin(), animation_.end(),
            [](const GraphElement* element) { return element->animationActive; });

        if (!active) {
            stopAnimation();
        }
    }
}

void GraphRenderer::addVertex(const sf::Vector2f position, std::string code) {
    // Останавливаем анимацию до изменения вектора, чтобы не оставить висячие указатели.
    stopAnimation();
    vertexes_.emplace_back(position, std::move(code));
}

void GraphRenderer::addEdge(const sf::Vector2f startPosition, const sf::Vector2f endPosition,
                            std::string code, const bool isDirected) {
    stopAnimation();
    edges_.emplace_back(startPosition, endPosition, std::move(code), isDirected);
}

void GraphRenderer::createVertexAt(const sf::Vector2f position) {
    // Do not create a vertex directly on top of an existing one.
    if (findVertexAt(position) != nullptr) {
        return;
    }

    const unsigned int id = static_cast<unsigned int>(vertexes_.size());
    addVertex(position, std::to_string(id));
    clearSelection();
    if (Vertex* created = findVertexByCode(std::to_string(id))) {
        created->selected = true;
    }
    pendingEdgeStart_.clear();
    editMode_ = EditMode::Select;

    if (onVertexAdded) {
        onVertexAdded(id);
    }
}

void GraphRenderer::createVertexAtCursor() {
    const sf::Vector2f anchor = hasMouseWorldPosition_ ? currentMouseWorld_ : graphView_.getCenter();
    if (findVertexAt(anchor) == nullptr) {
        createVertexAt(anchor);
        return;
    }

    // If the cursor is already over a vertex, place the new one in the nearest free spot.
    const float spacing = std::max(settings_.radiusVertex * 2.5f, 36.0f);
    const std::vector<sf::Vector2f> offsets{
        {spacing, 0.0f}, {-spacing, 0.0f}, {0.0f, spacing}, {0.0f, -spacing},
        {spacing, spacing}, {-spacing, spacing}, {spacing, -spacing}, {-spacing, -spacing}
    };
    for (const auto& offset : offsets) {
        const sf::Vector2f candidate = anchor + offset;
        if (findVertexAt(candidate) == nullptr) {
            createVertexAt(candidate);
            return;
        }
    }
}

void GraphRenderer::deleteEdge(const std::string& code) {
    const auto edge = std::find_if(edges_.begin(), edges_.end(),
        [&](const Edge& item) { return item.code == code; });
    if (edge == edges_.end()) {
        return;
    }

    const unsigned int from = static_cast<unsigned int>(std::stoul(edge->startVertexCode));
    const unsigned int to = static_cast<unsigned int>(std::stoul(edge->endVertexCode));

    stopAnimation();
    edges_.erase(edge);
    if (onEdgeRemoved) {
        onEdgeRemoved(from, to);
    }
}

void GraphRenderer::renumberAfterVertexRemoval(const unsigned int removedVertex) {
    // После удаления вершины все следующие номера и ссылки на них уменьшаются на единицу.
    for (auto& vertex : vertexes_) {
        const unsigned int id = static_cast<unsigned int>(std::stoul(vertex.code));
        if (id > removedVertex) {
            vertex.code = std::to_string(id - 1);
        }
    }

    for (auto& edge : edges_) {
        unsigned int from = static_cast<unsigned int>(std::stoul(edge.startVertexCode));
        unsigned int to = static_cast<unsigned int>(std::stoul(edge.endVertexCode));

        if (from > removedVertex) {
            --from;
        }
        if (to > removedVertex) {
            --to;
        }

        edge.startVertexCode = std::to_string(from);
        edge.endVertexCode = std::to_string(to);
        edge.code = edge.startVertexCode + "->" + edge.endVertexCode;
    }
}

void GraphRenderer::deleteVertex(const std::string& code) {
    unsigned int removedVertex;
    try {
        removedVertex = static_cast<unsigned int>(std::stoul(code));
    } catch (const std::exception&) {
        return;
    }

    const auto vertex = std::find_if(vertexes_.begin(), vertexes_.end(),
        [&](const Vertex& item) { return item.code == code; });
    if (vertex == vertexes_.end()) {
        return;
    }

    stopAnimation();

    // Удаление вершины каскадно удаляет все её инцидентные рёбра.
    vertexes_.erase(vertex);
    edges_.erase(std::remove_if(edges_.begin(), edges_.end(),
        [&](const Edge& edge) {
            return edge.startVertexCode == code || edge.endVertexCode == code;
        }), edges_.end());

    renumberAfterVertexRemoval(removedVertex);
    pendingEdgeStart_.clear();
    draggedVertexCode_.clear();
    if (onVertexRemoved) {
        onVertexRemoved(removedVertex);
    }
}

bool GraphRenderer::deleteSelected() {
    std::vector<std::string> selectedEdgeCodes;
    std::vector<unsigned int> selectedVertexIds;

    for (const auto& edge : edges_) {
        if (edge.selected) {
            selectedEdgeCodes.push_back(edge.code);
        }
    }
    for (const auto& vertex : vertexes_) {
        if (vertex.selected) {
            selectedVertexIds.push_back(static_cast<unsigned int>(std::stoul(vertex.code)));
        }
    }

    if (selectedEdgeCodes.empty() && selectedVertexIds.empty()) {
        return false;
    }

    // Удаляем выбранные рёбра до вершин, пока их исходные идентификаторы ещё стабильны.
    for (const auto& code : selectedEdgeCodes) {
        deleteEdge(code);
    }

    // Удаление вершин с конца предотвращает сдвиг идентификаторов ещё не удалённых вершин.
    std::sort(selectedVertexIds.begin(), selectedVertexIds.end(), std::greater<unsigned int>());
    selectedVertexIds.erase(std::unique(selectedVertexIds.begin(), selectedVertexIds.end()),
                            selectedVertexIds.end());
    for (const unsigned int id : selectedVertexIds) {
        deleteVertex(std::to_string(id));
    }

    clearSelection();
    editMode_ = EditMode::Select;
    pendingEdgeStart_.clear();
    return true;
}

void GraphRenderer::startAnimation(const std::vector<unsigned int>& animation) {
    // Перед запуском алгоритма снимаем пользовательское выделение.
    clearSelection();
    stopAnimation();

    if (animation.empty()) {
        return;
    }

    isAnimated_ = true;
    std::vector<std::string> codes;
    codes.reserve(animation.size());

    for (const auto vertex : animation) {
        codes.push_back(std::to_string(vertex));
    }

    for (std::size_t i = 0; i < codes.size(); ++i) {
        const auto vertexIt = std::find_if(vertexes_.begin(), vertexes_.end(),
            [&](const Vertex& vertex) { return vertex.code == codes[i]; });

        if (vertexIt != vertexes_.end()) {
            animation_.push_back(&*vertexIt);
        }

        if (i + 1 < codes.size()) {
            const auto edgeIt = std::find_if(edges_.begin(), edges_.end(),
                [&](const Edge& edge) {
                    return (edge.startVertexCode == codes[i] && edge.endVertexCode == codes[i + 1]) ||
                           (!edge.isDirected && edge.startVertexCode == codes[i + 1] &&
                            edge.endVertexCode == codes[i]);
                });

            if (edgeIt != edges_.end()) {
                animation_.push_back(&*edgeIt);
            }
        }
    }

    if (animation_.empty()) {
        isAnimated_ = false;
    }
}

void GraphRenderer::stopAnimation() {
    isAnimated_ = false;
    animation_.clear();

    // Сбрасываем состояние анимации всех элементов, чтобы после остановки
    // не оставались частично подсвеченные вершины или рёбра.
    for (auto& vertex : vertexes_) {
        vertex.resetAnimation();
    }
    for (auto& edge : edges_) {
        edge.resetAnimation();
    }

    nextAnimation_ = 0;
    nextAnimationPhase_ = 0.0f;
    reachedEnd_.clear();
}

void GraphRenderer::drawVertex(const Vertex& vertex, sf::RenderWindow& window) const {
    sf::CircleShape circle(settings_.radiusVertex);
    circle.setOrigin(sf::Vector2f(settings_.radiusVertex, settings_.radiusVertex));
    circle.setPosition(vertex.position);

    sf::Color currentColor = vertex.animationDirection == 1
        ? Settings::LerpColor(vertex.animation, settings_.vertexColor, settings_.selectedVertexColor)
        : settings_.selectedVertexColor;

    // Выбор и наведение имеют приоритет над цветом анимации.
    if (vertex.hovered) {
        currentColor = settings_.hoveredVertexColor;
    }
    if (vertex.selected) {
        currentColor = settings_.selectedStateVertexColor;
    }

    circle.setFillColor(currentColor);
    circle.setOutlineThickness(settings_.thicknessOutline);
    circle.setOutlineColor(vertex.selected ? settings_.selectedStateVertexColor :
                           (vertex.hovered ? settings_.hoveredVertexColor : settings_.outlineColor));
    window.draw(circle);

    sf::Text text(settings_.defaultFont);
    text.setString(vertex.code);
    text.setCharacterSize(settings_.sizeVertexText);
    text.setFillColor(settings_.vertexTextColor);
    const auto bounds = text.getLocalBounds();
    text.setOrigin(bounds.getCenter());
    text.setPosition(vertex.position);
    window.draw(text);
}

void GraphRenderer::drawEdge(const Edge& edge, sf::RenderWindow& window) const {
    sf::Vector2f direction = edge.endPosition - edge.startPosition;
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length <= 0.0001f) {
        return;
    }

    direction /= length;
    const sf::Vector2f start = edge.startPosition + direction * settings_.radiusVertex;
    const sf::Vector2f finish = edge.endPosition - direction * settings_.radiusVertex;
    const float angle = std::atan2(direction.y, direction.x);

    sf::Color currentColor = edge.animationDirection == 1
        ? Settings::LerpColor(edge.animation, settings_.edgeColor, settings_.selectedEdgeColor)
        : settings_.selectedEdgeColor;

    if (edge.hovered) {
        currentColor = settings_.hoveredEdgeColor;
    }
    if (edge.selected) {
        currentColor = settings_.selectedStateEdgeColor;
    }

    const sf::Vertex line[] = {
        {start, currentColor},
        {finish, currentColor}
    };
    window.draw(line, 2, sf::PrimitiveType::Lines);

    if (edge.isDirected) {
        sf::Vector2f left, right;
        left.x = finish.x + settings_.arrowLength * std::cos(angle + 2.6f);
        left.y = finish.y + settings_.arrowLength * std::sin(angle + 2.6f);
        right.x = finish.x + settings_.arrowLength * std::cos(angle - 2.6f);
        right.y = finish.y + settings_.arrowLength * std::sin(angle - 2.6f);

        sf::ConvexShape arrow;
        arrow.setFillColor(currentColor);
        arrow.setPointCount(3);
        arrow.setPoint(0, finish);
        arrow.setPoint(1, left);
        arrow.setPoint(2, right);
        window.draw(arrow);
    }
}

void GraphRenderer::update(const float dt) {
    if (isAnimated_) {
        updateAnimation(dt);
    }
}

void GraphRenderer::Clear() {
    stopAnimation();
    animation_.clear();
    vertexes_.clear();
    edges_.clear();
    clearSelection();
    pendingEdgeStart_.clear();
    draggedVertexCode_.clear();
    isDraggingVertex_ = false;
    isPanning_ = false;
}

