cmake_minimum_required(VERSION 3.16)

project(fatmanager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets Gui)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Gui)
find_package(Qt${QT_VERSION_MAJOR} OPTIONAL_COMPONENTS LinguistTools)

set(PROJECT_HEADERS
    include/controller/FatFileSystemModel.hpp
    include/controller/LocalFileSystemModel.hpp
    include/model/fatparser/BootView.hpp
    include/model/fatparser/DirEntry.hpp
    include/model/fatparser/FatFileSystem.hpp
    include/model/fatparser/FatTable.hpp
    include/model/fatparser/ondisk.hpp
    include/view/LeftPanel.hpp
    include/view/MainWindow.hpp
    include/view/MenuBar.hpp
    include/view/PanelBase.hpp
    include/view/RightPanel.hpp
    include/view/ToolBar.hpp
    include/Factory.hpp
    include/utils.hpp
)

set(PROJECT_SOURCES
    src/controller/FatFileSystemModel.cpp
    src/controller/LocalFileSystemModel.cpp
    src/model/fatparser/BootView.cpp
    src/model/fatparser/DirEntry.cpp
    src/model/fatparser/FatFileSystem.cpp
    src/model/fatparser/FatTable.cpp
    src/view/LeftPanel.cpp
    src/view/MainWindow.cpp
    src/view/MenuBar.cpp
    src/view/RightPanel.cpp
    src/view/ToolBar.cpp
    src/utils.cpp
    src/Factory.cpp
)

set(PROJECT_RESOURCES
    resources.qrc
)

set(PROJECT_TRANSLATIONS
    translations/en.ts
    translations/ru.ts
)

add_library(${PROJECT_NAME}_lib STATIC
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
    ${PROJECT_RESOURCES}
)

target_include_directories(${PROJECT_NAME}_lib
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME}_lib
    PUBLIC
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Widgets
)

add_executable(${PROJECT_NAME}
    src/main.cpp
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        ${PROJECT_NAME}_lib
)

if (COMMAND qt_add_translations)
    qt_add_translations(${PROJECT_NAME}
        TS_FILES ${PROJECT_TRANSLATIONS}
    )
elseif (COMMAND qt_add_translation)
    qt_add_translation(PROJECT_QM_FILES ${PROJECT_TRANSLATIONS})
    add_custom_target(${PROJECT_NAME}_translations ALL DEPENDS ${PROJECT_QM_FILES})
    add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}_translations)
elseif (COMMAND qt5_add_translation)
    qt5_add_translation(PROJECT_QM_FILES ${PROJECT_TRANSLATIONS})
    add_custom_target(${PROJECT_NAME}_translations ALL DEPENDS ${PROJECT_QM_FILES})
    add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}_translations)
else()
    message(STATUS "Qt LinguistTools not available; translation files will not be compiled")
endif()

include(CTest)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif()
