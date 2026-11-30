QT = core gui
CONFIG += console c++17 release
CONFIG -= debug
TARGET = PDFBoardCheck
SOURCES += main.cpp
isEmpty(PDFBOARD_BUILD_ROOT): PDFBOARD_BUILD_ROOT = ../../build/plugin-probe
DESTDIR = $$PDFBOARD_BUILD_ROOT
OBJECTS_DIR = $$PDFBOARD_BUILD_ROOT/obj
