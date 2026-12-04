#include "UIManager.h"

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
