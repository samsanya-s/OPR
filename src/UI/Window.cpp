#include "Window.h"

Window::Window(Settings& settings)
    : m_window(sf::VideoMode(sf::Vector2u(1400, 900)), "Graph Editor"),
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

void Window::processEvents()
{

    while (const std::optional event = m_window.pollEvent())
    {
        m_gui.handleEvent(event.value());
        if (event->is<sf::Event::Closed>()) {

            m_window.close();
        }
    }
}

void Window::render(GraphRenderer& graphRenderer)
{
    m_window.clear(sf::Color(40,40,40));
    graphRenderer.render(m_window);
    m_gui.draw();
    m_window.display();
}

Window::~Window() = default;

sf::Vector2f Window::getWindowCenter() const {
    sf::Vector2f center;
    center.x = m_window.getSize().x / 2;
    center.y = m_window.getSize().y / 2;
    return center;
}

bool Window::isOpen() const {
    return m_window.isOpen();
}
