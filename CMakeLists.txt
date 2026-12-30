cmake_minimum_required(VERSION 3.16)

project(ChristmasOverlay VERSION 1.0.21 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core)

# Workaround for QTBUG-137687: Qt < 6.9 adds deprecated -framework AGL in
# WrapOpenGL, which was removed in newer macOS / Xcode SDKs.
if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
    get_target_property(_wrap_opengl_libs WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
    if(_wrap_opengl_libs)
        string(REPLACE "-framework;AGL" "" _wrap_opengl_libs "${_wrap_opengl_libs}")
        string(REPLACE "-framework AGL" "" _wrap_opengl_libs "${_wrap_opengl_libs}")
        list(FILTER _wrap_opengl_libs EXCLUDE REGEX "AGL\\.framework$|^$")
        set_target_properties(WrapOpenGL::WrapOpenGL PROPERTIES
            INTERFACE_LINK_LIBRARIES "${_wrap_opengl_libs}"
        )
    endif()
endif()

add_executable(ChristmasOverlay
    src/main.cpp
    src/treewidget.cpp
    src/treewidget.h
    src/treerenderer.cpp
    src/treerenderer.h
    src/critter.cpp
    src/critter.h
    src/critteroverlay.cpp
    src/critteroverlay.h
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
