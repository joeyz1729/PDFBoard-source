// SPDX-License-Identifier: GPL-3.0-only
#ifndef UBSHUTDOWNTRACE_H
#define UBSHUTDOWNTRACE_H
#include <QElapsedTimer>
#include <QFile>
#include <QDir>
#include "core/UBSettings.h"
namespace UBShutdownTrace {
inline QElapsedTimer timer;
inline QString path;
inline void mark(const char* phase) {
    if(!timer.isValid())return;
    QFile file(path);if(file.open(QIODevice::Append))file.write(QByteArray::number(timer.elapsed())+" ms  "+phase+"\n");
}
inline void begin() {
    path=UBSettings::userDataDirectory()+"/log/shutdown-timing.log";
    QDir().mkpath(QFileInfo(path).absolutePath());QFile file(path);file.open(QIODevice::WriteOnly);file.close();
    timer.start();mark("close requested");
}
}
#endif
