#include "UIManager.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

void UIManager::create(tgui::Gui& gui, Settings& settings) {
    gui_ = &gui;
    settings_ = &settings;
    defaultDirectory_ = settings.pathToGraphsDirectory;

    // Единая тёмная боковая панель с компактными группами команд.
    menu = tgui::Panel::create({"250", "100%"});
    menu->getRenderer()->setBackgroundColor(tgui::Color(34, 39, 48));
    gui.add(menu);

    // Один ContextMenu переиспользуется для всех ПКМ; TGUI сам закрывает его после выбора.
    contextMenu_ = tgui::ContextMenu::create();
    contextMenu_->setMinimumMenuWidth(190);
    contextMenu_->setItemHeight(30);
    contextMenu_->onMenuItemClick([this](const std::vector<tgui::String>& items) {
        if (items.empty() || !onContextAction) return;
        const std::string action = items.back().toStdString();
        if (action == "Создать вершину") {
            onContextAction("create_vertex", contextWorldPosition_, nullptr);
        } else if (action == "Удалить ребро") {
            onContextAction("delete_edge:" + contextCode_, contextWorldPosition_, nullptr);
        } else if (action == "Удалить вершину") {
            onContextAction("delete_vertex:" + contextCode_, contextWorldPosition_, nullptr);
        } else if (action == "Добавить ребро") {
            onContextAction("add_edge:" + contextCode_, contextWorldPosition_, nullptr);
        }
    });
    gui.add(contextMenu_);

    auto heading = tgui::Label::create("ЭЙЛЕРОВ ГРАФ");
    heading->setPosition(18, 14);
    heading->setSize(214, 30);
    heading->getRenderer()->setTextColor(tgui::Color(235, 240, 248));
    menu->add(heading);

    openGraphButton = tgui::Button::create("Открыть граф");
    openGraphButton->setPosition(16, 55);
    openGraphButton->setSize(104, 38);
    menu->add(openGraphButton);

    saveGraphButton = tgui::Button::create("Сохранить");
    saveGraphButton->setPosition(130, 55);
    saveGraphButton->setSize(104, 38);
    menu->add(saveGraphButton);

    // Индикатор флажка не растягиваем под длину подписи — подпись отдельным Label.
    directedCheckBox = tgui::CheckBox::create();
    directedCheckBox->setPosition(18, 110);
    directedCheckBox->setSize(20, 20);
    directedCheckBox->setChecked(false);
    menu->add(directedCheckBox);

    auto directedLabel = tgui::Label::create("Ориентированный граф");
    directedLabel->setPosition(46, 105);
    directedLabel->setSize(184, 28);
    directedLabel->setTextSize(14);
    directedLabel->getRenderer()->setTextColor(tgui::Color(225, 230, 238));
    menu->add(directedLabel);

    startAnimationButton = tgui::Button::create("▶  Найти эйлеров цикл");
    startAnimationButton->setPosition(16, 148);
    startAnimationButton->setSize(218, 42);
    menu->add(startAnimationButton);

    warningLabel = tgui::Label::create();
    warningLabel->setPosition(18, 195);
    warningLabel->setSize(214, 38);
    warningLabel->getRenderer()->setTextColor(tgui::Color(255, 115, 115));
    menu->add(warningLabel);

    // editorTitle = tgui::Label::create("ИНСТРУМЕНТЫ");
    // editorTitle->setPosition(18, 245);
    // editorTitle->setSize(214, 24);
    // editorTitle->getRenderer()->setTextColor(tgui::Color(150, 165, 185));
    // menu->add(editorTitle);

    // Пиктограммы используются вместо длинных подписей; подсказки описаны в окне «Инфо».
    // selectModeButton = tgui::ToggleButton::create("↖", true);
    // addVertexButton = tgui::ToggleButton::create("●");
    // addEdgeButton = tgui::ToggleButton::create("↗");
    // for (const auto& button : {selectModeButton, addVertexButton, addEdgeButton}) {
    //     button->setSize(66, 48);
    //     button->getRenderer()->setTextSize(25);
    // }
    // selectModeButton->setPosition(16, 278);
    // addVertexButton->setPosition(91, 278);
    // addEdgeButton->setPosition(166, 278);
    // menu->add(selectModeButton);
    // menu->add(addVertexButton);
    // menu->add(addEdgeButton);
    //
    // deleteSelectedButton = tgui::Button::create("⌫  Удалить выбранное");
    // deleteSelectedButton->setPosition(16, 337);
    // deleteSelectedButton->setSize(218, 36);
    // menu->add(deleteSelectedButton);

    centerGraphButton = tgui::Button::create("◎  Центрировать");
    centerGraphButton->setPosition(16, 380);
    centerGraphButton->setSize(218, 36);
    menu->add(centerGraphButton);

    infoButton = tgui::Button::create("ⓘ  Справка");
    infoButton->setPosition(16, 438);
    infoButton->setSize(104, 36);
    menu->add(infoButton);

    settingsButton = tgui::Button::create("⚙  Настройки");
    settingsButton->setPosition(130, 438);
    settingsButton->setSize(104, 36);
    menu->add(settingsButton);

    // Нижний журнал имеет собственные фильтры по категориям сообщений.
    logPanel = tgui::Panel::create({"100%-250", "25%"});
    logPanel->setPosition({"250", "75%"});
    logPanel->getRenderer()->setBackgroundColor(tgui::Color(28, 32, 40));
    gui.add(logPanel);

    logTitle = tgui::Label::create("СИСТЕМНЫЙ ЖУРНАЛ");
    logTitle->setPosition(12, 6);
    logTitle->setSize(180, 22);
    logTitle->getRenderer()->setTextColor(tgui::Color(225, 232, 242));
    logPanel->add(logTitle);

    // Текст подписей вынесен в Label ниже, поэтому сами CheckBox остаются компактными.
    infoFilter = tgui::CheckBox::create();
    warningFilter = tgui::CheckBox::create();
    errorFilter = tgui::CheckBox::create();
    debugFilter = tgui::CheckBox::create();
    // Флажки имеют небольшой квадратный размер, а подписи — отдельные Label.
    // Это не даёт TGUI растягивать сам индикатор на ширину текста.
    const std::vector<tgui::CheckBox::Ptr> filters{infoFilter, warningFilter, errorFilter, debugFilter};
    const std::vector<std::string> filterLabels{"Инфо", "Предупреждения", "Ошибки", "Отладка"};
    const std::vector<float> filterPositions{205, 315, 505, 615};
    for (std::size_t i = 0; i < filters.size(); ++i) {
        filters[i]->setPosition(filterPositions[i], 8);
        filters[i]->setSize(18, 18);
        filters[i]->setChecked(i != 3);
        logPanel->add(filters[i]);

        auto label = tgui::Label::create(filterLabels[i]);
        label->setPosition(filterPositions[i] + 23, 7);
        label->setSize(i == 1 ? 165 : 78, 22);
        label->setTextSize(13);
        label->getRenderer()->setTextColor(tgui::Color(195, 205, 220));
        logPanel->add(label);

        filters[i]->onCheck([this](bool) { refreshLogs(); });
        filters[i]->onUncheck([this]() { refreshLogs(); });
    }

    logList = tgui::ListBox::create();
    logList->setPosition(10, 34);
    logList->setSize({"100%-20", "100%-44"});
    logList->setAutoScroll(true);
    logList->setMaximumItems(300);
    logList->setTextSize(14);
    logList->getRenderer()->setBackgroundColor(tgui::Color(22, 26, 33));
    logList->getRenderer()->setTextColor(tgui::Color(220, 226, 235));
    logPanel->add(logList);

    openGraphButton->onPress([this]() { openFileDialog(false); });
    saveGraphButton->onPress([this]() { openFileDialog(true); });
    startAnimationButton->onPress([this]() { if (onStartAnimation) onStartAnimation(); });
    // deleteSelectedButton->onPress([this]() { if (onDeleteSelected) onDeleteSelected(); });
    centerGraphButton->onPress([this]() { if (onCenterGraph) onCenterGraph(); });
    infoButton->onPress([this]() { showInfo(); });
    settingsButton->onPress([this]() { openSettingsDialog(); });

    // Защита от рекурсивных onToggle при программной синхронизации трёх кнопок.
    // selectModeButton->onToggle([this](bool down) {
    //     if (updatingModeButtons_) return;
    //     setEditMode(down ? GraphRenderer::EditMode::Select : currentEditMode_);
    // });
    // addVertexButton->onToggle([this](bool down) {
    //     if (updatingModeButtons_) return;
    //     setEditMode(down ? GraphRenderer::EditMode::AddVertex : currentEditMode_);
    // });
    // addEdgeButton->onToggle([this](bool down) {
    //     if (updatingModeButtons_) return;
    //     setEditMode(down ? GraphRenderer::EditMode::AddEdge : currentEditMode_);
    // });
    directedCheckBox->onCheck([this]() {
        if (onDirectedChanged) onDirectedChanged(true);
    });
    directedCheckBox->onUncheck([this]() {
        if (onDirectedChanged) onDirectedChanged(false);
    });
}

void UIManager::setDefaultDirectory(const std::string& path) {
    defaultDirectory_ = path;
}

// void UIManager::setEditMode(const GraphRenderer::EditMode mode) {
//     currentEditMode_ = mode;
//     updatingModeButtons_ = true;
//     selectModeButton->setDown(mode == GraphRenderer::EditMode::Select);
//     addVertexButton->setDown(mode == GraphRenderer::EditMode::AddVertex);
//     addEdgeButton->setDown(mode == GraphRenderer::EditMode::AddEdge);
//     updatingModeButtons_ = false;
//     if (onModeChanged) onModeChanged(mode);
// }

void UIManager::openFileDialog(const bool save) {
    // TGUI FileDialog открывается в каталоге из пользовательских настроек.
    auto dialog = tgui::FileDialog::create(
        save ? "Сохранить граф" : "Открыть граф",
        save ? "Сохранить" : "Открыть"
    );
    dialog->setPosition({"50%", "50%"});
    dialog->setOrigin(0.5f, 0.5f);
    dialog->setPath(defaultDirectory_);
    dialog->setFileTypeFilters({{"Файлы графов (*.egraph)", {"*.egraph"}}});
    dialog->setFileMustExist(!save);
    if (save) dialog->setFilename("graph.egraph");
    dialog->onFileSelect([this, dialog, save]() {
        const auto& paths = dialog->getSelectedPaths();
        if (paths.empty()) return;
        std::string path = std::string(paths.front().asString());
        if (save && std::filesystem::path(path).extension() != ".egraph") path += ".egraph";
        if (save) {
            if (onSaveGraphFile) onSaveGraphFile(path);
        } else {
            if (onLoadGraphFile) onLoadGraphFile(path);
        }
        defaultDirectory_ = std::filesystem::path(path).parent_path().string();
        settings_->pathToGraphsDirectory = defaultDirectory_;
        if (onDirectoryChanged) onDirectoryChanged(defaultDirectory_);
    });
    gui_->add(dialog);
}

