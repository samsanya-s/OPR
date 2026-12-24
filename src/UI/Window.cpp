#include "Window.h"

#include <algorithm>

Window::Window(Settings& settings)
    : m_window(sf::VideoMode(sf::Vector2u(1400, 900)), settings.windowTitle),
      m_gui(m_window),
      settings_(settings)
{
    m_window.setFramerateLimit(60);
    settings_ = settings;
}

tgui::Gui& Window::getGUI() {
    return m_gui;
}

float Window::getDt() {
    return clock_.restart().asSeconds();
}

sf::FloatRect Window::getGraphAreaRect() const {
    // Граф занимает область справа от меню и над нижней панелью системных сообщений.
    constexpr float menuWidth = 250.0f;
    constexpr float graphHeightRatio = 0.75f;

    const sf::Vector2u windowSize = m_window.getSize();
    const float width = std::max(0.0f, static_cast<float>(windowSize.x) - menuWidth);
    const float height = static_cast<float>(windowSize.y) * graphHeightRatio;

    return sf::FloatRect({menuWidth, 0.0f}, {width, height});
}

sf::Vector2u Window::getSize() const {
    return m_window.getSize();
}

sf::Vector2f Window::getGraphAreaCenter() const {
    const sf::FloatRect area = getGraphAreaRect();
    return {
        area.position.x + area.size.x / 2.0f,
        area.position.y + area.size.y / 2.0f
    };
}

void Window::processEvents(GraphRenderer& graphRenderer) {
    // Обновляем viewport перед обработкой событий, в том числе после изменения размера окна.
    graphRenderer.setCanvasRect(getGraphAreaRect(), m_window.getSize());

    while (const std::optional event = m_window.pollEvent()) {
        // Сначала события получает TGUI. Графический обработчик игнорирует координаты UI-панелей.
        const bool handledByGui = m_gui.handleEvent(event.value());

        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }

        // Не передаём графическому редактору клики, уже обработанные TGUI.
        // Иначе нажатие по пункту контекстного меню одновременно меняет сам граф.
        const bool isMousePress = event->is<sf::Event::MouseButtonPressed>();

        // Блокируем только нажатия мыши, обработанные интерфейсом, чтобы клик по пункту
        // контекстного меню не менял граф. Перемещения и отпускания продолжают поступать
        // в GraphRenderer: иначе перетаскивание вершины могло бы "залипнуть" при выходе
        // курсора за пределы холста. Клавиши-стрелки также остаются доступны камере.
        if (!handledByGui || !isMousePress) {
            graphRenderer.handleEvent(event.value(), m_window);
        }
    }
}

void Window::render(GraphRenderer& graphRenderer) {
    graphRenderer.setCanvasRect(getGraphAreaRect(), m_window.getSize());

    m_window.clear(sf::Color(40, 40, 40));
    graphRenderer.render(m_window);
    m_gui.draw();
    m_window.display();
}

Window::~Window() = default;

sf::Vector2f Window::getWindowCenter() const {
    const sf::Vector2u size = m_window.getSize();
    return {
        static_cast<float>(size.x) / 2.0f,
        static_cast<float>(size.y) / 2.0f
    };
}

bool Window::isOpen() const {
    return m_window.isOpen();
}
