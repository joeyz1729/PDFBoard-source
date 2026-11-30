// SPDX-License-Identifier: GPL-3.0-only
#ifndef UBWINDOWSPLATFORM_H
#define UBWINDOWSPLATFORM_H

#include <QByteArray>
#include <QOperatingSystemVersion>

namespace UBWindowsPlatform {

// Qt 6.9's DirectWrite font database needs newer Windows interfaces. The
// official GDI backend enumerates fonts on the older Windows 10 target.
// Keep explicit platform/font choices and the modern Windows default intact.
inline QByteArray optionsForBuild(int build, const QByteArray& requested)
{
    if (build < 14393 || build >= 17763)
        return requested;
    QByteArray platform = requested.isEmpty() ? QByteArray("windows") : requested;
    if (platform != "windows" && !platform.startsWith("windows:"))
        return requested;
    // Do not reinterpret a caller's platform fallback list.
    if (platform.contains(';'))
        return requested;
    const auto options = platform.split(':');
    bool hasFontChoice = false;
    bool hasDpiChoice = false;
    for (const auto& option : options) {
        hasFontChoice |= option.startsWith("fontengine=") || option == "nodirectwrite";
        hasDpiChoice |= option.startsWith("dpiawareness=");
    }
    if (!hasFontChoice)
        platform += ":fontengine=gdi";
    // Per-monitor v2 starts with Windows 10 1703. Qt 6.9 returns on an
    // unsupported context instead of choosing v1, leaving mixed coordinates
    // on 1607. Select the supported Qt option before any GUI is initialized.
    if (build < 15063 && !hasDpiChoice)
        platform += ":dpiawareness=2";
    return platform;
}

inline void prepare()
{
#ifdef Q_OS_WIN
    const auto os = QOperatingSystemVersion::current();
    if (os.majorVersion() != 10)
        return;
    const auto requested = qgetenv("QT_QPA_PLATFORM");
    const auto selected = optionsForBuild(os.microVersion(), requested);
    if (selected != requested)
        qputenv("QT_QPA_PLATFORM", selected);
#endif
}

} // namespace UBWindowsPlatform
#endif
