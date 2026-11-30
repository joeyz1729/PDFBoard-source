// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include <GlobalParams.h>
#include <goo/GooString.h>
#include <memory>

// Poppler 23's Windows CID fallback uses these names after exact system-font
// matching. Register only missing defaults; embedded fonts are resolved first.
// Do not register with Windows or Qt: this policy is private to PDF rendering.
inline void configureBundledCjkFonts(GlobalParams &params, const QString &directory)
{
#ifdef Q_OS_WIN
    const struct { const char *alias; const char *file; } entries[] = {
        {"SimSun", "PDFBoardCJKSerif.ttf"},
        {"MingLiU", "PDFBoardCJKSerif.ttf"},
        {"ArialUnicode", "PDFBoardCJKSans.ttf"},
    };
    for (const auto &entry : entries) {
        std::unique_ptr<GooString> existing(params.findFontFile(entry.alias));
        if (existing && QFileInfo(QString::fromUtf8(existing->c_str())).isReadable())
            continue;
        const QString path = QDir(directory).absoluteFilePath(QString::fromLatin1(entry.file));
        if (!QFileInfo(path).isFile() || !QFileInfo(path).isReadable()) {
            qWarning() << "Bundled PDF fallback font missing:" << entry.file;
            continue;
        }
        const GooString name(entry.alias);
        const GooString file(QFile::encodeName(path).constData());
        params.addFontFile(&name, &file);
    }
#else
    Q_UNUSED(params);
    Q_UNUSED(directory);
#endif
}