void UIManager::showInfo() {
    // Справка — обычное дочернее окно с явной кнопкой закрытия.
    auto dialog = tgui::ChildWindow::create("Справка — управление графом");
    dialog->setSize(650, 430);
    dialog->setPosition({"50%", "50%"});
    dialog->setOrigin(0.5f, 0.5f);
    dialog->setResizable(false);

    auto text = tgui::Label::create(
        "РЕЖИМЫ\n"
        "↖ Выбор и перемещение: ЛКМ по вершине перетаскивает её, ЛКМ по пустому месту двигает холст.\n"
        "● Добавление вершины: щёлкните по свободному месту.\n"
        "↗ Добавление ребра: выберите начальную вершину, затем конечную. До второго щелчка отображается предпросмотр.\n\n"
        "КОНТЕКСТНЫЕ ДЕЙСТВИЯ\n"
        "ПКМ по пустому месту — создать вершину; по ребру — удалить; по вершине — удалить или начать добавление ребра.\n\n"
        "НАВИГАЦИЯ\n"
        "Средняя кнопка мыши или ЛКМ по пустому месту — панорамирование. Стрелки клавиатуры — сдвиг холста.\n"
        "Кнопка ◎ центрирует граф. Формат файлов проекта — .egraph."
    );
    text->setPosition(18, 18);
    text->setSize(610, 325);
    text->setTextSize(15);
    dialog->add(text);

    auto closeButton = tgui::Button::create("Закрыть");
    closeButton->setSize(110, 34);
    closeButton->setPosition({"50%", "100%-48"});
    closeButton->setOrigin(0.5f, 0);
    closeButton->onPress([this, dialog]() { gui_->remove(dialog); });
    dialog->add(closeButton);
    gui_->add(dialog);
}

void UIManager::showContextMenu(const GraphRenderer::ContextTarget target, const std::string& code, const sf::Vector2f worldPosition) {
    // Контекстное меню появляется у курсора мыши, как стандартное меню Windows.
    contextTarget_ = target;
    contextCode_ = code;
    contextWorldPosition_ = worldPosition;
    contextMenu_->removeAllMenuItems();

    if (target == GraphRenderer::ContextTarget::Empty) {
        contextMenu_->addMenuItem("Создать вершину");
    } else if (target == GraphRenderer::ContextTarget::Edge) {
        contextMenu_->addMenuItem("Удалить ребро");
    } else {
        contextMenu_->addMenuItem("Удалить вершину");
        contextMenu_->addMenuItem("Добавить ребро");
    }

    contextMenu_->openMenuAtMouseCursor();
    contextMenu_->moveToFront();
}

