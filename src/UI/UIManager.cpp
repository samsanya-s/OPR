#include "UIManager.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

void UIManager::create(tgui::Gui& gui)
{
    menu = tgui::Panel::create({"250", "100%"});

    menu->getRenderer()->setBackgroundColor(
        tgui::Color(60,60,60));

    gui.add(menu);

    startAnimation = tgui::Button::create("Начать анимацию");
    startAnimation->setPosition(20,170);
    startAnimation->setSize(210,40);
    menu->add(startAnimation);

    loadGraph = tgui::Button::create("Загрузить граф");
    loadGraph->setPosition(20,20);
    loadGraph->setSize(210,40);
    menu->add(loadGraph);

    selectGraph = tgui::ComboBox::create();
    selectGraph->setSize(210, 40);
    selectGraph->setPosition(20, 70);
    menu->add(selectGraph);

    isDirectedGraph = tgui::CheckBox::create();
    isDirectedGraph->setText("Ориентированный граф");
    isDirectedGraph->setPosition(20,120);
    isDirectedGraph->setSize(40,40);
    isDirectedGraph->getRenderer()->setTextColor(tgui::Color::Black);
    isDirectedGraph->getRenderer()->setTextColorCheckedHover(tgui::Color::White);

    menu->add(isDirectedGraph);

    warningLabel = tgui::Label::create();
    warningLabel->getRenderer()->setTextColor(tgui::Color::Red);
    warningLabel->setSize(210, 40);
    warningLabel->setPosition(20, 220);
    menu->add(warningLabel);

    // Создаём нижнюю панель справа от основного меню.
    // Проценты позволяют панели сохранять положение при изменении размера окна.
    logPanel = tgui::Panel::create({"100%-250", "25%"});
    logPanel->setPosition({"250", "75%"});
    logPanel->getRenderer()->setBackgroundColor(tgui::Color(50, 50, 50));
    gui.add(logPanel);

    logTitle = tgui::Label::create("Системные сообщения");
    logTitle->setPosition(10, 7);
    logTitle->setSize({"100%-20", 24});
    logTitle->getRenderer()->setTextColor(tgui::Color::White);
    logPanel->add(logTitle);

    // ListBox автоматически прокручивается к последнему добавленному сообщению.
    logList = tgui::ListBox::create();
    logList->setPosition(10, 35);
    logList->setSize({"100%-20", "100%-45"});
    logList->setAutoScroll(true);
    // Ограничиваем историю последними 100 событиями, чтобы журнал не рос бесконечно.
    logList->setMaximumItems(100);
    logList->setTextSize(14);
    logList->getRenderer()->setBackgroundColor(tgui::Color(35, 35, 35));
    logList->getRenderer()->setTextColor(tgui::Color(220, 220, 220));
    logPanel->add(logList);

    startAnimation->onPress([this]()
    {
        if (onStartAnimation) onStartAnimation();
    });

    loadGraph->onPress([this]()
    {
        if (onLoadGraph) {
            onLoadGraph();
        }
    });
}

void UIManager::setSelectGraphs(const std::vector<std::string>& selectGraphs) const {
    for (const std::string& sG : selectGraphs) {
        selectGraph->addItem(sG);
    }
    selectGraph->setSelectedItem(selectGraphs[0]);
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
        // Резервная метка на случай, если библиотека времени не вернула локальное время.
        logEntry << "??:??:??";
    }

    logEntry << " — " << message;

    // При заполнении журнала удаляем самую старую запись перед добавлением новой.
    constexpr std::size_t maxLogEntries = 100;
    if (logList->getItemCount() >= maxLogEntries) {
        logList->removeItemByIndex(0);
    }

    logList->addItem(logEntry.str());
}
