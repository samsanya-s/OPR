#pragma once

#include <TGUI/Backend/SFML-Graphics.hpp>
#include <TGUI/TGUI.hpp>

#include "GraphRenderer.h"

class UIManager {
public:
    void create(tgui::Gui& gui);

    std::function<void()> onStartAnimation;
    std::function<void()> onLoadGraph;
    std::function<void()> onSelectMode;
    std::function<void()> onAddVertexMode;
    std::function<void()> onAddEdgeMode;
    std::function<void()> onDeleteSelected;
    std::function<void()> onCenterGraph;

    void setSelectGraphs(const std::vector<std::string>& selectGraphs) const;
    [[nodiscard]] std::string getSelectedGraph() const;
    [[nodiscard]] bool isDirectGraph() const;
    void setWarningText(std::string text);
    void addLogMessage(const std::string& message);

private:
    tgui::Panel::Ptr menu;
    tgui::ComboBox::Ptr selectGraph;
    tgui::Button::Ptr startAnimation;
    tgui::Button::Ptr loadGraph;
    tgui::CheckBox::Ptr isDirectedGraph;
    tgui::Label::Ptr warningLabel;

    // Кнопки переключают режим редактирования и вызывают операции над выбранным элементом.
    tgui::Label::Ptr editorTitle;
    tgui::Button::Ptr selectModeButton;
    tgui::Button::Ptr addVertexButton;
    tgui::Button::Ptr addEdgeButton;
    tgui::Button::Ptr deleteSelectedButton;
    tgui::Button::Ptr centerGraphButton;
    tgui::Label::Ptr editorHint;

    // Элементы нижней панели системных сообщений.
    tgui::Panel::Ptr logPanel;
    tgui::Label::Ptr logTitle;
    tgui::ListBox::Ptr logList;
};
