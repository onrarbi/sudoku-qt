QT += gui widgets

CONFIG += c++20

TARGET = sudoku
TEMPLATE = app

INCLUDEPATH += include

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/cell_widget.cpp \
    src/board_widget.cpp \
    src/sudoku_board.cpp \
    src/sudoku_file_manager.cpp \
    src/control_panel_widget.cpp \
    src/sudoku_solver.cpp

HEADERS += \
    include/mainwindow.h \
    include/cell_widget.h \
    include/board_widget.h \
    include/sudoku_board.h \
    include/sudoku_file_manager.h \
    include/control_panel_widget.h \
    include/sudoku_solver.h \
    include/sudoku_constants.h

RESOURCES += \
    resources.qrc

win32:RC_ICONS = resources/icons/sudoku.ico
macx:ICON = resources/icons/sudoku.icns
