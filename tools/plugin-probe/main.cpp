#include <QGuiApplication>
#include <QLibraryInfo>
#include <QOperatingSystemVersion>
#include <QTextStream>
#include "../../src/core/UBWindowsPlatform.h"
int main(int argc,char** argv){
 UBWindowsPlatform::prepare();
 QTextStream log(stderr);auto os=QOperatingSystemVersion::current();log<<"OS: "<<os.name()<<" "<<os.majorVersion()<<"."<<os.minorVersion()<<"."<<os.microVersion()<<Qt::endl;
 log<<"Qt runtime: "<<qVersion()<<"; build: "<<QT_VERSION_STR<<Qt::endl;
 log<<"Platform options: "<<qgetenv("QT_QPA_PLATFORM")<<Qt::endl;
 QGuiApplication app(argc,argv);
 log<<"Plugin paths: "<<app.libraryPaths().join(";")<<Qt::endl;
 log<<"Platform initialized: "<<QGuiApplication::platformName()<<Qt::endl;
 log<<"PASS: local Windows platform plugin and its load-time dependencies initialized."<<Qt::endl;
 return 0;
}
