QT = core
CONFIG += console c++17 release
CONFIG -= debug
TARGET = FakeApp
SOURCES += FakeApp.cpp
isEmpty(PDFBOARD_BUILD_ROOT): PDFBOARD_BUILD_ROOT = ../../build/update-tests
DESTDIR = $$PDFBOARD_BUILD_ROOT
OBJECTS_DIR = $$PDFBOARD_BUILD_ROOT/fake-obj
