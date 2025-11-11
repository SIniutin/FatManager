# Template.
TARGET = fatmanager
TEMPLATE = app

# Configs.
CONFIG += c++20 
CONFIG += strict_c++
CONFIG += qt
# TODO заменить при пуше
CONFIG += debug console
#CONFIG += release

DESTDIR     = $$PWD/bin
OBJECTS_DIR = $$PWD/build/obj
MOC_DIR     = $$PWD/build/moc
UI_DIR      = $$PWD/build/ui
RCC_DIR     = $$PWD/build/rcc

QT += core widgets gui

INCLUDEPATH += include

HEADERS += \
    include/controller/FatFileSystemModel.hpp \
    include/controller/LocalFileSystemModel.hpp \
    include/model/fatparser/BootView.hpp \
    include/model/fatparser/DirEntry.hpp \
    include/model/fatparser/FatFileSystem.hpp \
    include/model/fatparser/FatTable.hpp \
    include/model/fatparser/ondisk.hpp \
    include/view/LeftPanel.hpp \
    include/view/MainWindow.hpp \
    include/view/MenuBar.hpp \
    include/view/PanelBase.hpp \
    include/view/RightPanel.hpp \
    include/view/ToolBar.hpp \
    include/Factory.hpp \
    include/utils.hpp

SOURCES += \
    src/controller/FatFileSystemModel.cpp \
    src/controller/LocalFileSystemModel.cpp \
    src/model/fatparser/BootView.cpp \
    src/model/fatparser/DirEntry.cpp \
    src/model/fatparser/FatFileSystem.cpp \
    src/model/fatparser/FatTable.cpp \
    src/view/LeftPanel.cpp \
    src/view/MainWindow.cpp \
    src/view/MenuBar.cpp \
    src/view/RightPanel.cpp \
    src/view/ToolBar.cpp\
    src/main.cpp \
    src/utils.cpp \
    src/Factory.cpp


TRANSLATIONS += translations/en.ts \
                translations/ru.ts

RESOURCES += \
    resources.qrc