void UIManager::openSettingsDialog() {
    auto dialog = tgui::ChildWindow::create("Настройки редактора");
    dialog->setSize(560, 800);
    dialog->setPosition({"50%", "50%"});
    dialog->setOrigin(0.5f, 0.5f);
    auto panel = tgui::Panel::create({"100%", "100%"});
    dialog->add(panel);

    auto title = tgui::Label::create("Параметры отображения и анимации");
    title->setPosition(15, 10);
    panel->add(title);

    float y = 48;
    auto addSlider = [&](const std::string& label, float minValue, float maxValue,
                         float value, const std::function<void(float)>& setter) {
        auto text = tgui::Label::create(label);
        text->setPosition(16, y);
        text->setSize(210, 24);
        panel->add(text);
        auto slider = tgui::Slider::create(minValue, maxValue);
        slider->setPosition(230, y);
        slider->setSize(260, 22);
        slider->setValue(value);
        slider->onValueChange(setter);
        panel->add(slider);
        y += 38;
    };

    addSlider("Радиус вершины", 5, 50, settings_->radiusVertex, [this](float v) { settings_->radiusVertex = v; });
    addSlider("Толщина обводки", 0, 10, settings_->thicknessOutline, [this](float v) { settings_->thicknessOutline = v; });
    addSlider("Длина стрелки", 5, 40, settings_->arrowLength, [this](float v) { settings_->arrowLength = v; });
    addSlider("Скорость анимации", 10, 300, settings_->speedAnimation, [this](float v) { settings_->speedAnimation = v; });
    addSlider("Размер текста вершин", 8, 48, settings_->sizeVertexText, [this](float v) { settings_->sizeVertexText = static_cast<unsigned int>(v); });
    addSlider("Одновременные анимации", 1, 10, static_cast<float>(settings_->simultaneousAnimations),
              [this](float v) { settings_->simultaneousAnimations = static_cast<std::size_t>(v); });

    auto addColorButton = [&](const std::string& label, sf::Color& color) {
        auto button = tgui::Button::create(label + "  " + Settings::colorToString(color));
        button->setPosition(16, y);
        button->setSize(474, 30);
        tgui::ButtonRenderer *btnRendererValue = button->getRenderer();
        changeButtonRender(btnRendererValue, color);
        sf::Color* colorValue = &color;

        button->onPress([this, label, colorValue, btnRendererValue]() { chooseColor(label, *colorValue, [btnRendererValue, colorValue, this]() {
        changeButtonRender(btnRendererValue, *colorValue);
    }); });
        panel->add(button);
        y += 35;
    };

    addColorButton("Цвет вершин", settings_->vertexColor);
    addColorButton("Цвет анимации вершин", settings_->selectedVertexColor);
    addColorButton("Цвет рёбер", settings_->edgeColor);
    addColorButton("Цвет анимации рёбер", settings_->selectedEdgeColor);
    addColorButton("Цвет наведения", settings_->hoveredVertexColor);
    addColorButton("Цвет выделения", settings_->selectedStateVertexColor);
    addColorButton("Цвет наведения рёбер", settings_->hoveredEdgeColor);
    addColorButton("Цвет выделения рёбер", settings_->selectedStateEdgeColor);
    addColorButton("Цвет обводки", settings_->outlineColor);
    addColorButton("Цвет текста", settings_->vertexTextColor);

    auto pathButton = tgui::Button::create("Папка графов: " + defaultDirectory_);
    pathButton->setPosition(16, y + 4);
    pathButton->setSize(474, 32);
    pathButton->onPress([this, pathButton]() {
        auto picker = tgui::FileDialog::create("Папка графов", "Выбрать");
        picker->setPosition({"50%", "50%"});
        picker->setOrigin(0.5f, 0.5f);
        picker->setSelectingDirectory(true);
        picker->setPath(defaultDirectory_);
        picker->onFileSelect([this, picker, pathButton]() {
            if (picker->getSelectedPaths().empty()) return;
            defaultDirectory_ = std::string(picker->getSelectedPaths().front().asString());
            settings_->pathToGraphsDirectory = defaultDirectory_;
            pathButton->setText("Папка графов: " + defaultDirectory_);
            if (onDirectoryChanged) onDirectoryChanged(defaultDirectory_);
        });
        gui_->add(picker);
    });
    panel->add(pathButton);

    auto fontButton = tgui::Button::create("Выбрать файл шрифта (.ttf)");
    fontButton->setPosition(16, y + 42);
    fontButton->setSize(474, 30);
    fontButton->onPress([this]() {
        auto picker = tgui::FileDialog::create("Файл шрифта", "Выбрать");
        picker->setPosition({"50%", "50%"});
        picker->setOrigin(0.5f, 0.5f);
        picker->setPath(defaultDirectory_);
        picker->setFileTypeFilters({{"Шрифты TrueType (*.ttf)", {"*.ttf"}}});
        picker->onFileSelect([this, picker]() {
            if (picker->getSelectedPaths().empty()) return;
            try {
                settings_->setFontFile(std::string(picker->getSelectedPaths().front().asString()));
                addLogMessage("Шрифт обновлён.", "Информация");
            } catch (const std::exception& error) {
                addLogMessage("Не удалось загрузить шрифт: " + std::string(error.what()), "Ошибка");
            }
        });
        gui_->add(picker);
    });
    panel->add(fontButton);

    auto saveButton = tgui::Button::create("Сохранить настройки");
    saveButton->setPosition(16, 710);
    saveButton->setSize(474, 32);
    saveButton->onPress([this]() {
        settings_->writeSettings();
        addLogMessage("Настройки сохранены.", "Информация");
    });
    panel->add(saveButton);
    gui_->add(dialog);
}

