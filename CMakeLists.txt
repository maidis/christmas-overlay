cmake_minimum_required(VERSION 3.16)

project(ChristmasOverlay VERSION 1.0.18 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core)

add_executable(ChristmasOverlay
    src/main.cpp
    src/treewidget.cpp
    src/treewidget.h
    src/treerenderer.cpp
    src/treerenderer.h
    src/snowoverlay.cpp
    src/snowoverlay.h
    src/tree_data.h
)

target_link_libraries(ChristmasOverlay PRIVATE Qt6::Widgets Qt6::Core)

if(APPLE)
    set_target_properties(ChristmasOverlay PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.maidis.christmasoverlay"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        OUTPUT_NAME "ChristmasOverlay"
    )
endif()

# Installation rules (required for Linux AppImage)
install(TARGETS ChristmasOverlay
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(UNIX AND NOT APPLE)
    install(FILES assets/ChristmasOverlay.svg
        DESTINATION share/icons/hicolor/scalable/apps
    )
endif()
