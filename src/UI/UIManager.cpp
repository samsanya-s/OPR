#include "UIManager.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

void UIManager::create(tgui::Gui& gui)
{
    menu = tgui::Panel::create({"250", "100%"});
    menu->getRenderer()->setBackgroundColor(tgui::Color(60, 60, 60));
    gui.add(menu);

    loadGraph = tgui::Button::create("Загрузить граф");
    loadGraph->setPosition(20, 20);
    loadGraph->setSize(210, 40);
    menu->add(loadGraph);

    selectGraph = tgui::ComboBox::create();
    selectGraph->setSize(210, 40);
    selectGraph->setPosition(20, 70);
    menu->add(selectGraph);

    isDirectedGraph = tgui::CheckBox::create();
    isDirectedGraph->setText("Ориентированный граф");
    isDirectedGraph->setPosition(20, 120);
    isDirectedGraph->setSize(40, 40);
    isDirectedGraph->getRenderer()->setTextColor(tgui::Color::Black);
    isDirectedGraph->getRenderer()->setTextColorCheckedHover(tgui::Color::White);
    menu->add(isDirectedGraph);

    startAnimation = tgui::Button::create("Начать анимацию");
    startAnimation->setPosition(20, 170);
    startAnimation->setSize(210, 40);
    menu->add(startAnimation);

    warningLabel = tgui::Label::create();
    warningLabel->getRenderer()->setTextColor(tgui::Color::Red);
    warningLabel->setSize(210, 40);
    warningLabel->setPosition(20, 220);
    menu->add(warningLabel);

    editorTitle = tgui::Label::create("Редактирование графа");
    editorTitle->setPosition(20, 265);
    editorTitle->setSize(210, 25);
    editorTitle->getRenderer()->setTextColor(tgui::Color::White);
    menu->add(editorTitle);

    selectModeButton = tgui::Button::create("Выбор и перемещение");
    selectModeButton->setPosition(20, 295);
    selectModeButton->setSize(210, 35);
    menu->add(selectModeButton);

    addVertexButton = tgui::Button::create("Добавить вершину");
    addVertexButton->setPosition(20, 337);
    addVertexButton->setSize(210, 35);
    menu->add(addVertexButton);

    addEdgeButton = tgui::Button::create("Добавить ребро");
    addEdgeButton->setPosition(20, 379);
    addEdgeButton->setSize(210, 35);
    menu->add(addEdgeButton);

    deleteSelectedButton = tgui::Button::create("Удалить выбранное");
    deleteSelectedButton->setPosition(20, 421);
    deleteSelectedButton->setSize(210, 35);
    menu->add(deleteSelectedButton);

    centerGraphButton = tgui::Button::create("Центрировать граф");
    centerGraphButton->setPosition(20, 463);
    centerGraphButton->setSize(210, 35);
    menu->add(centerGraphButton);

    editorHint = tgui::Label::create(
        "Вершины: перетаскивайте ЛКМ.\n"
        "Холст: ЛКМ по пустому месту или ПКМ/средняя кнопка.\n"
        "Стрелки: сдвиг области. Ребро: две вершины."
    );
    editorHint->setPosition(20, 510);
    editorHint->setSize(210, 95);
    editorHint->getRenderer()->setTextColor(tgui::Color(210, 210, 210));
    menu->add(editorHint);

    // Нижняя панель занимает только рабочую область справа от меню.
    logPanel = tgui::Panel::create({"100%-250", "25%"});
    logPanel->setPosition({"250", "75%"});
    logPanel->getRenderer()->setBackgroundColor(tgui::Color(50, 50, 50));
    gui.add(logPanel);

    logTitle = tgui::Label::create("Системные сообщения");
    logTitle->setPosition(10, 7);
    logTitle->setSize({"100%-20", 24});
    logTitle->getRenderer()->setTextColor(tgui::Color::White);
    logPanel->add(logTitle);

    logList = tgui::ListBox::create();
    logList->setPosition(10, 35);
    logList->setSize({"100%-20", "100%-45"});
    logList->setAutoScroll(true);
    logList->setMaximumItems(100);
    logList->setTextSize(14);
    logList->getRenderer()->setBackgroundColor(tgui::Color(35, 35, 35));
    logList->getRenderer()->setTextColor(tgui::Color(220, 220, 220));
    logPanel->add(logList);

    startAnimation->onPress([this]() {
        if (onStartAnimation) onStartAnimation();
    });

    loadGraph->onPress([this]() {
        if (onLoadGraph) onLoadGraph();
    });

    selectModeButton->onPress([this]() {
        if (onSelectMode) onSelectMode();
    });

    addVertexButton->onPress([this]() {
        if (onAddVertexMode) onAddVertexMode();
    });

    addEdgeButton->onPress([this]() {
        if (onAddEdgeMode) onAddEdgeMode();
    });

    deleteSelectedButton->onPress([this]() {
        if (onDeleteSelected) onDeleteSelected();
    });

    centerGraphButton->onPress([this]() {
        if (onCenterGraph) onCenterGraph();
    });
}

void UIManager::setSelectGraphs(const std::vector<std::string>& selectGraphs) const {
    for (const std::string& graphFile : selectGraphs) {
        selectGraph->addItem(graphFile);
    }

    // Не обращаемся к нулевому элементу, если каталог графов пока пуст.
    if (!selectGraphs.empty()) {
        selectGraph->setSelectedItem(selectGraphs.front());
    }
}

std::string UIManager::getSelectedGraph() const {
    return selectGraph->getSelectedItem().toStdString();
}

bool UIManager::isDirectGraph() const {
    return isDirectedGraph->isChecked();
}

void UIManager::setWarningText(std::string text) {
    warningLabel->setText(text);
}

void UIManager::addLogMessage(const std::string& message) {
    // Получаем текущее локальное время для временной метки записи.
    const auto now = std::chrono::system_clock::now();
    const std::time_t currentTime = std::chrono::system_clock::to_time_t(now);
    const std::tm* localTime = std::localtime(&currentTime);

    std::ostringstream logEntry;
    if (localTime != nullptr) {
        logEntry << std::put_time(localTime, "%H:%M:%S");
    } else {
        logEntry << "??:??:??";
    }

    logEntry << " — " << message;

    // Храним не более 100 записей, удаляя наиболее старую перед добавлением новой.
    constexpr std::size_t maxLogEntries = 100;
    if (logList->getItemCount() >= maxLogEntries) {
        logList->removeItemByIndex(0);
    }

    logList->addItem(logEntry.str());
}
