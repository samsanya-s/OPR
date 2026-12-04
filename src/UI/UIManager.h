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
    [[nodiscard]] bool UIManager::isDirectGraph() const;
    void setWarningText(std::string text);
private:

    tgui::Panel::Ptr menu;
    tgui::ComboBox::Ptr selectGraph;
    tgui::Button::Ptr startAnimation;
    tgui::Button::Ptr loadGraph;
    tgui::CheckBox::Ptr isDirectedGraph;
    tgui::Label::Ptr warningLabel;
};