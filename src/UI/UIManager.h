#pragma once

#include <TGUI/Backend/SFML-Graphics.hpp>
#include <TGUI/TGUI.hpp>

#include "../Application/Settings.h"
#include "GraphRenderer.h"

class UIManager {
public:
    void create(tgui::Gui& gui, Settings& settings);
    void setDefaultDirectory(const std::string& path);

    std::function<void()> onStartAnimation;
    std::function<void()> onCenterGraph;
    std::function<void()> onDeleteSelected;
    // std::function<void(GraphRenderer::EditMode)> onModeChanged;
    std::function<void(const std::string&)> onLoadGraphFile;
    std::function<void(const std::string&)> onSaveGraphFile;
    std::function<void(const std::string&)> onDirectoryChanged;
    std::function<void(bool)> onDirectedChanged;
    std::function<void(const std::string&, sf::Vector2f, const std::string Code)> onContextAction;

    // void setEditMode(GraphRenderer::EditMode mode);
    void setWarningText(std::string text);
    void addLogMessage(const std::string& message, const std::string& type = "Информация");
    void showContextMenu(GraphRenderer::ContextTarget target, const std::string& code, sf::Vector2f worldPosition);
    void setDirectedGraph(bool directed);
    void showInfo();

private:
    tgui::Gui* gui_{};
    Settings* settings_{};
    std::string defaultDirectory_{"../graphs/"};

    tgui::Panel::Ptr menu;
    tgui::Button::Ptr openGraphButton;
    tgui::Button::Ptr saveGraphButton;
    tgui::Button::Ptr startAnimationButton;
    tgui::CheckBox::Ptr directedCheckBox;
    tgui::Label::Ptr warningLabel;

    // Режимы представлены компактными переключателями с пиктограммами.
    // tgui::Label::Ptr editorTitle;
    // tgui::ToggleButton::Ptr selectModeButton;
    // tgui::ToggleButton::Ptr addVertexButton;
    // tgui::ToggleButton::Ptr addEdgeButton;
    // tgui::Button::Ptr deleteSelectedButton;
    tgui::Button::Ptr centerGraphButton;
    tgui::Button::Ptr infoButton;
    tgui::Button::Ptr settingsButton;

    tgui::Panel::Ptr logPanel;
    tgui::Label::Ptr logTitle;
    tgui::ListBox::Ptr logList;
    tgui::CheckBox::Ptr infoFilter;
    tgui::CheckBox::Ptr warningFilter;
    tgui::CheckBox::Ptr errorFilter;
    tgui::CheckBox::Ptr debugFilter;
    tgui::ContextMenu::Ptr contextMenu_;
    GraphRenderer::ContextTarget contextTarget_{GraphRenderer::ContextTarget::Empty};
    std::string contextCode_;
    sf::Vector2f contextWorldPosition_{};
    bool updatingModeButtons_{};
    GraphRenderer::EditMode currentEditMode_{GraphRenderer::EditMode::Select};

    struct LogEntry { std::string text; std::string type; };
    std::vector<LogEntry> logEntries_;

    void refreshLogs();
    void openFileDialog(bool save);
    void openSettingsDialog();
    void chooseColor(const std::string& settingName, sf::Color& color, const std::function<void()>& onApplied = nullptr);
    void changeButtonRender(tgui::ButtonRenderer* buttonRenderer, sf::Color& currColor);
};
