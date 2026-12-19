cmake_minimum_required(VERSION 3.21)

project(AshiStudio VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 QuickDialogs2 Multimedia Test)

qt_standard_project_setup(REQUIRES 6.4)

# ---- Core library: GUI-free, unit-tested ------------------------------------
add_library(ashi-core STATIC
    src/core/timeline.cpp
    src/core/project.cpp
    src/core/tools.cpp
    src/core/effects.cpp
    src/core/media_probe.cpp
    src/core/export.cpp
)
target_include_directories(ashi-core PUBLIC src)
target_link_libraries(ashi-core PUBLIC Qt6::Core)

# ---- Application ------------------------------------------------------------
qt_add_executable(ashi-studio
    src/main.cpp
    src/ui/project_controller.cpp
)
target_link_libraries(ashi-studio PRIVATE
    ashi-core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Multimedia
)

qt_add_qml_module(ashi-studio
    URI AshiStudio
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/GlassPanel.qml
        qml/GlassButton.qml
        qml/EffectsPanel.qml
        qml/PreviewPanel.qml
        qml/InspectorPanel.qml
        qml/TimelineView.qml
        qml/ClipBlock.qml
        qml/Glow.qml
        qml/RulerTick.qml
    RESOURCES
        qml/Theme.js
)

if(WIN32)
    set_target_properties(ashi-studio PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# ---- Tests ------------------------------------------------------------------
enable_testing()
qt_add_executable(ashi-tests tests/tst_core.cpp)
target_link_libraries(ashi-tests PRIVATE ashi-core Qt6::Test)
add_test(NAME core COMMAND ashi-tests)

# Controller bridge tests: exercise the same paths the QML UI calls.
qt_add_executable(ashi-controller-tests tests/tst_controller.cpp src/ui/project_controller.cpp)
target_link_libraries(ashi-controller-tests PRIVATE ashi-core Qt6::Test)
add_test(NAME controller COMMAND ashi-controller-tests)

# Export end-to-end test needs FFmpeg on the machine, so it is opt-in via ctest label.
install(TARGETS ashi-studio RUNTIME DESTINATION .)
