cmake_minimum_required(VERSION 3.16)

# Define the project name, version, and programming language (C++)
project(MusicFlow VERSION 0.2 LANGUAGES CXX)

# Enforce the C++17 standard required for MusicFlow
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Automatically run Qt's code generators during build:
# - AUTOMOC: processes Q_OBJECT macros (signals and slots)
# - AUTOUIC: converts Qt Designer .ui files into C++ headers (ui_*.h)
# - AUTORCC: compiles Qt resource (.qrc) files (icons and QSS theme) into the app
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Locate the required Qt 6 modules:
# - Widgets: native desktop UI components
# - Multimedia: audio playback engine (preserved from Phase 1 for upcoming phases)
# - Svg: crisp vector rendering for local SVG icons
find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia Svg)

# List all source, header, Qt Designer UI, and resource files for the application
set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    Song.h
    DoublyLinkedList.h
    DoublyLinkedList.cpp
    Request.h
    SinglyLinkedList.h
    SinglyLinkedList.cpp
    CircularLinkedList.h
    CircularLinkedList.cpp
    HistoryStack.h
    HistoryStack.cpp
    UndoStack.h
    UndoStack.cpp
    FileManager.h
    FileManager.cpp
    AudioPlayer.h
    AudioPlayer.cpp
    resources.qrc
)

# Create the native Windows desktop GUI executable (WIN32 hides the extra console window)
add_executable(MusicFlow WIN32 ${PROJECT_SOURCES})

# Link Qt Widgets, Qt Multimedia, and Qt Svg libraries to our MusicFlow executable
target_link_libraries(MusicFlow PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::Svg
)