void UIManager::chooseColor(const std::string& settingName, sf::Color& color, const std::function<void()>& onApplied) {
    auto picker = tgui::ColorPicker::create("Выбор цвета: " + settingName);
    picker->setPosition({"50%", "50%"});
    picker->setOrigin(0.5f, 0.5f);
    picker->setColor({color.r, color.g, color.b, color.a});
    picker->onOkPress([&color, onApplied](const tgui::Color& selected) {
        color = sf::Color(selected.getRed(), selected.getGreen(), selected.getBlue(), selected.getAlpha());
        if (onApplied) onApplied();
    });
    gui_->add(picker);
}

void UIManager::setDirectedGraph(const bool directed) {
    // Не вызываем обработчик пользовательского переключения при загрузке файла.
    directedCheckBox->onCheck.setEnabled(false);
    directedCheckBox->onUncheck.setEnabled(false);
    directedCheckBox->setChecked(directed);
    directedCheckBox->onCheck.setEnabled(true);
    directedCheckBox->onUncheck.setEnabled(true);
}

void UIManager::setWarningText(std::string text) {
    warningLabel->setText(text);
}

void UIManager::addLogMessage(const std::string& message, const std::string& type) {
    const auto now = std::chrono::system_clock::now();
    const std::time_t currentTime = std::chrono::system_clock::to_time_t(now);
    const std::tm* localTime = std::localtime(&currentTime);

    std::ostringstream entry;
    if (localTime) entry << std::put_time(localTime, "%H:%M:%S");
    else entry << "??:??:??";
    entry << " — " << message;

    logEntries_.push_back({entry.str(), type});
    if (logEntries_.size() > 300) logEntries_.erase(logEntries_.begin());
    refreshLogs();
}

void UIManager::refreshLogs() {
    logList->removeAllItems();
    for (const auto& entry : logEntries_) {
        const bool visible =
            (entry.type == "Информация" && infoFilter->isChecked()) ||
            (entry.type == "Предупреждение" && warningFilter->isChecked()) ||
            (entry.type == "Ошибка" && errorFilter->isChecked()) ||
            (entry.type == "Отладка" && debugFilter->isChecked());
        if (visible) logList->addItem(entry.text);
    }
}

void UIManager::changeButtonRender(tgui::ButtonRenderer* buttonRenderer, sf::Color& currColor) {
    const double luma = 0.299 * currColor.r + 0.587 * currColor.g + 0.114 * currColor.b;
    const sf::Color textColor = (luma < 128) ? sf::Color::White : sf::Color::Black;

    buttonRenderer->setBackgroundColor(currColor);
    buttonRenderer->setBackgroundColorHover(currColor);
    buttonRenderer->setBackgroundColorFocused(currColor);
    buttonRenderer->setBorderColorFocused(sf::Color::White);
    buttonRenderer->setBorderColorHover(sf::Color::White);
    buttonRenderer->setTextColor(textColor);
    buttonRenderer->setTextColorHover(textColor);
}