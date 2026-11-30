include(OpenBoard.pro)
TARGET = PDFBoardTests
SOURCES -= src/core/main.cpp
SOURCES += tests/LassoIntegration.cpp

QT += gui-private

HEADERS += tests/FloatingTouchIntegration.h

HEADERS += tests/InkMaterialIntegration.h

HEADERS += tests/SettingsIntegration.h
HEADERS += tests/DialogGeometryIntegration.h

HEADERS += tests/CaptureAndInkRegression.h

HEADERS += tests/ClassroomPolishIntegration.h

HEADERS += tests/PaperStyleIntegration.h
HEADERS += tests/UpdateDialogIntegration.h
HEADERS += tests/CopyHardeningIntegration.h
HEADERS += tests/SessionStartupIntegration.h
RESOURCES += tests/copy-fixtures.qrc
