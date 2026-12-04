cmake_minimum_required(VERSION 3.16)
project(OPR)

add_compile_options(/utf-8)

set(CMAKE_CXX_STANDARD 17)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(SFML COMPONENTS Network Graphics Window Audio System CONFIG REQUIRED)
# ContextMenu используется для нативного по поведению меню по правому клику (доступен с TGUI 1.8).
find_package(TGUI 1.8 CONFIG REQUIRED)


add_executable(OPR src/main.cpp
        src/Graph/EulerianCycle.cpp
        src/Graph/EulerianCycle.h
        src/Graph/Graph.cpp
        src/Graph/Graph.h
        src/Application/Settings.cpp
        src/Application/Settings.h
        src/UI/Window.cpp
        src/UI/Window.h
        src/UI/UIManager.cpp
        src/UI/UIManager.h
        src/UI/GraphRenderer.cpp
        src/UI/GraphRenderer.h
        src/UI/GraphRendererTypes.h
        src/Application/Application.cpp
        src/Application/Application.h)
file(COPY ${CMAKE_SOURCE_DIR}/resources DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/graphs DESTINATION ${CMAKE_BINARY_DIR})
target_link_libraries(OPR PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
        TGUI::TGUI
        nlohmann_json::nlohmann_json
)

