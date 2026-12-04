#pragma once
#include <TGUI/Backend/SFML-Graphics.hpp>
#include <TGUI/TGUI.hpp>
#include "GraphRenderer.h"

class UIManager
{
public:

    void create(tgui::Gui& gui);
    std::function<void()> onStartAnimation;
    std::function<void()> onLoadGraph;
    void setSelectGraphs(const std::vector<std::string>& selectGraphs) const;
    [[nodiscard]] std::string getSelectedGraph() const;
    [[nodiscard]] bool isDirectGraph() const;
    void setWarningText(std::string text);

    // Добавляет сообщение в нижнюю панель системного журнала с текущим временем.
    void addLogMessage(const std::string& message);

private:

    tgui::Panel::Ptr menu;
    tgui::ComboBox::Ptr selectGraph;
    tgui::Button::Ptr startAnimation;
    tgui::Button::Ptr loadGraph;
    tgui::CheckBox::Ptr isDirectedGraph;
    tgui::Label::Ptr warningLabel;

    // Элементы нижней панели системных сообщений.
    tgui::Panel::Ptr logPanel;
    tgui::Label::Ptr logTitle;
    tgui::ListBox::Ptr logList;
};
