QT = core
CONFIG += console c++17 release
CONFIG -= app_bundle debug
TEMPLATE = app
TARGET = PDFBoardUpdater
INCLUDEPATH += ../src
SOURCES += main.cpp
HEADERS += ../src/update/UpdateCore.h ../src/update/UpdatePublicKey.h
LIBS += -lbcrypt -luser32
DEFINES += NOMINMAX
isEmpty(PDFBOARD_BUILD_ROOT): PDFBOARD_BUILD_ROOT = ../build/updater
DESTDIR = $$PDFBOARD_BUILD_ROOT
OBJECTS_DIR = $$PDFBOARD_BUILD_ROOT/obj

QMAKE_LFLAGS += /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup
